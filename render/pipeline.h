/* The last image is completely drawn on its own 60 Hz tick. When the
   driver blocks, reserve that final flip for a safe point in the next
   native scene or just after the scene has been saved. This gives game logic a head start and leaves
   the whole following refresh for validation and the new poses. Never
   keep a game buffer, context, command list or instance alive between ticks. */
static struct {
    unsigned ready,armed,issued,discarded,served,failed,early,heavy;
    unsigned mask,subject,moving,old,high;
    unsigned maxWork;
    int x,y,dx,dy;
    uintptr_t chain,window;
    long long deadline;
} flight;
static void cancelTail(void){
    if(!flight.ready)return;
    flight.ready=0;flight.discarded++;dropped++;
    motionStats.priorReady=0;
}
// Draw the final pose in the gap *before* the penultimate blocking
// flip. Avoid a second read of the back buffer on this critical path.
static int prepareTail(ID3D11DeviceContext *c,int i,int use){
    if(!flight.armed||flight.ready||!path.enabled||i>=path.count)return 0;
    Snapshot *s=&gpu.tail;
    if(!s->tex||s->width!=gpu.final.width||s->height!=gpu.final.height||s->format!=gpu.final.format){
        clearSnap(s);
        D3D11_TEXTURE2D_DESC td={gpu.final.width,gpu.final.height,1,1,gpu.final.format,
            {1,0},D3D11_USAGE_DEFAULT,D3D11_BIND_RENDER_TARGET,0,0};
        if(FAILED(ID3D11Device_CreateTexture2D(gpu.owner,&td,0,&s->tex))){
            flight.failed++;flight.armed=0;return 0;
        }
        s->width=td.Width;s->height=td.Height;s->format=td.Format;
    }
    if(!render(c,s->tex,path.delta,path.pan[i],use?i:-1)){
        flight.failed++;flight.armed=0;return 0;
    }
    flight.x=pixel(cam.x*path.sx)-path.pan[i].x;
    flight.y=pixel(cam.y*path.sy)-path.pan[i].y;
    flight.dx=path.delta.x;flight.dy=path.delta.y;flight.moving=path.cameraMoving;
    flight.mask=use?modeMask|(mirror.queued?512u:0):0;
    flight.subject=use&&heroMotion;
    flight.chain=(uintptr_t)CHAIN;flight.window=(uintptr_t)WINDOW;
    return 1;
}
static HRESULT presentTail(ID3D11DeviceContext *c,ID3D11Texture2D *back,IDXGISwapChain *sc,int early){
    if(!flight.ready)return S_FALSE;
    long long now=clockNow();
    long long stale=cycle.rate>3*LOGIC_HZ ? (2*frequency)/cycle.rate : frequency/90;
    if(now>flight.deadline+stale||now<flight.deadline-frequency/60){
        flight.old++;cancelTail();return S_FALSE;
    }
    if(!history||!path.enabled||unsafeStep||(!early&&!gpu.separated)||!gpu.tail.tex||
       flight.chain!=(uintptr_t)sc||flight.window!=(uintptr_t)WINDOW||
       gpu.tail.width!=gpu.final.width||gpu.tail.height!=gpu.final.height||
       gpu.tail.format!=gpu.final.format||!similarView(&last,&cam)||!enabled()){
        cancelTail();return S_FALSE;
    }
    ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)back,(ID3D11Resource*)gpu.tail.tex);
    recordProbe(DEVICE,c,back,&gpu.tail,0,1,flight.subject,1,flight.mask,1);
    pace(flight.deadline);
    HRESULT hr=IDXGISwapChain_Present(sc,1,0);
    if(hr!=S_OK){cancelTail();flight.armed=0;return hr==S_FALSE?E_FAIL:hr;}
    flight.ready=0;flight.served++;submitted++;drawn++;sampleReturn();
    observePanAt(flight.x,flight.y,1,flight.moving,flight.dx,flight.dy);
    if(early)flight.early++;
    return S_OK;
}
/* At this point the room, camera and player continuity have been
   checked, and the game is drawing to its private world texture.
   Only operate on a sole offscreen RTV. Save and restore the complete
   swap-chain contents, and do not touch the runner's bound D3D state. */
static void beforePlayer(void){
    if(!flight.ready||!history||!gpu.source||!gpu.tail.tex||gpu.owner!=DEVICE||
       flight.chain!=(uintptr_t)CHAIN||flight.window!=(uintptr_t)WINDOW||
       gpu.rawW!=gpu.tail.width||gpu.rawH!=gpu.tail.height||!similarView(&last,&cam))return;
    if(cycle.lastDone){
        // Hysteresis: retain the split only while real CPU work is
        // consistently consuming the bulk of a vertical blank interval.
        long long lead=clockNow()-cycle.lastDone;
        if(lead>0&&lead<frequency){
            unsigned work=(unsigned)(lead*1000000/frequency);
            if(work>flight.maxWork)flight.maxWork=work;
            if(work>6100)flight.high++;
        }
        if(lead*cycle.rate>frequency*704/1000&&lead*cycle.rate<frequency*160/145){
            if(++flight.heavy>=4){flight.armed=360;flight.heavy=0;}
        }else flight.heavy=0;
    }
    ID3D11DeviceContext *c=CTX;
    IDXGISwapChain *sc=CHAIN;
    DXGI_SWAP_CHAIN_DESC desc;
    if(FAILED(IDXGISwapChain_GetDesc(sc,&desc))||desc.OutputWindow!=WINDOW||
       desc.SampleDesc.Count!=1||ADDR(int,0x3dd23f4)!=0)return;
    ID3D11RenderTargetView *rt[8];
    ID3D11DeviceContext_OMGetRenderTargets(c,8,rt,0);
    int single=rt[0]!=0;
    DROP(rt[0]);
    for(int i=1;i<8;i++)if(rt[i]){single=0;DROP(rt[i]);}
    if(!single)return;
    ID3D11Texture2D *back=0;
    if(FAILED(IDXGISwapChain_GetBuffer(sc,0,&textureIID,(void**)&back))||!back)return;
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D_GetDesc(back,&td);
    if(back!=gpu.source&&td.Width==gpu.tail.width&&td.Height==gpu.tail.height&&
       td.Format==gpu.tail.format&&td.SampleDesc.Count==1&&
       !(td.BindFlags&(D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_UNORDERED_ACCESS))&&
       snapshot(DEVICE,c,&gpu.final,back)){
        HRESULT hr=presentTail(c,back,sc,1);
        if(hr!=S_FALSE)ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)back,(ID3D11Resource*)gpu.final.tex);
        if(hr!=S_FALSE&&hr!=S_OK){
            history=0;flight.armed=0;retry=120;breakSamples();
        }
    }
    DROP(back);
}
