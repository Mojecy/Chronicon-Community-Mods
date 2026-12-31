/* Duplicate only GPU primitives after the first moving object. One
   untranslated control and two to four shifted copies, same ordering,
   textures, lighting, blend and clipping as the actual frame. */
enum { CONTROL=MAX_POSES, MAX_BANKS=10, MAX_MIRROR_DRAWS=1152 };
typedef struct {
    Snapshot snap[CONTROL+1];
    ID3D11RenderTargetView *rt[CONTROL+1];
    ID3D11Resource *original;
} Bank;
typedef struct {
    Bank banks[MAX_BANKS];
    ID3D11DeviceContext *context;
    unsigned w,h,problem,peak,widthFault,heightFault,formatFault;
    int count,failed,finished,captureHUD,queued;
    unsigned calls,swaps,shifted,cleared,refreshes,allocations;
    const Shift *shift;
    Bank *lit,*lightPlane,*primary;
    unsigned lighting,lightConsumed,panOnReject;
} Replay;
static Replay mirror;
static Bank *lookupBank(ID3D11Resource *r);
#include "record.h"
static void releaseTargets(void){
    for(int b=0;b<MAX_BANKS;b++)DROP(mirror.banks[b].original);
    mirror.context=0;mirror.shift=0;
}
static void discardReplay(void){
    resetStream();
    releaseTargets();
    mirror.failed=mirror.finished=mirror.count=mirror.captureHUD=0;
    mirror.lighting=mirror.lightConsumed=mirror.panOnReject=0;mirror.lightPlane=mirror.primary=mirror.lit=0;mirror.problem=0;mirror.calls=mirror.swaps=mirror.shifted=0;
    mirror.cleared=mirror.refreshes=0;
}
static void freeReplay(void){
    freeStream();
    discardReplay();
    for(int b=0;b<MAX_BANKS;b++)for(int i=0;i<=CONTROL;i++){
        DROP(mirror.banks[b].rt[i]);
        clearSnap(&mirror.banks[b].snap[i]);
    }
}
static void armReplay(ID3D11DeviceContext*c,int count,unsigned w,unsigned h){
    discardReplay();
    if(count>=MIN_POSES&&count<=MAX_POSES){
        mirror.context=c;
        mirror.queued=!earlyTicks;
        mirror.count=count;
        mirror.w=w;mirror.h=h;
    }
}
static Bank *lookupBank(ID3D11Resource *r){
    if(r)for(int b=0;b<MAX_BANKS;b++)if(mirror.banks[b].original==r)return &mirror.banks[b];
    return 0;
}
static int validSurface(ID3D11Resource *r,D3D11_TEXTURE2D_DESC *td,int auxiliary){
    D3D11_RESOURCE_DIMENSION dim;
    ID3D11Resource_GetType(r,&dim);
    if(dim!=D3D11_RESOURCE_DIMENSION_TEXTURE2D)return 0;
    ID3D11Texture2D_GetDesc((ID3D11Texture2D*)r,td);
    // Only auxiliary maps and dependent screen passes may have reduced
    // dimensions. Never interpret their texels as world or HUD coordinates.
    int exact=td->Width==mirror.w&&td->Height==mirror.h;
    int reduced=auxiliary&&td->Width>=16&&td->Height>=16&&
                td->Width<=mirror.w&&td->Height<=mirror.h;
    return (exact||reduced)&&td->MipLevels==1&&td->ArraySize==1&&
           td->SampleDesc.Count==1&&(td->Format==DXGI_FORMAT_R8G8B8A8_UNORM||
           td->Format==DXGI_FORMAT_B8G8R8A8_UNORM||
           (auxiliary&&(td->Format==DXGI_FORMAT_R16G16B16A16_FLOAT||
                       td->Format==DXGI_FORMAT_R10G10B10A2_UNORM)));
}
static void seedSurface(ID3D11DeviceContext *c,Bank *b,int j,ID3D11Resource *r,int black){
    static const float dark[4]={0,0,0,1};
    if(black)ID3D11DeviceContext_ClearRenderTargetView(c,b->rt[j],dark);
    else ID3D11DeviceContext_CopyResource(c,(ID3D11Resource*)b->snap[j].tex,r);
}
static Bank *initBank(ID3D11DeviceContext *c,ID3D11Resource *r,Bank *source,int black){
    D3D11_TEXTURE2D_DESC td;
    if(!validSurface(r,&td,source!=0||mirror.lighting)){
        mirror.problem=1;
        D3D11_RESOURCE_DIMENSION dim;
        ID3D11Resource_GetType(r,&dim);
        if(dim==D3D11_RESOURCE_DIMENSION_TEXTURE2D){
            mirror.widthFault=td.Width;mirror.heightFault=td.Height;mirror.formatFault=td.Format;
        }
        return 0;
    }
    // Keep the RGBA ping-pong pair separate from a BGRA back buffer.
    // The queued route needs at most a seed and a single reusable
    // destination per target, independent of the refresh rate. Only
    // the immediate compatibility route allocates a target per pose.
    Bank *b=0;
    int best=-1;
    for(int k=0;k<MAX_BANKS;k++){
        Bank *q=&mirror.banks[k];
        // Do not evict a source until the world is sealed. A later glow
        // pass can still read a surface older than the most recent pass.
        if(q==source||q->original)continue;
        Snapshot *s=&q->snap[CONTROL];
        int score=s->format==td.Format&&s->width==td.Width&&s->height==td.Height?
            (black||q->snap[0].tex?4:3):!s->tex;
        if(score>best){b=q;best=score;}
    }
    if(!b){mirror.problem=2;return 0;}
    DROP(b->original);
    td.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;
    td.CPUAccessFlags=td.MiscFlags=td.SampleDesc.Quality=0;
    td.Usage=D3D11_USAGE_DEFAULT;
    for(int j=0;j<=CONTROL;j++){
        if(mirror.queued){if(j!=CONTROL&&(black||j!=0))continue;}
        else if(j>=mirror.count&&j!=CONTROL)continue;
        Snapshot *s=b->snap+j;
        if(!s->tex||!b->rt[j]||s->width!=td.Width||s->height!=td.Height||s->format!=td.Format){
            DROP(b->rt[j]);clearSnap(s);
            if(FAILED(ID3D11Device_CreateTexture2D(gpu.owner,&td,0,&s->tex)) ||
               FAILED(ID3D11Device_CreateShaderResourceView(gpu.owner,(ID3D11Resource*)s->tex,0,&s->srv)) ||
               FAILED(ID3D11Device_CreateRenderTargetView(gpu.owner,(ID3D11Resource*)s->tex,0,&b->rt[j]))){
                DROP(b->rt[j]);clearSnap(s);mirror.problem=3;return 0;
            }
            s->width=td.Width;s->height=td.Height;s->format=td.Format;
            mirror.allocations++;
        }
        if(!mirror.queued||j==0)seedSurface(c,b,j,r,black);
    }
    ID3D11Resource_AddRef(r);b->original=r;
    unsigned live=0;
    for(int i=0;i<MAX_BANKS;i++)live+=mirror.banks[i].original!=0;
    if(live>mirror.peak)mirror.peak=live;
    return b;
}
static int depthSafe(ID3D11DeviceContext *c,ID3D11DepthStencilView *ds){
    if(!ds)return 1;
    ID3D11DepthStencilState *state=0;UINT ref;
    ID3D11DeviceContext_OMGetDepthStencilState(c,&state,&ref);
    if(!state)return 0;
    D3D11_DEPTH_STENCIL_DESC dd;
    ID3D11DepthStencilState_GetDesc(state,&dd);
    DROP(state);
    return (!dd.DepthEnable||dd.DepthFunc==D3D11_COMPARISON_ALWAYS)&&!dd.StencilEnable;
}
static void replicate(ID3D11DeviceContext *c,UINT n,UINT first){
    // This code is called before the runner's Draw. Every branch converges
    // on one original Draw. No write to any engine-owned depth buffer.
    ID3D11RenderTargetView *rt[8];
    ID3D11DepthStencilView *ds=0;
    ID3D11Resource *dest=0;
    ID3D11ShaderResourceView *views[SAMP]={0};
    Bank *sources[SAMP]={0};
    ID3D11DeviceContext_OMGetRenderTargets(c,8,rt,&ds);
    int single=rt[0]!=0;
    for(int i=1;i<8;i++)if(rt[i]){single=0;DROP(rt[i]);}
    if(!single){mirror.failed=1;goto done;}
    ID3D11RenderTargetView_GetResource(rt[0],&dest);
    if(!dest){mirror.failed=1;goto done;}
    Bank *to=lookupBank(dest),*from=0;
    int black=mirror.cleared;
    mirror.cleared=0;
    int shift=mirror.shift&&mirror.shift->active;
    // A player pass into a private effect surface has different coordinates.
    // Never apply a full-resolution movement offset on that target.
    if(shift&&gpu.painting&&gpu.source&&dest!=(ID3D11Resource*)gpu.source){mirror.failed=2;goto done;}
    // A full-screen pass may use t0 for noise and t1 for the world.
    // Discover dependencies before rejecting a new destination. A missed
    // edge can freeze an unshifted image and still pass the control test.
    ID3D11DeviceContext_PSGetShaderResources(c,0,SAMP,views);
    if(mirror.calls)for(unsigned i=0;i<SAMP;i++){
        if(!views[i])continue;
        ID3D11Resource *input=0;
        ID3D11ShaderResourceView_GetResource(views[i],&input);
        Bank *b=lookupBank(input);
        DROP(input);
        if(!b)continue;
        if(to==b){mirror.problem=4;mirror.failed=3;goto done;}
        D3D11_SHADER_RESOURCE_VIEW_DESC sv;
        ID3D11ShaderResourceView_GetDesc(views[i],&sv);
        if(sv.ViewDimension!=D3D11_SRV_DIMENSION_TEXTURE2D||sv.Format!=b->snap[CONTROL].format){
            mirror.failed=4;goto done;
        }
        sources[i]=b;
        if(!from)from=b;
    }
    if(!to&&!from&&!shift)goto done;  // independent light map or another surface
    if(!to&&mirror.calls&&!from&&(mirror.primary||mirror.lighting)){mirror.failed=2;goto done;}
    unsigned begin=black?2:!to;
    if(!to)to=initBank(c,dest,from,black);
    else if(black&&!mirror.queued){
        for(int j=0;j<=CONTROL;j++)if(j<mirror.count||j==CONTROL)seedSurface(c,to,j,dest,1);
    }
    if(black)++mirror.refreshes;
    if(!to||to==from){if(to)mirror.problem=4;mirror.failed=3;goto done;}
    if(mirror.lighting){
        if((mirror.lightPlane&&mirror.lightPlane!=to)||mirror.primary){mirror.failed=2;goto done;}
        mirror.lightPlane=to;
    }else if(to!=mirror.lightPlane&&!mirror.primary)mirror.primary=to;
    if(shift&&!mirror.lighting&&to!=mirror.primary){mirror.failed=2;goto done;}
    if(from){
        if(shift){mirror.failed=2;goto done;}
        for(unsigned i=0;i<SAMP;i++)
            if(sources[i]&&sources[i]==mirror.lightPlane)mirror.lightConsumed=1;
        mirror.swaps++;
    }
    UINT nvp=1;
    D3D11_VIEWPORT vp;
    ID3D11DeviceContext_RSGetViewports(c,&nvp,&vp);
    if(nvp!=1||vp.Width<=0||vp.Height<=0||!depthSafe(c,ds)){
        mirror.failed=5;goto done;
    }
    if(mirror.calls>=MAX_MIRROR_DRAWS){mirror.failed=6;goto done;}
    if(shift)mirror.shifted++;
    if(mirror.queued){
        const Shift *apply=shift?mirror.shift:0;
        Shift scaled;
        if(apply&&mirror.lighting){
            double sx=(double)to->snap[CONTROL].width/mirror.w;
            double sy=(double)to->snap[CONTROL].height/mirror.h;
            scaled.active=0;
            for(int j=0;j<mirror.count;j++){
                scaled.pixels[j].x=pixel(apply->pixels[j].x*sx);
                scaled.pixels[j].y=pixel(apply->pixels[j].y*sy);
                if(scaled.pixels[j].x||scaled.pixels[j].y)scaled.active=1;
            }
            // Sub-texel travel may round to a fully static lamp map.
            // Do not credit that as an interpolated lamp.
            if(!scaled.active)mirror.shifted--;
            apply=&scaled;
        }
        if(!capturePacket(c,to,n,first,begin,&vp,apply,views,sources))mirror.failed=9;
        else mirror.calls++;
        goto done;
    }
    // Render the control first. It sees exactly the unmodified viewport.
    for(int j=-1;j<mirror.count;j++){
        int k=j<0?CONTROL:j;
        ID3D11DeviceContext_OMSetRenderTargets(c,1,&to->rt[k],0);
        if(from)for(unsigned i=0;i<SAMP;i++)if(sources[i])
            ID3D11DeviceContext_PSSetShaderResources(c,i,1,&sources[i]->snap[k].srv);
        if(shift&&j>=0){
            D3D11_VIEWPORT moved=vp;
            moved.TopLeftX+=(float)mirror.shift->pixels[j].x;
            moved.TopLeftY+=(float)mirror.shift->pixels[j].y;
            ID3D11DeviceContext_RSSetViewports(c,1,&moved);
        }
        ID3D11DeviceContext_Draw(c,n,first);
    }
    if(shift)ID3D11DeviceContext_RSSetViewports(c,1,&vp);
    if(from)ID3D11DeviceContext_PSSetShaderResources(c,0,SAMP,views);
    ID3D11DeviceContext_OMSetRenderTargets(c,1,rt,ds);
    ++mirror.calls;
done:
    for(unsigned i=0;i<SAMP;i++)DROP(views[i]);
    DROP(dest);DROP(ds);DROP(rt[0]);
}
#include "overlay.h"
void samplePrimitive(ID3D11DeviceContext *c,UINT n,UINT first){
    if(n&&c==mirror.context&&!mirror.failed&&(mirror.calls||mirror.shift))
        replicate(c,n,first);
    if(n&&c==overlay.context&&!overlay.failed)coverUI(c,n,first);
    if(n&&c==gpu.painting)++gpu.covered;
    ID3D11DeviceContext_Draw(c,n,first);
}
static void sealReplay(ID3D11Texture2D *world){
    if(!mirror.failed&&mirror.calls){
        mirror.lit=lookupBank((ID3D11Resource*)world);
        if(!mirror.lit)mirror.failed=7;
    }
    mirror.finished=1;
    releaseTargets();
}
