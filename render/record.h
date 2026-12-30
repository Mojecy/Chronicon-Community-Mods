/* Immutable, single-tick render data.  Keep all D3D calls on the runner's
   graphics thread. No deferred game events, reads from stale instances or
   retained back-buffer views. The engine can discard/rename its dynamic
   buffers between any two Draws; copy the exact bytes before its Draw. */
enum { SAMP=8, CB_SLOTS=14, MAX_UNIFORMS=4096, STREAM_BYTES=16*1024*1024 };
typedef struct {
    Bank *bank;
    D3D11_VIEWPORT vp;
    D3D11_RECT scissor;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    ID3D11RasterizerState *rs;
    ID3D11BlendState *blend;
    ID3D11InputLayout *layout;
    ID3D11VertexShader *vs;
    ID3D11PixelShader *ps;
    ID3D11ShaderResourceView *srv[SAMP];
    ID3D11SamplerState *samplers[SAMP];
    ID3D11Buffer *vc[CB_SLOTS], *pc[CB_SLOTS];
    UINT stride,start,vertices,mask,begin,rects;
    float blendFactor[4];
    Shift move;
} Packet;
typedef struct {
    ID3D11Buffer *obj;
    UINT bytes;
    unsigned taken;
} Uniform;
static struct {
    Packet packets[MAX_MIRROR_DRAWS];
    Uniform pool[MAX_UNIFORMS];
    ID3D11Buffer *geometry;
    unsigned count,bytes,used,end,serial,peak,sizes[64];
} stream;
static struct {
    unsigned scenes,commands,redraws,control,swap,fail,states,buffers,copied,bufferPeak,commandPeak;
    unsigned liveViews,fault,modeSwitch,oldPath,frozenViews;
} passStats;
static unsigned earlyTicks;
#include "sources.h"

