/* Explicitly exercise the optional split even when the workstation never
   misses a single refresh in the measured section of present_test. */
#define OK(x) assert(SUCCEEDED(x))
static void inspectRed(ID3D11Texture2D *bb){
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D_GetDesc(bb,&td);
    assert(td.Format==DXGI_FORMAT_B8G8R8A8_UNORM);
    td.Usage=D3D11_USAGE_STAGING;td.BindFlags=td.MiscFlags=0;
    td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D *copy=0;
    OK(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&copy));
    ID3D11DeviceContext_CopyResource(CTX,(ID3D11Resource*)copy,(ID3D11Resource*)bb);
    D3D11_MAPPED_SUBRESOURCE m;
    OK(ID3D11DeviceContext_Map(CTX,(ID3D11Resource*)copy,0,D3D11_MAP_READ,0,&m));
    for(unsigned y=0;y<td.Height;y++){
        const UINT *row=(const UINT*)((BYTE*)m.pData+y*m.RowPitch);
        for(unsigned x=0;x<td.Width;x++)assert(row[x]==0xffff0000u);
    }
    ID3D11DeviceContext_Unmap(CTX,(ID3D11Resource*)copy,0);DROP(copy);
}
static void forceStage(BYTE *camera,ID3D11RenderTargetView *wr,ID3D11RenderTargetView *br){
    assert(!flight.ready);
    for(int i=0;i<4&&!flight.ready;i++){
        flight.armed=90;
        *(float*)(camera+0x188)+=1;vx.real+=1;
        sampleScene(&sceneCalls,640,360);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
        prim(0,0,3840,2160,1,rawView,gamePS);
        sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
        prim(104,167,300,45,1,sprite,playerPS);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
        prim(0,0,3840,2160,0,worldView,gamePS);
        showFrame();
    }
    assert(flight.ready&&gpu.tail.tex&&gpu.tail.width==3840&&gpu.tail.height==2160);
}
static void checkFlight(BYTE *camera,ID3D11Texture2D *bb,ID3D11RenderTargetView *br,ID3D11RenderTargetView *wr){
    unsigned noextras=extras,other=missions;extras=missions=0;
    forceStage(camera,wr,br);
    unsigned old=submitted;
    // A private render target is active. The next frame has already
    // written to this back buffer. Preserve all of it across the flip.
    const float red[]={1.f,0.f,0.f,1.f};
    ID3D11DeviceContext_ClearRenderTargetView(CTX,br,red);
    *(float*)(camera+0x188)+=1;vx.real+=1;
    flight.deadline=clockNow();
    sampleScene(&sceneCalls,640,360);
    assert(submitted==old+1&&!flight.ready);
    ID3D11RenderTargetView *bound=0;
    ID3D11DeviceContext_OMGetRenderTargets(CTX,1,&bound,0);
    assert(bound==surfaceView);DROP(bound);
    inspectRed(bb);
    puts("PASS early Present preserves all 8294400 prior back-buffer pixels and offscreen binding");
    assert(!flight.ready);
    flight.armed=0;showFrame();
    forceStage(camera,wr,br);
    old=submitted;
    // Refuse the candidate without advancing the probe serial, overwriting
    // the current image or consuming a real VBlank.
    unsigned serial=probes.serial;
    ID3D11DeviceContext_ClearRenderTargetView(CTX,br,red);
    int savedReady=history;
    for(int i=0;i<13;i++){
        flight.deadline=clockNow();flight.ready=1;
        switch(i){
            case 0:cam.room++;break;
            case 1:cam.x+=410;break;
            case 2:cam.id++;break;
            case 3:gpu.final.width--;break;
            case 4:gpu.final.height--;break;
            case 5:gpu.final.format++;break;
            case 6:ADDR(BYTE,0x3900369)=0;break;
            case 7:flight.window++;break;
            case 8:flight.chain++;break;
            case 9:history=0;break;
            case 10:unsafeStep=1;break;
            case 11:flight.deadline-=frequency/18;break;
            case 12:flight.deadline+=frequency/9;break;
        }
        assert(presentTail(CTX,bb,CHAIN,1)==S_FALSE);
        assert(!flight.ready&&old==submitted&&probes.serial==serial);
        history=savedReady;unsafeStep=0;cam=last;
        ADDR(BYTE,0x3900369)=1;
        gpu.final.width=gpu.tail.width;gpu.final.height=gpu.tail.height;gpu.final.format=gpu.tail.format;
        flight.chain=(uintptr_t)CHAIN;flight.window=(uintptr_t)WINDOW;
    }
    inspectRed(bb);
    puts("PASS 13 stale-frame guards, no flip / no probe / no altered pixel");
    flight.ready=1;flight.deadline=clockNow();
    ADDR(BYTE,0x3900369)=0;showFrame();
    assert(!flight.ready&&!history&&!flight.armed&&submitted==old);
    ADDR(BYTE,0x3900369)=1;
    forceStage(camera,wr,br);old=submitted;
    flight.deadline=clockNow();gpu.separated=1;
    assert(presentTail(CTX,bb,CHAIN,0)==S_OK&&!flight.ready&&submitted==old+1);
    assert(presentTail(CTX,bb,CHAIN,0)==S_FALSE&&submitted==old+1);
    flight.armed=0;history=0;
    puts("PASS late path delivered exactly once, VSync off discarded pending image");
    extras=noextras;missions=other;
}
#undef OK
