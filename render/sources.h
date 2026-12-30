/* Capture mutable, external shader inputs at the time of each use.
   Surface and atlas render targets can be cleared or updated again before
   Present. Mapped banks are already handled by the graph. Limit extra
   storage AND copies per tick; avoid creating copies of static art. */
enum { SAVED_IMAGES=24, SNAP_PIXELS=20*1024*1024 };
static struct {
    Snapshot item[SAVED_IMAGES];
    unsigned used[SAVED_IMAGES],pixels,count;
} sampled;
static void resetSources(void){
    if(sampled.count){
        for(unsigned i=0;i<SAVED_IMAGES;i++)sampled.used[i]=0;
        sampled.pixels=sampled.count=0;
    }
}
static void freeSources(void){
    for(int i=0;i<SAVED_IMAGES;i++)clearSnap(sampled.item+i);
    resetSources();
}
static int preserveInput(ID3D11DeviceContext *c,ID3D11Resource *r,ID3D11ShaderResourceView **view){
    D3D11_RESOURCE_DIMENSION dim;
    ID3D11Resource_GetType(r,&dim);
    if(dim!=D3D11_RESOURCE_DIMENSION_TEXTURE2D)return 1;
    D3D11_TEXTURE2D_DESC td;
    ID3D11Texture2D_GetDesc((ID3D11Texture2D*)r,&td);
    if(td.Usage!=D3D11_USAGE_DYNAMIC&&!(td.BindFlags&(D3D11_BIND_RENDER_TARGET|D3D11_BIND_UNORDERED_ACCESS)))return 1;
    // Unsupported inputs keep their live SRV and are covered by the
    // full RGB identity test. No writing to any game-owned resource.
    D3D11_SHADER_RESOURCE_VIEW_DESC sv;
    ID3D11ShaderResourceView_GetDesc(*view,&sv);
    if(sv.ViewDimension!=D3D11_SRV_DIMENSION_TEXTURE2D||sv.Format!=td.Format||
       (td.Format!=DXGI_FORMAT_R8G8B8A8_UNORM&&td.Format!=DXGI_FORMAT_B8G8R8A8_UNORM)||
       td.MipLevels!=1||td.SampleDesc.Count!=1||td.ArraySize!=1||
       sampled.count==SAVED_IMAGES||td.Width*td.Height>SNAP_PIXELS-sampled.pixels){
        passStats.liveViews++;
        return 1;
    }
    int best=-1;
    for(int i=0;i<SAVED_IMAGES;i++){
        Snapshot *s=sampled.item+i;
        if(sampled.used[i])continue;
        if(s->tex&&s->width==td.Width&&s->height==td.Height&&s->format==td.Format){best=i;break;}
        if(best<0||(!s->tex&&sampled.item[best].tex))best=i;
    }
    if(best<0)return 0;
    Snapshot *dst=sampled.item+best;
    if(!dst->tex||dst->width!=td.Width||dst->height!=td.Height||dst->format!=td.Format){
        clearSnap(dst);
        td.CPUAccessFlags=td.MiscFlags=td.SampleDesc.Quality=0;
        td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        td.Usage=D3D11_USAGE_DEFAULT;
        if(FAILED(ID3D11Device_CreateTexture2D(gpu.owner,&td,0,&dst->tex))||
           FAILED(ID3D11Device_CreateShaderResourceView(gpu.owner,(ID3D11Resource*)dst->tex,0,&dst->srv))){
            clearSnap(dst);return 0;
        }
        dst->width=td.Width;dst->height=td.Height;dst->format=td.Format;
    }
    ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)dst->tex,r);
    DROP((*view));
    *view=dst->srv;ID3D11ShaderResourceView_AddRef(*view);
    sampled.used[best]=1;sampled.count++;
    sampled.pixels+=td.Width*td.Height;passStats.frozenViews++;
    // Recycle idle allocations if a succession of unlike sizes could
    // otherwise retain more scratch memory than the per-tick limit.
    unsigned total=sampled.pixels;
    for(int i=0;i<SAVED_IMAGES;i++)if(!sampled.used[i]){
        Snapshot *s=sampled.item+i;
        if(s->width*s->height>SNAP_PIXELS-total)clearSnap(s);
        else total+=s->width*s->height;
    }
    return 1;
}