static void resetStream(void){
    for(unsigned i=0;i<stream.count;i++){
        Packet *p=stream.packets+i;
        DROP(p->rs);DROP(p->blend);DROP(p->layout);DROP(p->vs);DROP(p->ps);
        for(unsigned j=0;j<SAMP;j++){
            DROP(p->srv[j]);DROP(p->samplers[j]);
        }
    }
    if(stream.count||stream.used){
        for(int j=0;j<64;j++)stream.sizes[j]=0;
        if(++stream.serial==0){
            stream.serial=1;
            for(unsigned j=0;j<stream.end;j++)stream.pool[j].taken=0;
        }
    }
    stream.count=stream.bytes=stream.used=0;resetSources();
}
static void freeStream(void){
    resetStream();
    for(unsigned j=0;j<stream.end;j++){
        DROP(stream.pool[j].obj);stream.pool[j].bytes=stream.pool[j].taken=0;
    }
    stream.end=0;freeSources();
    DROP(stream.geometry);
}
static int packetError(unsigned reason){
    passStats.fail++;passStats.fault=reason;
    return 0;
}
static ID3D11Buffer *takeUniform(ID3D11DeviceContext *c,ID3D11Buffer *source){
    D3D11_BUFFER_DESC input;
    ID3D11Buffer_GetDesc(source,&input);
    if(!input.ByteWidth||input.ByteWidth>65536||input.ByteWidth%16||stream.used>=MAX_UNIFORMS)return 0;
    unsigned hash=(input.ByteWidth/16)%64;
    unsigned first=stream.sizes[hash];
    if(!stream.serial)stream.serial=1;
    unsigned best=stream.end;
    for(unsigned i=first;i<stream.end;i++){
        Uniform *a=stream.pool+i;
        if(a->taken!=stream.serial&&a->obj&&a->bytes==input.ByteWidth){best=i;break;}
    }
    if(best==stream.end){
        if(best==MAX_UNIFORMS){
            for(unsigned i=0;i<stream.end;i++){
                if(stream.pool[i].taken!=stream.serial){best=i;break;}
            }
            if(best==MAX_UNIFORMS)return 0;
        }
        Uniform *b=stream.pool+best;
        DROP(b->obj);
        D3D11_BUFFER_DESC own={input.ByteWidth,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
        if(FAILED(ID3D11Device_CreateBuffer(gpu.owner,&own,0,&b->obj)))return 0;
        b->bytes=input.ByteWidth;
        if(best==stream.end)stream.end++;
        passStats.buffers++;
    }
    Uniform *u=stream.pool+best;
    u->taken=stream.serial;stream.used++;
    stream.sizes[hash]=best+1;
    ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)u->obj,(ID3D11Resource*)source);
    return u->obj;
}
static int freezeUniforms(ID3D11DeviceContext *c,Packet *p){
    ID3D11Buffer *src[CB_SLOTS*2];
    ID3D11DeviceContext_VSGetConstantBuffers(c,0,CB_SLOTS,src);
    ID3D11DeviceContext_PSGetConstantBuffers(c,0,CB_SLOTS,src+CB_SLOTS);
    int success=1;
    for(unsigned j=0;j<CB_SLOTS*2;j++){
        ID3D11Buffer *frozen=0;
        if(src[j]){
            for(unsigned k=0;k<j;k++)if(src[k]==src[j]){
                frozen=k<CB_SLOTS?p->vc[k]:p->pc[k-CB_SLOTS];break;
            }
            if(!frozen)frozen=takeUniform(c,src[j]);
            if(!frozen)success=0;
        }
        if(j<CB_SLOTS)p->vc[j]=frozen;else p->pc[j-CB_SLOTS]=frozen;
    }
    for(unsigned i=0;i<CB_SLOTS*2;i++)DROP(src[i]);
    return success;
}
static int freezeVertices(ID3D11DeviceContext *c,Packet *p,UINT first){
    ID3D11Buffer *src[2];UINT stride[2],offset[2];
    ID3D11DeviceContext_IAGetVertexBuffers(c,0,2,src,stride,offset);
    if(src[1]){DROP(src[1]);DROP(src[0]);return packetError(1);}
    p->stride=p->start=0;
    if(!src[0])return !first&&!p->layout?1:packetError(2); // SV_VertexID
    D3D11_BUFFER_DESC info;
    ID3D11Buffer_GetDesc(src[0],&info);
    UINT s=stride[0];
    UINT64 origin=offset[0]+(UINT64)s*first;
    UINT64 size=(UINT64)s*p->vertices;
    if(!s||s>2048||size>STREAM_BYTES-stream.bytes||origin+size>info.ByteWidth){
        DROP(src[0]);return packetError(3);
    }
    if(!stream.geometry){
        D3D11_BUFFER_DESC desc={STREAM_BYTES,D3D11_USAGE_DEFAULT,D3D11_BIND_VERTEX_BUFFER,0,0,0};
        if(FAILED(ID3D11Device_CreateBuffer(gpu.owner,&desc,0,&stream.geometry))){
            DROP(src[0]);return packetError(4);
        }
    }
    p->stride=s;p->start=stream.bytes;
    D3D11_BOX part={(UINT)origin,0,0,(UINT)(origin+size),1,1};
    ID3D11DeviceContext_CopySubresourceRegion(c,(ID3D11Resource*)stream.geometry,0,stream.bytes,0,0,(ID3D11Resource*)src[0],0,&part);
    stream.bytes=((stream.bytes+(UINT)size+15u)&~15u);
    DROP(src[0]);
    return 1;
}
static int capturePacket(ID3D11DeviceContext *c,Bank *to,UINT n,UINT first,
                         unsigned begin,const D3D11_VIEWPORT *vp,const Shift *shift){
    if(stream.count>=MAX_MIRROR_DRAWS)return packetError(5);
    Packet *p=stream.packets+stream.count++;
    p->vertices=n;p->begin=begin;p->bank=to;
    p->vp=*vp;
    p->move.active=shift&&shift->active;
    if(p->move.active)for(int j=0;j<mirror.count;j++)p->move.pixels[j]=shift->pixels[j];
    ID3D11DeviceContext_IAGetInputLayout(c,&p->layout);
    ID3D11DeviceContext_IAGetPrimitiveTopology(c,&p->topology);
    ID3D11DeviceContext_VSGetShader(c,&p->vs,0,0);
    ID3D11DeviceContext_PSGetShader(c,&p->ps,0,0);
    ID3D11DeviceContext_RSGetState(c,&p->rs);
    ID3D11DeviceContext_OMGetBlendState(c,&p->blend,p->blendFactor,&p->mask);
    ID3D11DeviceContext_PSGetShaderResources(c,0,SAMP,p->srv);
    ID3D11DeviceContext_PSGetSamplers(c,0,SAMP,p->samplers);
    if(!p->vs||!p->ps||p->topology==D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED)return packetError(6);
    p->rects=0;
    if(p->rs){
        D3D11_RASTERIZER_DESC state;
        ID3D11RasterizerState_GetDesc(p->rs,&state);
        if(state.ScissorEnable){
            p->rects=1;
            ID3D11DeviceContext_RSGetScissorRects(c,&p->rects,&p->scissor);
            if(p->rects!=1)return packetError(7);
        }
    }
    for(unsigned i=0;i<SAMP;i++){
        ID3D11ShaderResourceView *slot=p->srv[i];
        if(!slot)continue;
        ID3D11Resource *input=0;
        ID3D11ShaderResourceView_GetResource(slot,&input);
        Bank *b=lookupBank(input);
        if(!b){
            int saved=input&&preserveInput(c,input,p->srv+i);
            DROP(input);
            if(!saved)return packetError(10);
            continue;
        }
        DROP(input);
        if(b==mirror.lightPlane&&b!=to)mirror.lightConsumed=1;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv;
        ID3D11ShaderResourceView_GetDesc(slot,&sv);
        if(to==b||sv.ViewDimension!=D3D11_SRV_DIMENSION_TEXTURE2D||sv.Format!=b->snap[CONTROL].format)return packetError(8);
        DROP(p->srv[i]);
        p->srv[i]=b->snap[CONTROL].srv;
        ID3D11ShaderResourceView_AddRef(p->srv[i]);
    }
    if(!freezeVertices(c,p,first))return 0;
    if(!freezeUniforms(c,p))return packetError(9);
    if(stream.bytes>passStats.bufferPeak)passStats.bufferPeak=stream.bytes;
    if(stream.count>passStats.commandPeak)passStats.commandPeak=stream.count;
    passStats.copied++;
    return 1;
}
/* Issue exactly one pose when its presentation comes due. The control
   uses the same packets without transforms. No auxiliary color interpolation. */
