#include "extra_shader.h"
static ID3D11PixelShader *heatFixturePS;
static unsigned preserved;
static ID3D11SamplerState *expectedSampler[SAMP];
static void verifyBindings(ID3D11ShaderResourceView *t0,ID3D11ShaderResourceView *t1){
    ID3D11ShaderResourceView *bound[SAMP];
    ID3D11SamplerState *samplers[SAMP];
    ID3D11DeviceContext_PSGetSamplers(c,0,SAMP,samplers);
    ID3D11DeviceContext_PSGetShaderResources(c,0,SAMP,bound);
    for(int j=0;j<SAMP;j++){
        ID3D11ShaderResourceView *expected=j==0?t0:j==1?t1:j==3?colours[1].srv:j==7?atlas.srv:0;
        CK(bound[j]==expected&&samplers[j]==expectedSampler[j]);
        DROP(bound[j]);DROP(samplers[j]);
    }
    preserved++;
}
static void extraTarget(Surface *dest){
    target=dest;
    bind(target);
    const float bg[4]={0,0,0,1};
    ID3D11DeviceContext_ClearRenderTargetView(c,dest->rt,bg);
    if(replay)mirror.cleared=1;
}
static void extraPass(Surface *t0,Surface *t1,ID3D11PixelShader *shader){
    ID3D11ShaderResourceView *expect=t1?t1->srv:0,*empty=0;
    ID3D11DeviceContext_PSSetShaderResources(c,1,1,&expect);
    draw(0,0,W,H,t0->srv,shader,NULL,0);
    verifyBindings(t0->srv,expect);
    ID3D11DeviceContext_PSSetShaderResources(c,1,1,&empty);
}
static void extraScene(int which,int recording,int variant){
    slot=which; replay=recording;
    target=&a;bind(target);
    draw(0,0,W,H,pattern.srv,gamePS,NULL,0);
    if(replay) CK(beginPlayer(d,c));
    int x=(int)(W/2),y=(int)(H*37/100);
    box(x-22,y-46,44,87,0,0,&one);
    box(x-20,y-42,40,81,1,0,&one);
    box(x-25,y-44,50,22,3,0,&one);
    box(x-16,y-25,32,8,4,0,&one);
    spriteAt(x-35,y-49,&one);
    if(replay){ CK(endPlayer(d,c)); CK(endView(d,c)); }
    extraTarget(&b);
    if(variant==0){
        extraPass(&pattern,&a,heatFixturePS);
    }else if(variant==1){
        extraPass(&a,NULL,gammaPS);
        extraTarget(&ping);
        extraPass(&b,&a,twoMapsPS);
    }else{
        extraPass(&a,NULL,gammaPS);
    }
    target=&a;bind(target);
    extraPass(variant==1?&ping:&b,NULL,gamePS);
}
static int testInputs(void){
    CK(SAMP==8);
    for(int i=0;i<SAMP;i++){
        if(i==2||i==4||i==6)continue;
        D3D11_SAMPLER_DESC desc={0};
        desc.Filter=D3D11_FILTER_MIN_MAG_MIP_POINT;
        desc.AddressU=desc.AddressV=desc.AddressW=i?D3D11_TEXTURE_ADDRESS_CLAMP:D3D11_TEXTURE_ADDRESS_WRAP;
        desc.ComparisonFunc=D3D11_COMPARISON_NEVER;
        desc.MaxLOD=8.f+i;
        desc.MaxAnisotropy=1;
        OK(ID3D11Device_CreateSamplerState(d,&desc,&expectedSampler[i]));
    }
    ID3D11DeviceContext_PSSetSamplers(c,0,SAMP,expectedSampler);
    ID3D11DeviceContext_PSSetShaderResources(c,3,1,&colours[1].srv);
    ID3D11DeviceContext_PSSetShaderResources(c,7,1,&atlas.srv);
    OK(ID3D11Device_CreatePixelShader(d,heatFixtureCode,sizeof(heatFixtureCode),0,&heatFixturePS));
    OK(ID3D11Device_CreatePixelShader(d,twoMapsCode,sizeof(twoMapsCode),0,&twoMapsPS));
    int outcomes=0;
    for(int direct=0;direct<2;direct++)for(int variant=0;variant<3;variant++){
        earlyTicks=direct?300:0;
        one.active=1;
        one.pixels[0]=(Point){-12,-6};
        one.pixels[1]=(Point){-7,-4};
        one.pixels[2]=(Point){5,2};
        one.pixels[3]=(Point){0,0};
        CK(snapshot(d,c,&gpu.layer[gpu.current],previous.tex));
        armReplay(c,4,W,H);
        extraScene(-1,1,variant);
        readRGB(&a,reference);
        CK(takeWorld(d,c)&&mirror.lit&&!mirror.failed);
        CK(validateCopy(c));
        unsigned bad=checkGate();
        verifyBindings(variant==1?ping.srv:b.srv,0);
        finishOverlay();
        replay=0;
        bind(&back);target=&back;
        draw(0,0,W,H,a.srv,gamePS,NULL,0);
        readRGB(&back,original);
        CK(takeFinal(d,c,back.tex));
        printf("%-6s %-11s gate=%u swaps=%u clears=%u",direct?"direct":"queued",
               variant==0?"noise+world":variant==1?"both-active":"t0-only",bad,mirror.swaps,mirror.refreshes);
        int fail=bad!=0;
        for(int i=0;i<4;i++){
            Point pan={-one.pixels[i].x,-one.pixels[i].y};
            Point travel={12,6};
            CK(render(c,back.tex,travel,pan,i));
            verifyBindings(i?(variant==1?ping.srv:b.srv):a.srv,0);
            readRGB(&back,observed);
            extraScene(i,0,variant);
            readRGB(&a,wanted);
            unsigned mismatch=0,frozen=0,affected=0;
            for(int y=0;y<(int)H;y++)for(int x=0;x<(int)W;x++){
                int u=x-pan.x,v=y-pan.y;
                if(u<0||v<0||u>=(int)W||v>=(int)H)continue;
                int pos=y*W+x,q=v*W+u;
                unsigned got=observed[pos]&0xffffffu;
                unsigned correct=wanted[q]&0xffffffu;
                unsigned unshifted=reference[q]&0xffffffu;
                if(got!=correct)mismatch++;
                if(correct!=unshifted){
                    affected++;
                    if(got==unshifted)frozen++;
                }
            }
            CK((i==3&&!affected)||(i!=3&&affected>100));
            if(mismatch)fail=1;
            printf(" p%d=%u/%u(frozen:%u)",i,mismatch,affected,frozen);
        }
        printf(" %s\n",fail?"FAIL":"PASS");
        outcomes+=fail;
        discardOverlay();discardReplay();forgetPlayer();
    }
    CK(SUCCEEDED(ID3D11Device_GetDeviceRemovedReason(d)));
    printf("STATE checks=%u x %d SRVs + %d samplers, Draw/Validate/Render PASS\n",preserved,SAMP,SAMP);
    ID3D11DeviceContext_ClearState(c);
    for(int i=0;i<SAMP;i++)DROP(expectedSampler[i]);
    DROP(twoMapsPS);DROP(heatFixturePS);
    printf("RESULT failed=%d/6\n",outcomes);
    return outcomes?8:0;
}
