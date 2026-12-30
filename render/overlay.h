/* Coverage of the HUD between the light cut and Present. Re-evaluate
   the same UI primitives on two private scratch targets, one black, one
   white. Equal RGB between UI and floor cannot punch holes in an opaque
   border. All actual game calls still run once, in their original order.
   The back buffer is never retained across Present or ResizeBuffers. */
typedef struct {
    Snapshot mask[2];
    ID3D11RenderTargetView *rt[2];
} Coverage;
static struct {
    // Until the first actual label draw, only one ordinary UI pair is
    // needed. From there on, preserve the native ordering for each of
    // the current presentation samples, regardless of how often
    // fixed panels and world labels alternate.
    Coverage fixed,original,phase[MAX_POSES];
    Point correction[MAX_POSES];
    int lockX,lockY;
    unsigned runs;
    ID3D11DeviceContext *context;
    ID3D11Texture2D *target;
    int enabled,failed,inTag,tagged,split,post,noMemory;
    unsigned calls;
} overlay;
static struct {
    unsigned calls,batches,pans,errors,runs,groups,portal,speech,dialog,npc,loot,number,level,actor,attached;
} tagStats;
static void finishOverlay(void){
    overlay.context=0;DROP(overlay.target);
}
static void discardOverlay(void){
    finishOverlay();
    overlay.lockX=overlay.lockY=overlay.runs=0;
    overlay.calls=overlay.enabled=overlay.failed=overlay.noMemory=0;
    overlay.inTag=overlay.tagged=overlay.split=overlay.post=0;
}
static void freeCoverage(Coverage *pass){
    for(int i=0;i<2;i++){DROP(pass->rt[i]);clearSnap(pass->mask+i);}
}
static void freeOverlay(void){
    discardOverlay();
    freeCoverage(&overlay.fixed);freeCoverage(&overlay.original);
    for(int i=0;i<MAX_POSES;i++)freeCoverage(&overlay.phase[i]);
}
static void beginOverlay(ID3D11DeviceContext *c,ID3D11Texture2D *src){
    discardOverlay();
    if(src&&c==mirror.context&&(!mirror.failed||mirror.captureHUD)){
        ID3D11Texture2D_AddRef(src);overlay.target=src;overlay.context=c;
    }
}
static int readyOverlay(ID3D11DeviceContext *c,Coverage *pass){
    static const float clear[2][4]={{0,0,0,0},{1,1,1,1}};
    D3D11_TEXTURE2D_DESC td;
    if(!validSurface((ID3D11Resource*)overlay.target,&td,0))return 0;
    td.Usage=D3D11_USAGE_DEFAULT;
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    td.CPUAccessFlags=td.MiscFlags=td.SampleDesc.Quality=0;
    for(int i=0;i<2;i++){
        Snapshot *s=pass->mask+i;
        if(!s->tex||!pass->rt[i]||s->width!=td.Width||s->height!=td.Height||s->format!=td.Format){
            DROP(pass->rt[i]);clearSnap(s);
            if(FAILED(ID3D11Device_CreateTexture2D(gpu.owner,&td,0,&s->tex))||
               FAILED(ID3D11Device_CreateRenderTargetView(gpu.owner,(ID3D11Resource*)s->tex,0,&pass->rt[i]))||
               FAILED(ID3D11Device_CreateShaderResourceView(gpu.owner,(ID3D11Resource*)s->tex,0,&s->srv))){
                DROP(pass->rt[i]);clearSnap(s);overlay.noMemory=1;return 0;
            }
            s->width=td.Width;s->height=td.Height;s->format=td.Format;
        }
        ID3D11DeviceContext_ClearRenderTargetView(c,pass->rt[i],clear[i]);
    }
    return 1;
}
static void stampCoverage(ID3D11DeviceContext *c,Coverage *pass,UINT n,UINT first){
    for(int i=0;i<2;i++){
        ID3D11DeviceContext_OMSetRenderTargets(c,1,&pass->rt[i],NULL);
        ID3D11DeviceContext_Draw(c,n,first);
    }
}
static void coverUI(ID3D11DeviceContext *c,UINT n,UINT first){
    ID3D11RenderTargetView *rt[8];
    ID3D11DepthStencilView *ds=0;
    ID3D11Resource *dest=0;
    ID3D11DeviceContext_OMGetRenderTargets(c,8,rt,&ds);
    int single=1;
    for(int i=1;i<8;i++)if(rt[i]){single=0;DROP(rt[i]);}
    if(!rt[0])goto done;
    ID3D11RenderTargetView_GetResource(rt[0],&dest);
    if(dest!=(ID3D11Resource*)overlay.target)goto done;
    if(!single||!depthSafe(c,ds)||overlay.calls>=1024){
        overlay.failed=1;goto done;
    }
    if(!overlay.inTag&&!overlay.tagged){
        if(!overlay.enabled&&!readyOverlay(c,&overlay.fixed)){overlay.failed=1;goto done;}
        overlay.enabled=1;
        stampCoverage(c,&overlay.fixed,n,first);
    }else if(overlay.inTag){
        D3D11_VIEWPORT v;
        UINT nv=1;
        ID3D11DeviceContext_RSGetViewports(c,&nv,&v);
        if(nv!=1||v.Width<=0||v.Height<=0||path.count<MIN_POSES||path.count>MAX_POSES){
            overlay.failed=1;goto done;
        }
        if(!overlay.tagged){
            if(!readyOverlay(c,&overlay.original)){overlay.failed=1;goto done;}
            for(int i=0;i<path.count;i++){
                if(!readyOverlay(c,&overlay.phase[i])){overlay.failed=1;goto done;}
            }
            overlay.split=overlay.enabled;
            overlay.tagged=1;
        }
        // Save original footprints separately. A black pixel, a glyph
        // matching the floor and a translucent plate all need erasing.
        stampCoverage(c,&overlay.original,n,first);
        for(int i=0;i<path.count;i++){
            D3D11_VIEWPORT moved=v;
            if(!overlay.lockX)moved.TopLeftX+=path.pan[i].x+overlay.correction[i].x;
            if(!overlay.lockY)moved.TopLeftY+=path.pan[i].y+overlay.correction[i].y;
            ID3D11DeviceContext_RSSetViewports(c,1,&moved);
            stampCoverage(c,&overlay.phase[i],n,first);
        }
        ID3D11DeviceContext_RSSetViewports(c,1,&v);
        tagStats.batches++;
        if(!overlay.runs||overlay.post){overlay.runs++;overlay.post=0;}
    }else{
        // An intervening fixed draw (e.g. the minimap before a guard
        // speaks) keeps the original viewport in each mask.
        for(int i=0;i<path.count;i++)stampCoverage(c,&overlay.phase[i],n,first);
        overlay.post=1;
    }
    ID3D11DeviceContext_OMSetRenderTargets(c,1,rt,ds);
    overlay.calls++;
done:
    DROP(dest);DROP(ds);DROP(rt[0]);
}
