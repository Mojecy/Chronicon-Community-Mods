// Deterministic, offscreen D3D11 comparison with a separately redrawn
// reference. No game window, assets, user input, hooks or injected DLLs.
#define CAMERA_TEST
#include "camera.c"
#include "fixture.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <d3d11sdklayers.h>
#define CK(x) do {if(!(x)){fprintf(stderr,"FAIL: %d %s\n",__LINE__,#x);exit(4);}}while(0)
#define OK(x) do {HRESULT h_=(x);if(FAILED(h_)){fprintf(stderr,"HRESULT %lx: %d %s\n",h_,__LINE__,#x);exit(5);}}while(0)
typedef struct {
    ID3D11Texture2D *tex;
    ID3D11RenderTargetView *rt;
    ID3D11ShaderResourceView *srv;
} Surface;
static ID3D11Device *d;
static ID3D11DeviceContext *c;
static ID3D11PixelShader *gamePS,*solidPS,*gammaPS,*spritePS,*lightPS;
static ID3D11VertexShader *quadVS;
static ID3D11Buffer *coords;
static ID3D11BlendState *blending,*multiply;
static Surface a,b,back,pattern,previous,colours[12],ping,atlas;
static ID3D11Texture2D *staging;
static ID3D11Buffer *verdict;
static unsigned W,H;
static Shift one,two,three;
static uint32_t *wanted,*original,*observed,*old,*reference;
static int tests,checks;
static unsigned long long pixels;
static void alloc(Surface *s,UINT width,UINT height,uint32_t *p,int rt){
    D3D11_TEXTURE2D_DESC t={width,height,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},
          D3D11_USAGE_DEFAULT,D3D11_BIND_SHADER_RESOURCE|(rt?D3D11_BIND_RENDER_TARGET:0),0,0};
    D3D11_SUBRESOURCE_DATA init={p,width*4,0};
    OK(ID3D11Device_CreateTexture2D(d,&t,p?&init:NULL,&s->tex));
    if(rt)OK(ID3D11Device_CreateRenderTargetView(d,(ID3D11Resource*)s->tex,NULL,&s->rt));
    OK(ID3D11Device_CreateShaderResourceView(d,(ID3D11Resource*)s->tex,NULL,&s->srv));
}
static void dispose(Surface *s){DROP(s->rt);DROP(s->srv);DROP(s->tex);}
static void readRGB(Surface *s,uint32_t *pixels){
    D3D11_MAPPED_SUBRESOURCE m;
    ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)staging,(ID3D11Resource*)s->tex);
    OK(ID3D11DeviceContext_Map(c,(ID3D11Resource*)staging,0,D3D11_MAP_READ,0,&m));
    for(unsigned y=0;y<H;y++)memcpy(pixels+W*y,(BYTE*)m.pData+m.RowPitch*y,4*W);
    ID3D11DeviceContext_Unmap(c,(ID3D11Resource*)staging,0);
}
static unsigned checkGate(void){
    D3D11_MAPPED_SUBRESOURCE m;
    ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)verdict,(ID3D11Resource*)gpu.gate);
    OK(ID3D11DeviceContext_Map(c,(ID3D11Resource*)verdict,0,D3D11_MAP_READ,0,&m));
    unsigned bad=*(unsigned*)m.pData;
    ID3D11DeviceContext_Unmap(c,(ID3D11Resource*)verdict,0);
    return bad;
}
static void bind(Surface *s){
    ID3D11ShaderResourceView *zero=NULL;
    ID3D11DeviceContext_PSSetShaderResources(c,0,1,&zero);
    ID3D11DeviceContext_OMSetRenderTargets(c,1,&s->rt,NULL);
}
static void checkState(Surface *s,ID3D11ShaderResourceView *expected,const D3D11_VIEWPORT *v,
                       ID3D11BlendState *blend){
    ID3D11RenderTargetView *r=0;
    ID3D11ShaderResourceView *q=0;
    ID3D11BlendState *bl=0;
    D3D11_VIEWPORT vp;UINT n=1;
    ID3D11DeviceContext_OMGetRenderTargets(c,1,&r,0);
    ID3D11DeviceContext_PSGetShaderResources(c,0,1,&q);
    ID3D11DeviceContext_RSGetViewports(c,&n,&vp);
    ID3D11DeviceContext_OMGetBlendState(c,&bl,0,0);
    CK(r==s->rt&&q==expected&&bl==blend&&n==1&&!memcmp(v,&vp,sizeof(vp)));
    DROP(bl);DROP(r);DROP(q);
    checks++;
}
static int slot,replay,panRecovery;
static Surface *target;
static void draw(int x,int y,int w,int h,ID3D11ShaderResourceView *q,
                 ID3D11PixelShader *shader,ID3D11BlendState *blend,const Shift *s){
    if(slot>=0&&s){x+=s->pixels[slot].x;y+=s->pixels[slot].y;}
    D3D11_VIEWPORT vp={(float)x,(float)y,(float)w,(float)h,0,1};
    ID3D11DeviceContext_RSSetViewports(c,1,&vp);
    ID3D11DeviceContext_PSSetShader(c,shader,0,0);
    ID3D11DeviceContext_PSSetShaderResources(c,0,1,&q);
    ID3D11DeviceContext_OMSetBlendState(c,blend,0,~0u);
    if(replay){
        mirror.shift=s;
        samplePrimitive(c,3,0);
        mirror.shift=0;
        checkState(target,q,&vp,blend);
    }else ID3D11DeviceContext_Draw(c,3,0);
}
static void box(int x,int y,int w,int h,int color,int alpha,const Shift *s){
    draw(x,y,w,h,colours[color].srv,solidPS,alpha?blending:NULL,s);
}
static void spriteAt(int x,int y,const Shift *s){
    if(slot>=0&&s){x+=s->pixels[slot].x;y+=s->pixels[slot].y;}
    D3D11_VIEWPORT vp={0,0,(float)W,(float)H,0,1};
    float pos[8]={(float)x,(float)y,(float)W,(float)H,96,96,0,0};
    ID3D11DeviceContext_UpdateSubresource(c,(ID3D11Resource*)coords,0,0,pos,0,0);
    ID3D11DeviceContext_VSSetShader(c,quadVS,0,0);
    ID3D11DeviceContext_VSSetConstantBuffers(c,0,1,&coords);
    ID3D11DeviceContext_RSSetViewports(c,1,&vp);
    ID3D11DeviceContext_PSSetShader(c,spritePS,0,0);
    ID3D11DeviceContext_PSSetShaderResources(c,0,1,&atlas.srv);
    ID3D11DeviceContext_OMSetBlendState(c,blending,0,~0u);
    if(replay){
        mirror.shift=s;samplePrimitive(c,6,0);mirror.shift=0;
        checkState(target,atlas.srv,&vp,blending);
    }else ID3D11DeviceContext_Draw(c,6,0);
    ID3D11DeviceContext_VSSetShader(c,gpu.vs,0,0);
}
#include "fixture_dynamic.h"
static Surface chain[MAX_BANKS],odd,small,lamps,recycled;
static ID3D11PixelShader *lampPS,*twoMapsPS;
static int distinct,overflow,invalid,mixed,withLamp,twoMaps;
static Surface *paint(int index,int doReplay,int hops,int mismatch,int actors,int light){
    slot=index;replay=doReplay;
    int x=W/2,y=H/2;
    if(withLamp){
        target=&lamps;bind(target);
        box(0,0,W/2,H/2,8,0,0);
        Shift candle={0};
        for(int i=0;i<MAX_POSES;i++){
            candle.pixels[i].x=pixel(one.pixels[i].x*.5);
            candle.pixels[i].y=pixel(one.pixels[i].y*.5);
        }
        candle.active=1;
        if(replay)mirror.lighting=1;
        box(x/2-23,y/2-23,46,46,10,0,replay?&one:&candle);
        if(replay)mirror.lighting=0;
        box(x/2-12,y/2-3,18,18,5,1,0);
    }
    target=&a;bind(target);
    draw(0,0,W,H,pattern.srv,gamePS,NULL,0);
    box(x-61,y-12,120,50,0,0,0);  // dark floor equal to parts of the outlines
    if(actors){
        box(x-53,y-32,54,77,6,0,&two);     // separate moving enemy
        box(x-52,y-35,54,30,5,1,&two);
    }
    if(replay)CK(beginPlayer(d,c));
    // One underlying render surface is reused for unrelated draws,
    // including a destructive clear after both have been issued.
    for(int j=0;j<2;j++){
        float col[4]={1.f,(float)j,.18f,.86f};
        ID3D11DeviceContext_ClearRenderTargetView(c,recycled.rt,col);
        draw(x+35,y-60+19*j,15,15,recycled.srv,solidPS,blending,&one);
        ID3D11ShaderResourceView *empty=0;ID3D11DeviceContext_PSSetShaderResources(c,0,1,&empty);
    }
    float poison[4]={0,0,1,1};
    ID3D11DeviceContext_ClearRenderTargetView(c,recycled.rt,poison);
    box(x-46,y+35,92,9,2,1,&one);          // translucent shadow
    box(x-20,y-45,40,90,0,0,&one);         // black outline
    box(x-15,y-35,30,73,1,0,&one);
    box(x-25,y-59,50,37,0,0,&one);         // hair
    box(x-24,y-56,48,33,3,0,&one);
    box(x-8,y-50,16,40,7,1,&one);           // glass
    box(x-12,y+25,68,11,4,0,&one);         // blade
    box(x+54,y+25,3,1,1,0,&one);           // one-pixel detail
    box(x+59,y-10,42,6,11,1,&one);         // transparent
    spriteAt(x-47,y-58,&one);
    for(int k=0;k<6;k++)dynamicDraw(x-57+19*k,y-72,k,&one,slot,replay);
    resetDynamic();
    if(replay)CK(endPlayer(d,c)&&gpu.covered==18);
    box(x-21,y-16,17,70,8,0,0);            // opaque foreground
    box(x-36,y+8,100,14,5,1,0);            // translucent foreground
    if(actors){
        box(x-12,y-49,48,9,1,0,&three);
        box(x-11,y-47,46,4,0,0,&three);
    }
    if(replay)CK(endView(d,c));
    for(int i=0;i<hops;i++){
        Surface *old=target;
        target=invalid&&i==3?&small:mixed&&i==3?&odd:distinct?&chain[i%distinct]:(i%2?(hops>2?&ping:&a):&b);
        bind(target);
        if(hops>2){
            float rgba[]={0,0,0,1};
            ID3D11DeviceContext_ClearRenderTargetView(c,target->rt,rgba);
            if(replay)mirror.cleared=1;
            if(twoMaps&&i==4){
                ID3D11DeviceContext_PSSetShaderResources(c,1,1,&a.srv);
                draw(0,0,W,H,old->srv,twoMapsPS,blending,0);
                ID3D11ShaderResourceView *none=0;ID3D11DeviceContext_PSSetShaderResources(c,1,1,&none);
            }else draw(0,0,W,H,old->srv,lightPS,blending,0);
        }else draw(0,0,W,H,old->srv,gammaPS,NULL,0);
    }
    if(withLamp)draw(0,0,W,H,lamps.srv,lampPS,multiply,0);
    if(light)draw(0,0,W,H,colours[10].srv,solidPS,multiply,0);
    if(mismatch){
        int saved=replay;replay=0;
        box(x,y,1,1,6,0,0);                 // deliberately bypass the mirror
        replay=saved;
    }
    return target;
}
static void compare(int bad,Point pan,Point travel,int index,int hops){
    unsigned altered=0;
    for(int y=0;y<(int)H;y++)for(int x=0;x<(int)W;x++){
        int pos=y*W+x;
        int u=x-pan.x,v=y-pan.y;
        uint32_t src;
        // The inset at (+42,+65) deliberately has exactly the same colour
        // as each original world pixel under it. It must not shift at all.
        int fixed=x>=(int)W/2+42&&x<(int)W/2+74&&y>=(int)H/2+65&&y<(int)H/2+74;
        int alpha=x>=(int)W/2-30&&x<(int)W/2+34&&y>=(int)H/2+11&&y<(int)H/2+23;
        if(fixed)CK(original[pos]==reference[pos]);
        if((bad&&!panRecovery)||fixed||alpha||((original[pos]^reference[pos])&0xffffffu))src=original[pos];
        else if(u<0||v<0||u>=(int)W||v>=(int)H){
            u+=travel.x;v+=travel.y;
            if(u<0)u=0;if(v<0)v=0;if(u>=(int)W)u=W-1;if(v>=(int)H)v=H-1;
            src=old[v*W+u];
        }else src=panRecovery?reference[v*W+u]:wanted[v*W+u];
        uint32_t desired=(src&0xffffffu)|(original[pos]&0xff000000u);
        if(observed[pos]!=desired){
            fprintf(stderr,"Mismatch %d,%d actual=%08x expected=%08x original=%08x reference=%08x slot=%d bad=%d transfers=%d offset=%d,%d\n",
                x,y,observed[pos],desired,original[pos],reference[pos],index,bad,hops,pan.x,pan.y);exit(8);
        }
        altered+=observed[pos]!=original[pos];
        pixels++;
    }
    if(bad&&!panRecovery)CK(!altered);
    else CK(altered>64);
    tests++;
}
static void run(int batch,int hops,int bad,int actors,int light,int direction){
    int n=4-batch;
    for(int i=0;i<n;i++){
        one.pixels[i]=(Point){direction*(11-3*i),4-i};
        two.pixels[i]=(Point){direction*(i-7),-9+i};
        three.pixels[i]=(Point){5*direction,3*i+1};
    }
    one.active=two.active=three.active=1;
    Point travel={direction*12,direction?6:0};
    CK(snapshot(d,c,&gpu.layer[gpu.current],previous.tex));
    armReplay(c,n,W,H);
    Surface *src=paint(-1,1,hops,bad,actors,light);
    if(overflow||invalid){
        CK(mirror.failed==3&&mirror.problem==(invalid?1:2)&&mirror.swaps==(invalid?3:MAX_BANKS-1));
        if(invalid)CK(mirror.widthFault==8&&mirror.heightFault==8);
        CK(takeWorld(d,c)); CK(!validateCopy(c));
        discardOverlay();discardReplay();forgetPlayer();
        return;
    }
    readRGB(src,reference);
    CK(takeWorld(d,c)&&mirror.lit&&!mirror.failed&&mirror.swaps==(unsigned)(hops+withLamp));
    CK(mirror.refreshes==(hops>2?(unsigned)hops:0));
    CK(validateCopy(c));
    CK(checkGate()==(unsigned)bad);mirror.panOnReject=panRecovery;
    // HUD partially overlaps the player. Preserve the exact final RGBA.
    CK(overlay.context==c);
    bind(src);target=src;
    box(4,4,72,75,9,0,0);
    box(W/2-8,H/2-37,36,19,9,0,0);
    box(W/2-30,H/2+11,64,12,5,1,0);
    draw(W/2+42,H/2+65,32,9,gpu.layer[gpu.current].srv,gamePS,NULL,0);
    CK(overlay.calls==4&&overlay.enabled&&!overlay.failed);
    finishOverlay();
    replay=0;
    bind(&back);target=&back;
    draw(0,0,W,H,src->srv,gamePS,NULL,0);
    readRGB(&back,original);
    CK(takeFinal(d,c,back.tex));
    for(int i=0;i<n;i++){
        Point pan={direction*(12-3*i),direction?(6-i):0};
        CK(render(c,back.tex,travel,pan,i));
        recordProbe(d,c,back.tex,&gpu.final,i?0:gpu.gate,1,1,i>0,1u|(mirror.queued?512u:0),1);
        readRGB(&back,observed);
        Surface *ideal=paint(i,0,hops,bad,actors,light);
        readRGB(ideal,wanted);
        compare(bad,pan,travel,i,hops);
    }
    discardOverlay();discardReplay();forgetPlayer();
}