static int replayAt(ID3D11DeviceContext *dc,int which){
    if(!stream.count||mirror.failed||!mirror.finished||!mirror.lit)return 0;
    if(which!=CONTROL&&(which<0||which>=mirror.count))return 0;
    static const float black[4]={0,0,0,1};
    static ID3D11ShaderResourceView *empty[SAMP];
    ID3D11Buffer *vb=0;
    Bank *current=0;
    const Packet *prior=0;
    D3D11_VIEWPORT priorVP={0};
    for(unsigned i=0;i<stream.count;i++){
        const Packet *p=stream.packets+i;
        Bank *b=p->bank;
        int rebound=b!=current||p->begin;
        if(rebound){
            ID3D11DeviceContext_PSSetShaderResources(dc,0,SAMP,empty);
            ID3D11DeviceContext_OMSetRenderTargets(dc,0,0,0);
            if(p->begin==1){
                ID3D11DeviceContext_CopyResource(dc,(ID3D11Resource*)b->snap[CONTROL].tex,(ID3D11Resource*)b->snap[0].tex);
            }else if(p->begin==2){
                ID3D11DeviceContext_ClearRenderTargetView(dc,b->rt[CONTROL],black);
            }
            ID3D11DeviceContext_OMSetRenderTargets(dc,1,&b->rt[CONTROL],0);
            current=b;
        }
        // The runner often sends hundreds of adjacent batches with
        // identical state. Compare immutable snapshots, never infer it
        // from the game object or apply a cache to the original context.
        if(!prior||p->layout!=prior->layout)ID3D11DeviceContext_IASetInputLayout(dc,p->layout);
        if(!prior||p->topology!=prior->topology)ID3D11DeviceContext_IASetPrimitiveTopology(dc,p->topology);
        if(!prior||p->stride!=prior->stride||p->start!=prior->start){
            vb=p->stride?stream.geometry:0;
            ID3D11DeviceContext_IASetVertexBuffers(dc,0,1,&vb,&p->stride,&p->start);
        }
        if(!prior||p->vs!=prior->vs)ID3D11DeviceContext_VSSetShader(dc,p->vs,0,0);
        if(!prior||p->ps!=prior->ps)ID3D11DeviceContext_PSSetShader(dc,p->ps,0,0);
        int vc=!prior,pc=!prior,tex=!prior||rebound,sm=!prior;
        if(prior){
            for(int j=0;j<CB_SLOTS;j++){
                vc|=p->vc[j]!=prior->vc[j];
                pc|=p->pc[j]!=prior->pc[j];
            }
            for(int j=0;j<SAMP;j++){
                tex|=p->srv[j]!=prior->srv[j];
                sm|=p->samplers[j]!=prior->samplers[j];
            }
        }
        if(vc)ID3D11DeviceContext_VSSetConstantBuffers(dc,0,CB_SLOTS,p->vc);
        if(pc)ID3D11DeviceContext_PSSetConstantBuffers(dc,0,CB_SLOTS,p->pc);
        if(tex)ID3D11DeviceContext_PSSetShaderResources(dc,0,SAMP,p->srv);
        if(sm)ID3D11DeviceContext_PSSetSamplers(dc,0,SAMP,p->samplers);
        if(!prior||p->blend!=prior->blend||p->mask!=prior->mask||
           p->blendFactor[0]!=prior->blendFactor[0]||p->blendFactor[1]!=prior->blendFactor[1]||
           p->blendFactor[2]!=prior->blendFactor[2]||p->blendFactor[3]!=prior->blendFactor[3])
            ID3D11DeviceContext_OMSetBlendState(dc,p->blend,p->blendFactor,p->mask);
        if(!prior||p->rs!=prior->rs)ID3D11DeviceContext_RSSetState(dc,p->rs);
        if(p->rects)ID3D11DeviceContext_RSSetScissorRects(dc,1,&p->scissor);
        D3D11_VIEWPORT vp=p->vp;
        if(which!=CONTROL&&p->move.active){
            vp.TopLeftX+=(float)p->move.pixels[which].x;
            vp.TopLeftY+=(float)p->move.pixels[which].y;
        }
        if(!prior||vp.TopLeftX!=priorVP.TopLeftX||vp.TopLeftY!=priorVP.TopLeftY||
           vp.Width!=priorVP.Width||vp.Height!=priorVP.Height||
           vp.MinDepth!=priorVP.MinDepth||vp.MaxDepth!=priorVP.MaxDepth){
            ID3D11DeviceContext_RSSetViewports(dc,1,&vp);priorVP=vp;
        }
        prior=p;
        ID3D11DeviceContext_Draw(dc,p->vertices,0);
    }
    ID3D11DeviceContext_ClearState(dc);
    if(which==CONTROL)passStats.control++;
    else{passStats.redraws++;passStats.commands+=stream.count;}
    return 1;
}
