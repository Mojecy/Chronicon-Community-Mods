/* Hardware test with a private, never-shown swap chain. No game is loaded.
 * Stand-ins expose the same native call signatures and offsets as the runner.
 * A hidden window isn't scanned out: only Present calls and cadence are tested. */
#define CAMERA_TEST
#define PRESENT_TEST
#include "camera.c"
#include "fixture.h"
#include <stdio.h>
#include <dxgi1_2.h>
#include <stdlib.h>
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <assert.h>
#undef assert
#define assert(t) do{if(!(t)){fprintf(stderr,"FAIL line %d %s, last error %lu\n",__LINE__,#t,GetLastError());fflush(stderr);exit(3);}}while(0)
static HWND wnd;
#define GetForegroundWindow() wnd
// Exercise a real hidden chain. For DXGI_STATUS_OCCLUDED, use the
// physical monitor vertical blank to simulate an unqueued display sink.
static IDXGIOutput *screen;
static unsigned occluded,completed,attempts;
static int testHz=160,synthetic;
static ID3D11DeviceContext *testContext;
static unsigned simulated;
static long long clockNow(void);
static long long started,sceneAt,readyAt,workScene,workPost,workFirst,prevDone,overMax;
static unsigned slowCPU,cpuTimes[2048],lateStarts;
static long long slowScene,slowPost,slowFirst,workLead,maxLead,slowLead;
static void readMarks(void);
static HRESULT submit(IDXGISwapChain *sc,UINT interval,UINT flags){
    assert(interval==1 && flags==0);
    ++attempts;readMarks();
    long long earlyStart=started&&!sceneAt?clockNow():0;
    if(started&&sceneAt){
        long long now=clockNow();
        LARGE_INTEGER f;QueryPerformanceFrequency(&f);
        long long interval=now-started;
        unsigned us=(unsigned)(interval*1000000/f.QuadPart);
        workScene+=sceneAt-started;workPost+=readyAt-sceneAt;workFirst+=now-readyAt;
        long long ahead=prevDone?started-prevDone:0;
        workLead+=ahead;
        if(ahead>maxLead)maxLead=ahead;
        if(us>=1450){slowCPU++;slowScene+=sceneAt-started;slowPost+=readyAt-sceneAt;slowFirst+=now-readyAt;slowLead+=ahead;}
        if(prevDone&&now-prevDone>f.QuadPart/testHz)lateStarts++;
        cpuTimes[us<10240?us/5:2047]++;
        if(interval>overMax)overMax=interval;
        started=0;
    }
    // Some drivers wait for the physical refresh even before returning
    // DXGI_STATUS_OCCLUDED. Use the real GPU and staging reads but skip
    // the physical flip in the explicitly requested artificial sink.
    if(synthetic){
        ID3D11DeviceContext_Flush(testContext);
        simulated++;prevDone=clockNow();
        if(earlyStart)started+=prevDone-earlyStart;
        return S_OK;
    }
    HRESULT r=IDXGISwapChain_Present(sc,interval,flags);
    if(r==DXGI_STATUS_OCCLUDED){
        ++occluded;
        HRESULT h=IDXGIOutput_WaitForVBlank(screen);
        prevDone=clockNow();
        if(earlyStart)started+=prevDone-earlyStart;
        return h;
    }
    if(earlyStart)started+=clockNow()-earlyStart;
    if(r==S_OK)++completed;
    return r;
}
#undef IDXGISwapChain_Present
#define IDXGISwapChain_Present(sc,i,f) submit(sc,i,f)
#include "integration.h"
static int sceneCalls,hudCalls,nativeCalls,resultCalls,playerCalls,lightCalls,barCalls;
static int copies=1,extras,missions,entityCalls;
static ID3D11PixelShader *playerPS,*gamePS;
static ID3D11ShaderResourceView *sprite,*rawView,*worldView;
static ID3D11ShaderResourceView *tagBacking;
static ID3D11BlendState *tagBlend;
static unsigned npcCalls,portalCalls,speechCalls,speakerCalls;
static int stressTags;
static ID3D11RenderTargetView *surfaceView;
static UiValue vx,vy,scale,*av[3]={&vx,&vy,&scale};
static BYTE fixtures[96][256];
static unsigned testClears;
static int rich;static unsigned lampDraws,shadowDraws,auraDraws,allGroups;
static BYTE subject[256];
static ID3D11RenderTargetView *lm;
static ID3D11ShaderResourceView *ls;
static ID3D11PixelShader *lampPS,*landPS;
static ID3D11BlendState *multiply;
static ID3D11Buffer *groundPosition;
static void prim(int,int,int,int,int,ID3D11ShaderResourceView*,ID3D11PixelShader*);
static ID3D11Device *d;
static ID3D11DeviceContext *c;
static unsigned W=3840,H=2160;
static struct {ID3D11ShaderResourceView *srv;} atlas,colours[7];
static ID3D11BlendState *blending;
#define OK(x) assert(SUCCEEDED(x))
#include "fixture_dynamic.h"
#include "fixture_motion.h"
#undef OK
static UiValue clearColour,clearAlpha,*clearArgs[2]={&clearColour,&clearAlpha};
UiValue *dispatch(void*a,void*b,UiValue*out,int n,unsigned fn,UiValue**v){
    if(n==1){
        assert(fn==77&&a==&speechCalls&&b==&hudCalls&&v&&v[0]);
        ++speakerCalls;out->real=1;
    }else if(n==6){
        assert(fn==105&&a==subject&&v==clearArgs&&b==&sceneCalls);
        lampDraws++;
        if(testPose.active)drawMark(8);else prim(921,490,110,72,1,sprite,playerPS);
    }else{assert(v==clearArgs&&n==2&&fn==42);testClears++;}
    return out;
}
BYTE drawPart(int a,float b,float c,float d,float e,float f,float g,float h,float i,UINT j,float k){abort();}
void getGuiWidth(UiValue *v){abort();}
void getGuiHeight(UiValue *v){abort();}
void panelAlpha(float v){abort();}
UiValue *plusValue(UiValue *a,const UiValue *b){abort();}
static void prim(int x,int y,int w,int h,int extra,ID3D11ShaderResourceView*q,ID3D11PixelShader*ps){
    D3D11_VIEWPORT vp={(float)x,(float)y,(float)w,(float)h,0,1};
    ID3D11DeviceContext_RSSetViewports(CTX,1,&vp);
    ID3D11DeviceContext_IASetPrimitiveTopology(CTX,D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_VSSetShader(CTX,gpu.vs,0,0);
    ID3D11DeviceContext_PSSetShader(CTX,ps,0,0);
    ID3D11DeviceContext_PSSetShaderResources(CTX,0,1,&q);
    if(extra)samplePrimitive(CTX,3,0);else ID3D11DeviceContext_Draw(CTX,3,0);
    ID3D11ShaderResourceView *empty=0;
    ID3D11DeviceContext_PSSetShaderResources(CTX,0,1,&empty);
}
BYTE eventPerform(void *a,void *b,int evt,int sub){
    assert(evt==8&&sub==0&&b==&sceneCalls);entityCalls++;
    int i=((BYTE*)a-(BYTE*)fixtures)/256;
    if(testPose.active)drawMark(i+1);
    else if(rich){dynamicDraw(200+(i*67)%3250,315+i*83%1410,i,mirror.shift,-1,1);resetDynamic();}
    else prim(200+(i*67)%3250,315+i*83%1410,91,102,1,sprite,playerPS);
    return 1;
}
BYTE layerEvent(void *a,void *b,int evt,int sub){return eventPerform(a,b,evt,sub);}
void plainSprite(void *s,void *a){assert(s==&sceneCalls);eventPerform(a,s,8,0);}
void extendedSprite(void *s,void *a){plainSprite(s,a);}
BYTE drawShadow(void *a,int image,float frame,float x,float y,float sx,float sy,float angle,UINT colour,float opacity){
    assert(a==subject&&image==17&&frame==0&&x==(float)vx.real&&y==(float)vy.real&&sx==1&&sy==1&&angle==0&&colour==0xffffff&&opacity==1);
    if(testPose.active)drawMark(6);else prim(1840,1151,152,28,1,sprite,playerPS);shadowDraws++;return 17;
}
void *actorAura(void *a,void *b,void *out,int n,void *argv){
    assert(a==subject&&b==&sceneCalls&&n==1&&argv==av);
    if(testPose.active)drawMark(7);else prim(1770,981,24,24,1,sprite,playerPS);auraDraws++;return out;
}
void *playerDraw(void *a,void *b,void *out,int count,void *argv){
    assert(a==subject&&b==&playerCalls&&count==3&&argv==av);
    playerCalls++;
    if(gpu.painting&&gpu.vs){
        if(testPose.active)drawMark(0);else prim(1840,990,150,179,1,sprite,playerPS);
        assert(gpu.covered==1);
    }
    return out;
}
void *lightingDraw(void *a,void *b,void *out,int count,void *argv){lightCalls++; return out;}
void *drawBar(void *a,void *b,void *out,int count,void *argv){
    if(testPose.active&&out==&barCalls){
        assert(count==2&&b==&hudCalls&&argv==av);
        assert(a==fixtures[0]||a==fixtures[1]);
        drawMark(a==fixtures[0]?18:19);
    }
    barCalls++;return out;
}
// The script emits two text runs over translucent backing plates with
// RGB writes only, then restores the write mask for its quest icon.
static void tagLine(int x,int y,int w,int h,int letters){
    prim(x,y,w,h,1,tagBacking,playerPS);
    int pitch=w/letters;
    for(int i=0;i<letters;i++)
        prim(x+pitch*i+pitch/4,y+4,pitch/2,h-8,1,sprite,playerPS);
}
void *drawPortal(void *a,void *b,void *out,int count,void *argv){
    assert(a&&b==&sceneCalls&&out==&portalCalls&&count==3&&argv);
    UiValue **args=(UiValue**)argv;
    int x=(int)((args[0]->real-cam.x)*6),y=(int)((args[1]->real-cam.y)*6);
    assert(args[2]==&scale&&tagBlend&&tagBacking);
    ++portalCalls;
    ID3D11DeviceContext_OMSetBlendState(CTX,tagBlend,NULL,~0u);
    if(testPose.active)tagLine(x-18,y,36,24,4);
    else tagLine(x-108,y,216,42,6);
    ID3D11DeviceContext_OMSetBlendState(CTX,NULL,NULL,~0u);
    return out;
}
static void fixtureSpeaker(unsigned id,unsigned kind){
    UiValue owner={0},result={0},*args[]={&owner};
    unsigned before=speakerCalls;
    owner.kind=kind;
    if(!kind)owner.real=id;
    else if(kind==15)*(uint64_t*)&owner=0x0400000100000000ull|id;
    else owner.number=(int)id;
    assert(speechOwner(&speechCalls,&hudCalls,&result,1,77,args)==&result);
    assert(result.real==1&&speakerCalls==before+1&&speakerId(&owner)==id);
}
void *drawSpeech(void *a,void *b,void *out,int count,void *argv){
    assert(a==&sceneCalls&&b==&hudCalls&&out==&speechCalls&&!count&&!argv);
    ++speechCalls;
    int x=(int)((323+(testPose.active?0:80*((speechCalls-1)/40))-cam.x)*6);
    int y=(int)((testPose.active?310:83)-cam.y)*6;
    ID3D11DeviceContext_OMSetBlendState(CTX,tagBlend,NULL,~0u);
    if(testPose.active){
        // One script draws two rows on the hero, an independent speaker,
        // then a stationary speaker. All four common ID encodings occur.
        fixtureSpeaker(111111,testPose.step%2?15:0);
        tagLine(sourceX(20),sourceY(20),36,24,3);
        tagLine(sourceX(21),sourceY(21),36,24,2);
        fixtureSpeaker(111000,testPose.step%2?7:10);
        tagLine(sourceX(22),rowY(22,testPose.step),36,24,3);
        fixtureSpeaker(155555,15);
        tagLine(x-18,y,36,24,3);
        tagLine(x-18,y+48,36,24,2);
    }else{
        tagLine(x-168,y,336,42,8);
        tagLine(x-108,y+48,216,42,6);
    }
    ID3D11DeviceContext_OMSetBlendState(CTX,NULL,NULL,~0u);
    return out;
}
void *drawNameTag(void *a,void *b,void *out,int count,void *argv){
    assert(a&&b==&sceneCalls&&out==&npcCalls&&count==3&&argv);
    UiValue **args=(UiValue**)argv;
    int x=(int)((args[0]->real-cam.x)*6),y=(int)((args[1]->real-cam.y)*6);
    assert(args[2]==&scale&&tagBlend&&tagBacking);
    ++npcCalls;
    ID3D11DeviceContext_OMSetBlendState(CTX,tagBlend,NULL,~0u);
    if(testPose.active){
        tagLine(x-18,y-36,36,24,3);
        tagLine(x-18,y-72,36,24,2);
    }else{
        tagLine(x-108,y-48,216,42,6);
        tagLine(x-72,y-96,144,42,4);
    }
    ID3D11DeviceContext_OMSetBlendState(CTX,NULL,NULL,~0u);
    prim(x-18,y-(testPose.active?108:144),36,24,1,sprite,playerPS);
    return out;
}
void drawScene(void *a,float w,float h){
    assert(a==&sceneCalls);sceneCalls++;
    *(int*)(subject+0x74)=1;*(int*)(subject+0xb8)=699;*(int*)(subject+0xb4)=111111;
    if(rich){
        *(float*)(subject+0xec)=vx.real;*(float*)(subject+0xf0)=vy.real;
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&lm,NULL);
        float bg[4]={.11f,.14f,.16f,1};
        ID3D11DeviceContext_ClearRenderTargetView(CTX,lm,bg);
        assert(sampleLamp(subject,&sceneCalls,&scale,6,105,clearArgs)==&scale);
    }
    ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&surfaceView,NULL);
    const float color[]={.25f,.5f,.75f,1};
    ID3D11DeviceContext_ClearRenderTargetView(CTX,surfaceView,color);
    if(rich){
        // Apply real camera translation to a high-contrast tiled ground.
        float shift[8]={(float)cam.x*6.f,(float)cam.y*6.f,3840,2160,0,0,0,0};
        ID3D11DeviceContext_UpdateSubresource(CTX,(ID3D11Resource*)groundPosition,0,0,shift,0,0);
        ID3D11DeviceContext_PSSetConstantBuffers(CTX,0,1,&groundPosition);
        if(testPose.active)drawMark(9);else prim(0,0,3840,2160,1,NULL,landPS);
        ID3D11Buffer *empty=0;
        ID3D11DeviceContext_PSSetConstantBuffers(CTX,0,1,&empty);
        assert(sampleShadow(subject,17,0,(float)vx.real,(float)vy.real,1,1,0,0xffffff,1)==17);
        assert(sampleAura(subject,&sceneCalls,&scale,1,av)==&scale);
    }
    for(int j=0;j<copies;j++)assert(samplePlayer(subject,&playerCalls,&nativeCalls,3,av)==&nativeCalls);
    for(int j=0;j<extras;j++){
        BYTE *o=fixtures[j];
        *(int*)(o+0x74)=1;*(int*)(o+0xb8)=j%3==0?104:j%3==1?651:885;
        *(int*)(o+0xb4)=j+111000;
        *(float*)(o+0xec)=vx.real-270+(j*55)%540;
        *(float*)(o+0xf0)=vy.real-140+(j*35)%283;
        if(testPose.active){
            *(float*)(o+0xec)=320+testPose.world[testPose.step][j+1];
            *(float*)(o+0xf0)=180+(j==0?2*testPose.cameraY[testPose.step]:0);
        }
        if(!rich||j%7<3){assert(sampleInstance(o,&sceneCalls,8,0)==1);}
        else if(j%7<=4){
            *(int*)(o+0xb8)=j%7==3?188:11;
            assert(sampleLayer(o,&sceneCalls,8,0)==1);
        }else{
            *(int*)(o+0xb8)=209;
            if(j%7==5)sampleSprite(&sceneCalls,o);else sampleExtended(&sceneCalls,o);
        }
    }
    for(int j=0;j<missions;j++)prim(200+(j*45)%3100,325+j*47%1450,30,30,1,sprite,playerPS);
}
void flushBatch(void){}
void *drawGUI(void *a,void *b,void *out,int count,void *argv){
    assert(a==&sceneCalls&&b==&hudCalls&&count==0);hudCalls++;
    // GUIdraw draws fixed minimap and quest surfaces before drawing
    // the world-anchored speech. Main fixed HUD follows the speech.
    if(stressTags||testPose.active){
        if(testPose.active)drawMark(17);
        else prim(3020,48,720,184,1,sprite,playerPS);
        unsigned before=speechCalls;
        assert(sampleSpeech(a,b,&speechCalls,0,NULL)==&speechCalls);
        assert(speechCalls==before+1);
    }
    return out;
}
void nativePresent(void){nativeCalls++;}
void checkPresent(HRESULT hr){if(hr!=S_OK)printf("present hr=%lx\n",hr);resultCalls++;}
#define TRY(x) do{ HRESULT hr_=(x);if(FAILED(hr_)){fprintf(stderr,"%s %08lx\n",#x,hr_);return 2;} }while(0)
#include "fixture_flight.h"
int main(int argc,char**argv){
    unsigned buffers=argc>1?atoi(argv[1]):2;
    unsigned steps=argc>2?atoi(argv[2]):90;
    unsigned layers=argc>6?atoi(argv[6]):0;
    unsigned ui=argc>7?atoi(argv[7]):0;assert(ui<=1024);
    unsigned nrt=argc>9?atoi(argv[9]):5;assert(nrt>=2&&nrt<=6);
    rich=argc>10?atoi(argv[10]):0;
    // Optional argv[13] adds both world label groups around the minimap.
    stressTags=argc>13&&atoi(argv[13]);
    if(argc>14){
        testHz=atoi(argv[14]);synthetic=1;
        assert(testHz>=120&&testHz<=240);
        printf("Testing %d Hz grid, nonblocking hidden sink. No physical refresh measurement.\n",testHz);
    }
    assert(layers<=12);
    clearAlpha.real=1;
    extras=argc>4?atoi(argv[4]):0;missions=argc>5?atoi(argv[5]):0;
    assert(extras>=0&&extras<=96&&missions>=0&&missions<800);
    assert(steps>12&&steps%3==0);scale.real=1;
    printf("4K, extras=%d, static batches=%d\n",extras,missions);
    wnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Offscreen DXGI test",WS_POPUP,0,0,3840,2160,0,0,GetModuleHandleW(0),0);
    assert(wnd&&!IsWindowVisible(wnd));
    imageBase=(BYTE*)calloc(1,0x4000000);
    assert(imageBase);
    static BYTE camera[512];
    ADDR(BYTE*,0x3dc7f90)=camera;
    ADDR(uintptr_t,0x3dc6180)=1;
    WINDOW=wnd;
    ADDR(BYTE,0x3907a16)=ADDR(BYTE,0x3907a17)=1;
    ADDR(int,0x38fe668)=1;ADDR(BYTE,0x3900369)=1;ADDR(int,0x3900380)=60;ADDR(float,0x3900388)=(float)testHz;
    D3D_FEATURE_LEVEL level;
    DXGI_SWAP_CHAIN_DESC sd={0};
    sd.BufferDesc.Width=3840;sd.BufferDesc.Height=2160;
    sd.BufferDesc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;sd.BufferCount=buffers;sd.OutputWindow=wnd;
    sd.Windowed=1;sd.SampleDesc.Count=1;sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sd.Flags=2;
    TRY(D3D11CreateDeviceAndSwapChain(NULL,D3D_DRIVER_TYPE_HARDWARE,NULL,0x820,NULL,0,D3D11_SDK_VERSION,
          &sd,&CHAIN,&DEVICE,&level,&CTX));
    D3D11_TEXTURE2D_DESC td={3840,2160,1,1,DXGI_FORMAT_R8G8B8A8_UNORM,{1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE,0,0};
    ID3D11Texture2D *world=0,*bb=0;
    ID3D11RenderTargetView *wr=0,*br=0;
    TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&world));
    TRY(ID3D11Device_CreateRenderTargetView(DEVICE,(ID3D11Resource*)world,0,&wr));
    ID3D11Texture2D *surface=0;
    ID3D11Texture2D *post[6]={0};
    ID3D11RenderTargetView *tempRT[6]={0};
    ID3D11ShaderResourceView *tempSRV[6]={0};
    ID3D11PixelShader *glowPS=0;
    for(int j=0;layers&&j<(int)nrt;j++){
        TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&post[j]));
        TRY(ID3D11Device_CreateRenderTargetView(DEVICE,(ID3D11Resource*)post[j],0,&tempRT[j]));
        TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)post[j],0,&tempSRV[j]));
    }
    TRY(ID3D11Device_CreatePixelShader(DEVICE,lightPassCode,sizeof(lightPassCode),NULL,&glowPS));

    TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&surface));
    TRY(ID3D11Device_CreateRenderTargetView(DEVICE,(ID3D11Resource*)surface,0,&surfaceView));
    TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)surface,0,&rawView));
    TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)world,0,&worldView));
    TRY(ID3D11Device_CreatePixelShader(DEVICE,fixtureCode,sizeof(fixtureCode),NULL,&gamePS));
    TRY(ID3D11Device_CreatePixelShader(DEVICE,solidCode,sizeof(solidCode),NULL,&playerPS));
    ID3D11Texture2D *ltex=0;
    td.Width=1920;td.Height=1080;
    TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,NULL,&ltex));
    TRY(ID3D11Device_CreateRenderTargetView(DEVICE,(ID3D11Resource*)ltex,NULL,&lm));
    TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)ltex,NULL,&ls));
    TRY(ID3D11Device_CreatePixelShader(DEVICE,lampMultiplyCode,sizeof(lampMultiplyCode),NULL,&lampPS));
    TRY(ID3D11Device_CreatePixelShader(DEVICE,landscapeCode,sizeof(landscapeCode),NULL,&landPS));
    D3D11_BUFFER_DESC cb={32,D3D11_USAGE_DEFAULT,D3D11_BIND_CONSTANT_BUFFER,0,0,0};
    TRY(ID3D11Device_CreateBuffer(DEVICE,&cb,NULL,&groundPosition));
    D3D11_BLEND_DESC blend={FALSE,FALSE,{{TRUE,D3D11_BLEND_ZERO,D3D11_BLEND_SRC_COLOR,D3D11_BLEND_OP_ADD,
        D3D11_BLEND_ONE,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,D3D11_COLOR_WRITE_ENABLE_ALL}}};
    TRY(ID3D11Device_CreateBlendState(DEVICE,&blend,&multiply));
    td.Width=td.Height=1;
    ID3D11Texture2D *dummy=0;
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    uint32_t *pixels=(uint32_t*)malloc(td.Width*td.Height*4u);assert(pixels);
    for(UINT j=0;j<td.Width*td.Height;j++)pixels[j]=0xffcda050;
    D3D11_SUBRESOURCE_DATA init={pixels,td.Width*4,0};
    TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,&init,&dummy));
    TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)dummy,0,&sprite));
    if(stressTags||(argc>12&&atoi(argv[12]))){
        D3D11_BLEND_DESC desc={FALSE,FALSE,{{TRUE,D3D11_BLEND_SRC_ALPHA,D3D11_BLEND_INV_SRC_ALPHA,D3D11_BLEND_OP_ADD,
            D3D11_BLEND_ONE,D3D11_BLEND_ZERO,D3D11_BLEND_OP_ADD,
            D3D11_COLOR_WRITE_ENABLE_RED|D3D11_COLOR_WRITE_ENABLE_GREEN|D3D11_COLOR_WRITE_ENABLE_BLUE}}};
        TRY(ID3D11Device_CreateBlendState(DEVICE,&desc,&tagBlend));
        ID3D11Texture2D *backing=0;
        pixels[0]=0x85000000u;
        TRY(ID3D11Device_CreateTexture2D(DEVICE,&td,&init,&backing));
        TRY(ID3D11Device_CreateShaderResourceView(DEVICE,(ID3D11Resource*)backing,0,&tagBacking));
        DROP(backing);
    }
    free(pixels);
    TRY(IDXGISwapChain_GetBuffer(CHAIN,0,&textureIID,(void**)&bb));
    TRY(ID3D11Device_CreateRenderTargetView(DEVICE,(ID3D11Resource*)bb,0,&br));
    assert(!IsWindowVisible(wnd));
    TRY(IDXGISwapChain_GetContainingOutput(CHAIN,&screen));
    showFrame(); assert(nativeCalls==1);
    vx.real=320;vy.real=180;
    assert(startGPU(DEVICE));testContext=CTX;
    d=DEVICE;c=CTX;atlas.srv=sprite;
    for(int j=0;j<7;j++)colours[j].srv=sprite;
    initDynamic();
    long long t=clockNow();
    for(int i=0;i<steps;i++){
        if(argc>3){long long begin=clockNow();while(clockNow()-begin<frequency*atoi(argv[3])/10000)YieldProcessor();}
        sceneAt=0;started=clockNow();
        *(float*)(camera+0x188)=(float)i*2;
        vx.real=320+i*2;
        sampleScene(&sceneCalls,640,360);
        sceneAt=clockNow();
        float color[]={.25f,.5f,.75f,1};
        ID3D11ShaderResourceView *input=rawView;
        for(unsigned k=0;k<layers;k++){
            float rgba[]={0,0,0,1};
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&tempRT[k%nrt],NULL);
            ID3D11DeviceContext_ClearRenderTargetView(CTX,tempRT[k%nrt],rgba);
            assert(sampleClear(NULL,NULL,&scale,2,42,clearArgs)==&scale);
            prim(0,0,3840,2160,1,input,k%2?gamePS:glowPS);
            if(k==4)prim(0,0,3840,2160,1,rawView,gamePS);
            input=tempSRV[k%nrt];
        }
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
        ID3D11DeviceContext_ClearRenderTargetView(CTX,wr,color);
        prim(0,0,3840,2160,1,input,gamePS);
        if(layers&&i>0&&path.enabled)assert(!mirror.failed&&mirror.refreshes==layers);
        if(rich){
            ID3D11DeviceContext_OMSetBlendState(CTX,multiply,NULL,~0u);
            prim(0,0,3840,2160,1,ls,lampPS);
            ID3D11DeviceContext_OMSetBlendState(CTX,NULL,NULL,~0u);
            if(modeMask==511&&mirror.queued&&!mirror.failed)allGroups++;
        }
        if(i%3==0)assert(sampleLight(&sceneCalls,0,&nativeCalls,0,0)==&nativeCalls);
        if(stressTags){
            for(int k=0;k<2;k++)fixturePortal(k,155+265*k+80*(i/40),250+40*k);
            for(int k=0;k<4;k++)fixtureTag(k,110+140*k+80*(i/40),90+45*k);
        }
        if(i%3!=2)assert(sampleBar(&sceneCalls,0,&hudCalls,2,0)==&hudCalls);
        assert(sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL)==&nativeCalls);
        for(unsigned k=0;k<ui;k++)prim(k*61%3390,350+k*101%1720,240,40,1,sprite,playerPS);
        if(i>0&&path.enabled){
            // Two 7-draw portal tags, four 13-draw nameplates, one
            // fixed minimap and two speech rows of 9 and 7 draws.
            assert(!overlay.failed&&overlay.calls==ui+(stressTags?2*7+4*13+1+9+7:0));
            if(stressTags&&path.cameraMoving)assert(overlay.tagged&&(!ui||overlay.post));
        }
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
        prim(0,0,3840,2160,0,worldView,gamePS);
        readyAt=clockNow();showFrame();
    }
    if(flight.ready){
        long long age=(clockNow()-flight.deadline)*1000000/frequency;
        HRESULT finish=presentTail(CTX,bb,CHAIN,1);
        printf("Drain: age us=%lld hr=%lx stale=%u, valid=%d path=%d unsafe=%u\n",
                age,finish,flight.old,history,path.enabled,unsafeStep);
        assert(finish==S_OK);
    }
    printf("drained, last partial window: prepared=%u flipped=%u early=%u expired=%u\n",flight.issued,flight.served,flight.early,flight.discarded);
    double elapsed=(clockNow()-t)/(double)frequency;
    printf("%u buffers: %.4fs, %u steps, %u %s, %u motion passes, %u skips, native=%d, logic/s=%.2f submitted/s=%.2f\n",buffers,elapsed,steps,submitted,synthetic?"offscreen submissions":"Present calls",drawn,dropped,nativeCalls,steps/elapsed,submitted/elapsed);
    unsigned num=0,p50=0,p95=0,p99=0;
    for(int j=0;j<2048;j++){
        num+=cpuTimes[j];
        if(!p50&&num*2>=steps)p50=j*5;
        if(!p95&&num*100>=steps*95)p95=j*5;
        if(!p99&&num*100>=steps*99)p99=j*5;
    }
    printf("Pre-submit cost in us: scene %.1f post+UI %.1f first %.1f p50 %u p95 %u p99 %u max %lld slow %u late starts %u\n",
        workScene*1e6/steps/frequency,workPost*1e6/steps/frequency,workFirst*1e6/steps/frequency,p50,p95,p99,overMax*1000000/frequency,slowCPU,lateStarts);
    if(slowCPU)printf("slow-only us: scene %.1f post+UI %.1f first %.1f lead %.1f all-lead %.1f max-lead %.1f\n",slowScene*1e6/slowCPU/frequency,slowPost*1e6/slowCPU/frequency,slowFirst*1e6/slowCPU/frequency,slowLead*1e6/slowCPU/frequency,workLead*1e6/steps/frequency,maxLead*1e6/frequency);
    printf("attempts=%u S_OK=%u occluded=%u offscreen=%u; no scanout.\n",attempts,completed,occluded,simulated);
    assert(attempts==completed+occluded+simulated && submitted==attempts);

    printf("pending window: control_ok=%u control_bad=%u replica=%u ready=%u probe_late=%u gap_max_us=%u\n",probes.accepted,probes.rejected,motionStats.requests,motionStats.ready,probes.missed,diag.peak);
    fflush(stdout);
    printf("probe window: total extra=%u movement=%u verified=%u sampled changes=%u hero=%u cached inputs=%u\n",probes.extra,probes.eligible,probes.verified,probes.verifiedChanged,probes.innerHero,passStats.frozenViews);
    assert(!probes.rejected);
    assert(probes.verified<=probes.eligible&&probes.verifiedChanged<=probes.verified);
    if(probes.accepted&&rich&&extras>=7&&allGroups==steps-1){
        for(int j=0;j<9;j++)assert(probes.passed[j]==probes.accepted);
        if(probes.verified>20)assert(probes.verifiedChanged*10>=probes.verified*9);
    }
    printf("distinct temporary surfaces=%u, total bank limit=%d\n",nrt,MAX_BANKS);
    printf("post-process layers=%u; clear calls=%u\n",layers,testClears);
    assert(testClears==steps*layers);
    assert(!mirror.allocations||steps<250);
    printf("HUD draws per step=%u\n",ui);
    if(stressTags){
        assert(npcCalls==steps*4&&portalCalls==steps*2&&speechCalls==steps);
        printf("NPC scripts=%u, portal scripts=%u, speech scripts=%u, 83 draws per step\n",
               npcCalls,portalCalls,speechCalls);
        stressTags=0;
    }else assert(!npcCalls&&!portalCalls&&!speechCalls);
    assert(entityCalls==(int)steps*extras);
    if(rich){
        printf("nine groups on same step=%u of %u, lamps=%u shadows=%u auras=%u\n",allGroups,steps,lampDraws,shadowDraws,auraDraws);
        assert(shadowDraws==steps&&lampDraws==steps&&auraDraws==steps);
        if(extras>=7)assert(allGroups>0);
    }
    rich=0;flight.armed=0;
    assert(sceneCalls==steps && hudCalls==steps && nativeCalls==1 && resultCalls==steps);
    assert(playerCalls==steps && lightCalls==steps/3 && barCalls==steps*2/3);
    assert(drawn==submitted-(testHz+59)/60 && submitted+dropped==(steps*testHz+59)/60 && moving==steps-1);
    assert(ADDR(unsigned,0x3dd255c)==steps);
    // Poison one pixel AFTER the last tracked primitive on purpose. An
    // entire replay must be discarded. Reject repeatedly until the
    // secondary actor branch sheds load, then the cooldown must recover.
    if(argc>8 && atoi(argv[8])){
        unsigned slowstart=motionStats.watch,firstRecovery=0;
        int restricted=0,hold=0,recovered=0;
        for(int i=0;i<112;i++){
            *(float*)(camera+0x188)+=1;
            vx.real+=1;
            sampleScene(&sceneCalls,640,360);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
            float q[4]={0,0,0,1};
            ID3D11DeviceContext_ClearRenderTargetView(CTX,wr,q);
            prim(0,0,3840,2160,1,rawView,gamePS);
            if(i<22)prim(41,37,1,1,0,sprite,playerPS);
            sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
            prim(0,0,3840,2160,0,worldView,gamePS);
            flight.armed=0;unsigned was=drawn;
            showFrame();
            if(flight.ready)assert(presentTail(CTX,bb,CHAIN,1)==S_OK);
            if(quality.heroOnly)restricted++;
            if(quality.quiet&&was==drawn)hold++;
            if(i>=22&&was<drawn&&!quality.quiet&&!firstRecovery)firstRecovery=i;
            if(i>=90&&was<drawn&&quality.quiet==0)recovered++;
        }
        assert(restricted>0&&hold>=9&&hold<42&&firstRecovery>=22&&firstRecovery<42&&recovered==22);
        printf("PASS one-pixel detector, guard held=%d, restricted=%d, resumed=%d / 22\n",hold,restricted,recovered);
        (void)slowstart;
        // Keep the hero stationary and move the camera under an active
        // safety hold. No object reconstruction, but full HUD-safe pan.
        quality.quiet=15;
        for(int i=0;i<10;i++){
            *(float*)(camera+0x188)+=1;
            sampleScene(&sceneCalls,640,360);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
            prim(0,0,3840,2160,1,rawView,gamePS);
            sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
            prim(50,50,80,25,1,sprite,playerPS);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
            prim(0,0,3840,2160,0,worldView,gamePS);
            assert(!wantHero&&!changes&&path.cameraMoving&&overlay.enabled);
            flight.armed=0;unsigned was=drawn;
            showFrame();
            if(flight.ready)assert(presentTail(CTX,bb,CHAIN,1)==S_OK);
            assert(was<drawn&&quality.quiet);
        }
        puts("PASS: 10 stationary-hero camera-only ticks through safety hold.");
        quality.quiet=0;
        // A deliberate poison also puts this instance in the direct
        // compatibility path. Exercise the complete real timer before
        // entering a fresh nine-group test. Do not clear the timer.
        unsigned restored=0,remaining=0,directTicks=0;
        for(int i=0;i<340&&restored<6;i++){
            *(float*)(camera+0x188)+=1;vx.real+=1;
            sampleScene(&sceneCalls,640,360);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
            prim(0,0,3840,2160,1,rawView,gamePS);
            sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
            ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
            prim(0,0,3840,2160,0,worldView,gamePS);
            if(!mirror.queued&&mirror.calls&&!mirror.failed)directTicks++;
            if(mirror.queued&&modeMask==15&&!mirror.failed)restored++;else restored=0;
            showFrame();remaining++;
        }
        printf("recovery test: %u compatibility ticks, %u elapsed, %u consecutive fully restored\n",directTicks,remaining,restored);
        assert(!earlyTicks&&!quality.heroOnly&&!quality.quiet&&directTicks>0&&restored==6);
        if(flight.ready)assert(presentTail(CTX,bb,CHAIN,1)==S_OK);
    }
    if(argc>12&&atoi(argv[12])){
        exercisePositions(camera,bb,br,wr,0);
        exercisePositions(camera,bb,br,wr,1);
    }
    if(argc>11&&atoi(argv[11]))checkFlight(camera,bb,br,wr);
    ADDR(BYTE,0x3900369)=0;
    unsigned beforeOff=nativeCalls;
    sampleScene(&sceneCalls,640,360);sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);showFrame();
    assert(!history && nativeCalls==beforeOff+1);ADDR(BYTE,0x3900369)=1;
    sampleScene(&sceneCalls,640,360);sampleScene(&sceneCalls,640,360);sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);showFrame();
    assert(!history && nativeCalls==beforeOff+2);
    unsigned old=drawn;
    for(int i=0;i<4;i++){
        *(float*)(camera+0x188)=(float)(i*200);
        sampleScene(&sceneCalls,640,360);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
        sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
        showFrame();
    }
    assert(drawn==old);
    for(int j=0;j<4;j++){
        copies=j%2?2:0;
        *(float*)(camera+0x188)+=2;
        sampleScene(&sceneCalls,640,360);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
        sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
        showFrame();
        assert(drawn==old && history==0 && gpu.source==0);
    }
    for(int j=0;j<(int)nrt;j++){DROP(post[j]);DROP(tempRT[j]);DROP(tempSRV[j]);}
    DROP(tagBlend);DROP(tagBacking);
    releaseDynamic();DROP(multiply);DROP(landPS);DROP(groundPosition);DROP(ltex);DROP(lm);DROP(ls);DROP(lampPS);DROP(glowPS);
    DROP(rawView); DROP(worldView); DROP(gamePS); DROP(surfaceView); DROP(surface); DROP(dummy);DROP(sprite);DROP(playerPS);
    ID3D11DeviceContext_OMSetRenderTargets(CTX,0,NULL,NULL);DROP(bb);DROP(br);
    TRY(IDXGISwapChain_ResizeBuffers(CHAIN,buffers,1280,720,DXGI_FORMAT_B8G8R8A8_UNORM,2));
    DROP(screen); resetGPU(); DROP(world); DROP(wr); DROP(CHAIN);DROP(CTX);DROP(DEVICE);
    assert(!IsWindowVisible(wnd));DestroyWindow(wnd);free(imageBase);
    puts("PASS: CPU callbacks, camera cuts, multiple views, VSync toggle and resize.");
    return 0;
}