// Isolate the overlay math: exercise both draw orders, a solid black
// glyph, equal-background ink, translucent edges and all four borders.
// The reference is a separate ordinary D3D11 draw at the expected position.
static void nameArt(int dx,int dy,int mode){
    int x=W/2,y=H/2;
    if(mode&1){
        box(x-43,y-38,88,58,9,0,0);
        box(x-10,y-26,22,51,5,1,0);
    }
    if(replay)overlay.inTag=1;
    for(int j=0;j<3;j++){
        int u=(j==1?0:j==2?(int)W-60:x-30)+dx;
        int v=(j==1?0:j==2?(int)H-48:y-24)+dy;
        box(u,v,60,48,2,1,0);
        box(u+5,v+6,42,14,0,0,0);
        box(u+9,v+8,31,10,1,0,0);
        box(u+7,v+25,39,16,7,1,0);
        box(u+16,v+28,9,9,8,0,0);
        box(u+51,v+4,3,40,0,0,0);
    }
    if(replay)overlay.inTag=0;
    if(mode&2){
        box(x-15,y-35,43,73,5,1,0);
        box(x-21,y-2,61,8,4,0,0);
        box(0,9,93,6,8,0,0);
    }
    if(mode&4){
        // Interleave a stationary minimap, a later guard bark, another
        // fixed panel and the final item tag, all partly overlapping.
        box(x-46,y-22,70,40,5,1,0);
        if(replay)overlay.inTag=1;
        box(x-35+dx,y-13+dy,69,22,2,1,0);
        box(x-30+dx,y-10+dy,51,11,1,0,0);
        if(replay)overlay.inTag=0;
        box(x-15,y-5,23,20,7,1,0);
        if(replay)overlay.inTag=1;
        box(x-7+dx,y-9+dy,17,23,9,0,0);
        if(replay)overlay.inTag=0;
        box(x+5,y-7,11,12,4,0,0);
        // A dialogue clamped to one axis must still travel on the other.
        if(replay){overlay.inTag=1;overlay.lockX=1;}
        box(20,y-32+dy,33,22,8,0,0);
        if(replay){overlay.lockX=0;overlay.lockY=1;}
        box(x+dx,12,37,19,4,0,0);
        if(replay){overlay.lockY=0;overlay.inTag=0;}
        box(x-80,y-8,8,22,4,0,0);
    }
}
static void nameEdges(void){
    unsigned long long checked=0;
    int worst=0;
    Point motion[]={{-13,-4},{0,5},{5,-7},{11,0},{-1,1}};
    for(int mode=0;mode<8;mode++){
        for(unsigned k=0;k<sizeof(motion)/sizeof(motion[0]);k++){
            Point delta=motion[k];
            path.count=2+(k%3);
            for(int i=0;i<path.count;i++)path.pan[i]=motion[(k+1+i)%5];
            path.pan[path.count-1]=delta;
            target=&a;bind(target);replay=0;slot=-1;
            box(0,0,W,H,8,0,0);
            CK(snapshot(d,c,&gpu.layer[gpu.current],a.tex));
            armReplay(c,path.count,W,H);mirror.captureHUD=1;
            CK(takeWorld(d,c)&&overlay.context==c);
            replay=1;nameArt(0,0,mode);replay=0;
            CK(overlay.tagged&&!overlay.failed&&overlay.split==(mode&1)&&overlay.post==!!(mode&6));
            CK(overlay.runs==(mode&4?4:1));
            finishOverlay();
            CK(takeFinal(d,c,a.tex));
            CK(render(c,back.tex,delta,delta,-1));
            readRGB(&back,observed);
            target=&b;bind(target);
            box(0,0,W,H,8,0,0);nameArt(delta.x,delta.y,mode);
            readRGB(&b,wanted);
            for(unsigned i=0;i<W*H;i++){
                for(int sh=0;sh<24;sh+=8){
                    int diff=abs((int)((wanted[i]>>sh)&255)-(int)((observed[i]>>sh)&255));
                    if(diff>worst)worst=diff;
                    if(diff>2){
                        fprintf(stderr,"tag order=%d offset=%d,%d at %u,%u expected=%08x got=%08x\n",
                            mode,delta.x,delta.y,i%W,i/W,wanted[i],observed[i]);
                        exit(9);
                    }
                }
                checked++;
            }
        }
        discardOverlay();discardReplay();
    }
    printf("PASS NPC, guard, portal and fixed panels: 40 images, %llu pixels, worst RGB channel delta %d / 255\n",checked,worst);
}

