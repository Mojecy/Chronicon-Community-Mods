/* XV. D3D11 work stays on the runner's own render thread. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <stdint.h>
#include "shaders.h"
#define DROP(p) do { if(p) { (p)->lpVtbl->Release(p); (p)=0; } } while(0)
typedef struct {
    ID3D11Texture2D *tex;
    ID3D11ShaderResourceView *srv;
    UINT width,height,format;
} Snapshot;
#include "path.h"
static Path path;
static struct {
    ID3D11Device *owner;
    ID3D11DeviceContext *dc,*painting;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps,*tagPS;
    ID3D11ComputeShader *cs;
    ID3D11Buffer *params,*gate;
    ID3D11UnorderedAccessView *uav;
    ID3D11ShaderResourceView *status;
    Snapshot layer[2],final,tail;
    unsigned current,covered;
    ID3D11Texture2D *source;
    unsigned rawW,rawH;
    int separated;
} gpu;
static void clearSnap(Snapshot *s){
    DROP(s->srv);DROP(s->tex);
    s->width=s->height=s->format=0;
}
#include "probe.h"
#include "replay.h"
static void resetGPU(void){
    freeOverlay();freeReplay();forgetProbes();
    DROP(gpu.dc);DROP(gpu.vs);DROP(gpu.ps);DROP(gpu.tagPS);DROP(gpu.params);
    DROP(gpu.cs);DROP(gpu.uav);DROP(gpu.status);DROP(gpu.gate);
    clearSnap(&gpu.layer[0]);clearSnap(&gpu.layer[1]);clearSnap(&gpu.final);clearSnap(&gpu.tail);
    DROP(gpu.source);gpu.painting=0;gpu.covered=0;
    gpu.owner=0;gpu.current=0;gpu.separated=0;
}
static int startGPU(ID3D11Device *d){
    if(!d)return 0;
    if(gpu.owner==d)return 1;
    resetGPU();
    D3D11_BUFFER_DESC desc={32,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
    D3D11_BUFFER_DESC flag={4,D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS,0,0,0};
    D3D11_UNORDERED_ACCESS_VIEW_DESC uav={DXGI_FORMAT_R32_UINT,D3D11_UAV_DIMENSION_BUFFER,{{0,1,0}}};
    D3D11_SHADER_RESOURCE_VIEW_DESC srv={DXGI_FORMAT_R32_UINT,D3D11_SRV_DIMENSION_BUFFER,{{{0},{1}}}};
    if(ID3D11Device_GetFeatureLevel(d)<D3D_FEATURE_LEVEL_11_0 ||
       FAILED(ID3D11Device_CreateDeferredContext(d,0,&gpu.dc)) ||
       FAILED(ID3D11Device_CreateVertexShader(d,fullscreenCode,sizeof(fullscreenCode),0,&gpu.vs)) ||
       FAILED(ID3D11Device_CreatePixelShader(d,composeCode,sizeof(composeCode),0,&gpu.ps)) ||
       FAILED(ID3D11Device_CreatePixelShader(d,composeTagsCode,sizeof(composeTagsCode),0,&gpu.tagPS)) ||
       FAILED(ID3D11Device_CreateBuffer(d,&desc,0,&gpu.params)) ||
       FAILED(ID3D11Device_CreateComputeShader(d,validateCode,sizeof(validateCode),0,&gpu.cs)) ||
       FAILED(ID3D11Device_CreateBuffer(d,&flag,0,&gpu.gate)) ||
       FAILED(ID3D11Device_CreateUnorderedAccessView(d,(ID3D11Resource*)gpu.gate,&uav,&gpu.uav)) ||
       FAILED(ID3D11Device_CreateShaderResourceView(d,(ID3D11Resource*)gpu.gate,&srv,&gpu.status))){
        resetGPU();return 0;
    }
    gpu.owner=d;
    return 1;
}
static int snapshot(ID3D11Device *d,ID3D11DeviceContext *c,Snapshot *s,ID3D11Texture2D *src){
    D3D11_TEXTURE2D_DESC desc;
    ID3D11Texture2D_GetDesc(src,&desc);
    if(desc.Width<64 || desc.Height<64 || desc.Width>8192 || desc.Height>8192 ||
       desc.ArraySize!=1 || desc.MipLevels!=1 ||
       (desc.Format!=DXGI_FORMAT_R8G8B8A8_UNORM && desc.Format!=DXGI_FORMAT_B8G8R8A8_UNORM)) return 0;
    if(!s->tex || s->width!=desc.Width || s->height!=desc.Height || s->format!=desc.Format){
        clearSnap(s);
        D3D11_TEXTURE2D_DESC own=desc;
        own.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        own.Usage=D3D11_USAGE_DEFAULT;
        own.CPUAccessFlags=own.MiscFlags=own.SampleDesc.Quality=0;
        own.SampleDesc.Count=1;
        if(FAILED(ID3D11Device_CreateTexture2D(d,&own,0,&s->tex)) ||
           FAILED(ID3D11Device_CreateShaderResourceView(d,(ID3D11Resource*)s->tex,0,&s->srv))){
            clearSnap(s);return 0;
        }
        s->width=desc.Width;s->height=desc.Height;s->format=desc.Format;
    }
    if(desc.SampleDesc.Count>1)
        ID3D11DeviceContext_ResolveSubresource(c,(ID3D11Resource*)s->tex,0,(ID3D11Resource*)src,0,desc.Format);
    else ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)s->tex,(ID3D11Resource*)src);
    return 1;
}
// Borrow the actual 2D color target for a copy without altering its contents.
static ID3D11Texture2D *target2D(ID3D11DeviceContext*c){
    ID3D11RenderTargetView *rt=0;
    ID3D11Resource *src=0;
    ID3D11DeviceContext_OMGetRenderTargets(c,1,&rt,0);
    if(!rt)return 0;
    ID3D11RenderTargetView_GetResource(rt,&src);
    DROP(rt);
    if(!src)return 0;
    D3D11_RESOURCE_DIMENSION dim;
    ID3D11Resource_GetType(src,&dim);
    if(dim!=D3D11_RESOURCE_DIMENSION_TEXTURE2D){DROP(src);return 0;}
    return (ID3D11Texture2D*)src;
}
static void forgetPlayer(void){
    gpu.painting=0;gpu.covered=0;
    DROP(gpu.source);
    gpu.rawW=gpu.rawH=0;
    gpu.separated=0;
}
static int beginPlayer(ID3D11Device*d,ID3D11DeviceContext*c){
    forgetPlayer();
    if(!d||!c||d!=gpu.owner)return 0;
    gpu.source=target2D(c);
    if(gpu.source){
        D3D11_TEXTURE2D_DESC desc;
        ID3D11Texture2D_GetDesc(gpu.source,&desc);
        gpu.rawW=desc.Width;gpu.rawH=desc.Height;
        gpu.painting=c;
        return 1;
    }
    return 0;
}
static int endPlayer(ID3D11Device*d,ID3D11DeviceContext*c){
    gpu.painting=0;
    if(!gpu.source||!c||gpu.owner!=d)return 0;
    ID3D11Texture2D *now=target2D(c);
    int ok=now==gpu.source&&gpu.covered>0;
    DROP(now);
    if(!ok)forgetPlayer();
    return ok;
}
static int endView(ID3D11Device*d,ID3D11DeviceContext*c){
    gpu.separated=gpu.source&&c&&gpu.owner==d&&gpu.covered;
    DROP(gpu.source);
    return gpu.separated;
}
static int takeWorld(ID3D11Device*d,ID3D11DeviceContext*c){
    if(!d||!c||!startGPU(d))return 0;
    ID3D11Texture2D *src=target2D(c);
    int ok=src&&snapshot(d,c,&gpu.layer[gpu.current^1],src);
    if(ok&&(mirror.calls||mirror.captureHUD))beginOverlay(c,src);
    sealReplay(src);
    DROP(src);
    if(ok)gpu.current^=1;
    return ok;
}
static int takeFinal(ID3D11Device*d,ID3D11DeviceContext*c,ID3D11Texture2D*back){
    if(!back||!c||!d||d!=gpu.owner||!snapshot(d,c,&gpu.final,back))return 0;
    Snapshot *s=&gpu.layer[gpu.current];
    return s->width==gpu.final.width&&s->height==gpu.final.height;
}
static int executeWork(ID3D11DeviceContext*c){
    ID3D11CommandList *cmd=0;
    HRESULT hr=ID3D11DeviceContext_FinishCommandList(gpu.dc,FALSE,&cmd);
    if(FAILED(hr)||!cmd)return 0;
    ID3D11DeviceContext_ExecuteCommandList(c,cmd,TRUE);
    DROP(cmd);return 1;
}
static int validateCopy(ID3D11DeviceContext*c){
    Snapshot *cur=&gpu.layer[gpu.current];
    if(!mirror.lit||mirror.failed||!mirror.finished||!cur->srv)return 0;
    ID3D11DeviceContext *dc=gpu.dc;
    if(mirror.queued&&!replayAt(dc,CONTROL))return 0;
    static const UINT zero[4]={0,0,0,0};
    ID3D11DeviceContext_ClearUnorderedAccessViewUint(dc,gpu.uav,zero);
    ID3D11DeviceContext_CSSetUnorderedAccessViews(dc,0,1,&gpu.uav,0);
    ID3D11DeviceContext_CSSetShader(dc,gpu.cs,0,0);
    ID3D11DeviceContext_CSSetShaderResources(dc,0,1,&cur->srv);
    ID3D11DeviceContext_CSSetShaderResources(dc,5,1,&mirror.lit->snap[CONTROL].srv);
    ID3D11DeviceContext_Dispatch(dc,(cur->width+15)/16,(cur->height+15)/16,1);
    return executeWork(c);
}
static void bindCoverage(ID3D11DeviceContext *dc,UINT first,Coverage *pass){
    ID3D11ShaderResourceView *views[2]={pass->mask[0].srv,pass->mask[1].srv};
    ID3D11DeviceContext_PSSetShaderResources(dc,first,2,views);
}
static int render(ID3D11DeviceContext*c,ID3D11Texture2D*back,Point travel,Point offset,int slot){
    int use=slot>=0;
    if(!use&&!offset.x&&!offset.y){
        ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)back,(ID3D11Resource*)gpu.final.tex);
        return 1;
    }
    Snapshot *cur=&gpu.layer[gpu.current],*prior=&gpu.layer[gpu.current^1];
    if(!prior->srv||prior->width!=cur->width||prior->height!=cur->height)return 0;
    if(use&&(!mirror.lit||slot>=mirror.count||mirror.failed))return 0;
    ID3D11RenderTargetView *rt=0;
    if(FAILED(ID3D11Device_CreateRenderTargetView(gpu.owner,(ID3D11Resource*)back,0,&rt)))return 0;
    ID3D11DeviceContext *dc=gpu.dc;
    if(use&&mirror.queued&&!replayAt(dc,slot)){DROP(rt);return 0;}
    D3D11_VIEWPORT vp={0,0,(float)cur->width,(float)cur->height,0,1};
    int layer=slot;
    if(overlay.tagged&&layer<0){
        // No actor replay on camera-only steps; the motion path is
        // identified by its exact, already quantised pixel displacement.
        for(int i=0;i<path.count;i++)
            if(path.pan[i].x==offset.x&&path.pan[i].y==offset.y){layer=i;break;}
        if(layer<0){DROP(rt);return 0;}
    }
    int flags=overlay.tagged?overlay.split:overlay.enabled;
    float constants[8]={(float)travel.x,(float)travel.y,vp.Width,vp.Height,(float)offset.x,(float)offset.y,(float)(use?(mirror.panOnReject?2:1):0),(float)flags};
    ID3D11ShaderResourceView* inputs[5]={cur->srv,prior->srv,gpu.final.srv,
        use?mirror.lit->snap[mirror.queued?CONTROL:slot].srv:cur->srv,gpu.status};
    ID3D11DeviceContext_UpdateSubresource(dc,(ID3D11Resource*)gpu.params,0,0,constants,0,0);
    ID3D11DeviceContext_OMSetRenderTargets(dc,1,&rt,0);
    ID3D11DeviceContext_RSSetViewports(dc,1,&vp);
    ID3D11DeviceContext_IASetPrimitiveTopology(dc,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(dc,gpu.vs,0,0);
    ID3D11DeviceContext_PSSetShader(dc,overlay.tagged?gpu.tagPS:gpu.ps,0,0);
    ID3D11DeviceContext_PSSetShaderResources(dc,0,5,inputs);
    if(flags)bindCoverage(dc,6,&overlay.fixed);
    if(overlay.tagged){
        bindCoverage(dc,8,&overlay.original);
        bindCoverage(dc,10,&overlay.phase[layer]);
    }
    ID3D11DeviceContext_PSSetConstantBuffers(dc,0,1,&gpu.params);
    ID3D11DeviceContext_Draw(dc,3,0);
    DROP(rt);
    int ok=executeWork(c);
    if(ok&&overlay.tagged&&(offset.x||offset.y))tagStats.pans++;
    return ok;
}
#ifndef CAMERA_TEST
#include "integration.h"
#endif