int main(int argc,char**argv){
    W=argc>1?atoi(argv[1]):512;H=argc>2?atoi(argv[2]):320;
    CK(W>=256&&H>=160&&W<=3840&&H<=2160);
    D3D_FEATURE_LEVEL level;
    D3D_DRIVER_TYPE type=argc>3?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE;
    HRESULT hr=D3D11CreateDevice(NULL,type,NULL,D3D11_CREATE_DEVICE_DEBUG,NULL,0,D3D11_SDK_VERSION,&d,&level,&c);
    int debug=SUCCEEDED(hr);
    if(!debug)OK(D3D11CreateDevice(NULL,type,NULL,0,NULL,0,D3D11_SDK_VERSION,&d,&level,&c));
    printf("%ux%u %s, D3D11 debug=%d, feature=%x\n",W,H,argc>3?"WARP":"hardware",debug,level);
    CK(startGPU(d));
    wanted=malloc(W*H*4);observed=malloc(W*H*4);original=malloc(W*H*4);old=malloc(W*H*4);reference=malloc(W*H*4);
    CK(wanted&&observed&&original&&old&&reference);
    for(unsigned x=0;x<W;x++)for(unsigned y=0;y<H;y++){
        old[y*W+x]=0xff000000u|((x*1889+y*7667)&0xffffffu);
        wanted[y*W+x]=0xff000000u|(((x/3)*3769+(y/4)*5359)&0xffffffu);
    }
    alloc(&previous,W,H,old,0);alloc(&pattern,W,H,wanted,0);
    alloc(&a,W,H,NULL,1);alloc(&b,W,H,NULL,1);alloc(&back,W,H,NULL,1);
    unsigned colors[]={0xff000000,0xffedcb66,0x71000000,0xff3375b3,0xff204ab7,0x55d2b173,0xff195acf,0xbd99f409,0xffdd182a,0xffef872b,0xffee845e,0x00ffffff};
    for(int i=0;i<12;i++)alloc(&colours[i],1,1,&colors[i],0);
    D3D11_TEXTURE2D_DESC desc={W,H,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
    OK(ID3D11Device_CreateTexture2D(d,&desc,0,&staging));
    D3D11_BUFFER_DESC sb={4,D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0,0};
    OK(ID3D11Device_CreateBuffer(d,&sb,0,&verdict));
    D3D11_BLEND_DESC blend={FALSE,FALSE,{{TRUE,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,
          D3D11_BLEND_ONE,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_COLOR_WRITE_ENABLE_ALL}}};
    OK(ID3D11Device_CreateBlendState(d,&blend,&blending));
    blend.RenderTarget[0].SrcBlend=D3D11_BLEND_ZERO;
    blend.RenderTarget[0].DestBlend=D3D11_BLEND_SRC_COLOR;
    OK(ID3D11Device_CreateBlendState(d,&blend,&multiply));
    OK(ID3D11Device_CreatePixelShader(d,fixtureCode,sizeof(fixtureCode),0,&gamePS));
    OK(ID3D11Device_CreatePixelShader(d,solidCode,sizeof(solidCode),0,&solidPS));
    OK(ID3D11Device_CreatePixelShader(d,copyGammaCode,sizeof(copyGammaCode),0,&gammaPS));
    ID3D11DeviceContext_IASetPrimitiveTopology(c,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(c,gpu.vs,0,0);
    OK(ID3D11Device_CreateVertexShader(d,quadCode,sizeof(quadCode),0,&quadVS));
    OK(ID3D11Device_CreatePixelShader(d,textureQuadCode,sizeof(textureQuadCode),0,&spritePS));
    OK(ID3D11Device_CreatePixelShader(d,lightPassCode,sizeof(lightPassCode),0,&lightPS));
    D3D11_BUFFER_DESC constants={32,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
    OK(ID3D11Device_CreateBuffer(d,&constants,0,&coords));
    uint32_t pixels32[32*32];
    for(int y=0;y<32;y++)for(int x=0;x<32;x++){
        int r=(x-16)*(x-16)+(y-16)*(y-16);
        pixels32[x+32*y]=r<196?(r>166?0xff000000u:((x+5*y)%7?0xff000000u:0x71000000u)|(x*97341+y*9053)):0u;
    }
    alloc(&atlas,32,32,pixels32,0);alloc(&ping,W,H,NULL,1);
    alloc(&recycled,32,32,NULL,1);initDynamic();
    CK(CONTROL>=4);
    armReplay(c,5,W,H);CK(!mirror.context);
    run(0,5,0,1,1,1);
    for(int k=0;k<MAX_BANKS;k++)for(int i=1;i<CONTROL;i++)
        CK(!mirror.banks[k].snap[i].tex&&!mirror.banks[k].rt[i]);
    CK(stream.geometry&&passStats.bufferPeak==6*6*16&&passStats.frozenViews>=2);
    run(1,4,1,1,0,-1);
    run(2,6,0,1,1,0);
    if(W>1000){
        run(0,0,0,1,1,-1);run(1,1,0,1,1,1);run(2,2,1,0,0,0);run(0,1,0,1,0,0);
    }else{
        for(int i=0;i<3;i++)for(int j=0;j<=2;j++)for(int k=0;k<2;k++)for(int l=0;l<2;l++)
            for(int m=0;m<2;m++)for(int n=-1;n<=1;n++)run(i,j,k,l,m,n);
    }
    for(int k=0;k<MAX_BANKS;k++)alloc(&chain[k],W,H,NULL,1);
    alloc(&odd,W/2,H/2,NULL,1);alloc(&small,8,8,NULL,1);alloc(&lamps,W/2,H/2,NULL,1);
    OK(ID3D11Device_CreatePixelShader(d,lampMultiplyCode,sizeof(lampMultiplyCode),0,&lampPS));
    OK(ID3D11Device_CreatePixelShader(d,twoMapsCode,sizeof(twoMapsCode),0,&twoMapsPS));
    for(distinct=3;distinct<MAX_BANKS;distinct++){
        for(int t=0;t<3;t++)run(t,distinct,0,1,1,t==1?-1:1);
    }
    overflow=1;run(0,MAX_BANKS,0,1,1,1);overflow=0;
    distinct=5;invalid=1;run(0,5,0,1,1,1);invalid=0;
    run(0,5,0,1,1,1);
    mixed=1;run(0,5,0,1,1,1);
    for(int t=0;t<3;t++){
        withLamp=1;twoMaps=1;
        run(t,5,0,1,1,t==1?-1:1);
        mixed=0;run(t,5,0,1,1,t==1?-1:1);mixed=1;
    }
    mixed=withLamp=twoMaps=0;
    // Compatibility route uses the live immediate state.
    panRecovery=1;run(0,5,1,1,1,1);panRecovery=0;
    earlyTicks=8;run(0,5,0,1,1,1);run(1,5,0,1,1,1);run(2,5,1,1,1,-1);earlyTicks=0;
    run(0,5,0,1,1,1);
    for(int k=0;k<MAX_BANKS;k++)dispose(&chain[k]);
    dispose(&odd);dispose(&lamps);dispose(&small);DROP(lampPS);DROP(twoMapsPS);
    CK(mirror.peak==MAX_BANKS);
    nameEdges();
    printf("PASS 2/3/4 poses, queued target reuse, 4 to 10 targets, overflow, mixed sizes, half-res light map, 2 SRVs, fallback and recovery.\n");
    printf("PASS %d images, %llu RGBA pixels, %d state checks. Accepted=%u refused=%u probes_late=%u\n",tests,pixels,checks,probes.accepted,probes.rejected,probes.missed);
    CK(SUCCEEDED(ID3D11Device_GetDeviceRemovedReason(d)));
    if(W<1000)CK(probes.accepted>0&&probes.rejected>0);
    ID3D11DeviceContext_ClearState(c);
    if(debug){
        static const GUID iid={0x6543dbb6,0x1b48,0x42f5,{0xab,0x82,0xe9,0x7e,0xc7,0x43,0x26,0xf6}};
        ID3D11InfoQueue *q=0;
        OK(ID3D11Device_QueryInterface(d,&iid,(void**)&q));
        UINT64 len=ID3D11InfoQueue_GetNumStoredMessages(q);
        for(UINT64 i=0;i<len;i++){
            SIZE_T n=0;ID3D11InfoQueue_GetMessage(q,i,NULL,&n);
            D3D11_MESSAGE *m=malloc(n);
            OK(ID3D11InfoQueue_GetMessage(q,i,m,&n));
            if(i<4)printf("debug %d: %s\n",m->Severity,m->pDescription);
            CK(m->Severity>D3D11_MESSAGE_SEVERITY_WARNING);free(m);
        }
        DROP(q);
    }
    dispose(&recycled);releaseDynamic();resetGPU();DROP(quadVS);DROP(lightPS);DROP(spritePS);DROP(coords);dispose(&atlas);dispose(&ping);DROP(staging);DROP(verdict);DROP(gamePS);DROP(solidPS);DROP(gammaPS);DROP(blending);DROP(multiply);
    for(int i=0;i<12;i++)dispose(&colours[i]);
    dispose(&a);dispose(&b);dispose(&back);dispose(&pattern);dispose(&previous);
    free(wanted);free(observed);free(original);free(old);free(reference);
    ID3D11DeviceContext_Flush(c);
    DROP(c);ULONG refs=ID3D11Device_Release(d);printf("Device references after release: %lu\n",refs);CK(!refs);return 0;
}
