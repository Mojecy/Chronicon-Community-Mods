/* Read every output marker from the real test back buffer, before the
   hardware flip. Keep the reference independent of the renderer and its
   shift arrays. Only the artificial scene uses these constants. */
enum { POSE_STEPS=60, POSE_MAX=POSE_STEPS*MAX_POSES, MARKERS=23,
       NPC_BOTTOM=2048, NPC_TOP=1616, SPEECH_TOP=1044, SPEECH_BOTTOM=1188 };
static struct {
    int active,step,delivered,order[POSE_MAX];
    int world[POSE_STEPS][9],camera[POSE_STEPS],cameraY[POSE_STEPS];
    ID3D11Texture2D *read,*back,*vertical;
} testPose;
static void fixtureTag(int npc,int x,int y){
    static BYTE identity[4][256];
    UiValue a={0},b={0};
    a.real=x;b.real=y;
    UiValue *args[]={&a,&b,&scale};
    unsigned before=npcCalls;
    assert(sampleNameTag(identity[npc],&sceneCalls,&npcCalls,3,args)==&npcCalls);
    assert(npcCalls==before+1);
}
static void fixturePortal(int portal,int x,int y){
    static BYTE identity[2][256];
    UiValue a={0},b={0};
    a.real=x;b.real=y;
    UiValue *args[]={&a,&b,&scale};
    unsigned before=portalCalls;
    assert(samplePortal(identity[portal],&sceneCalls,&portalCalls,3,args)==&portalCalls);
    assert(portalCalls==before+1);
}
static int actorForMark(int k){
    if(k>=20)return k==22?1:0; // two hero speech rows, one enemy speech row
    return k>=18?k-17:k;
}
static int sourceX(int k){
    if(k==10)return 1270; // stationary HUD
    if(k==17)return 1540; // fixed minimap between tag groups
    int key=actorForMark(k);
    int x=key<9?testPose.world[testPose.step][key]:0;
    return 1920+6*(x-testPose.camera[testPose.step]);
}
// 11..13 name, title, icon above floor marker 9; 14 portal and 15..16
// speech below it. 17 is a fixed label drawn between name and speech.
static int sourceY(int k){
    if(k>=20)return 1060+40*(k-20);
    if(k>=18)return 300+(k-18)*192;
    if(k==17)return 2004;
    if(k>=14)return 1812+48*(k-14);
    return k>=11?1764-36*(k-10):36+192*k;
}
static int anchored(int k){return k==9||(k>=11&&k<=16);}
static int rowY(int k,int step){
    int dy=6*testPose.cameraY[step];
    return sourceY(k)+(anchored(k)?-dy:actorForMark(k)==1?dy:0);
}
static void drawMark(int k){
    int scale=k==8?2:1;
    prim(sourceX(k)/scale,rowY(k,testPose.step)/scale,36/scale,24/scale,1,sprite,playerPS);
}
static void readMarks(void){
    if(!testPose.active)return;
    int i=testPose.delivered++;
    assert(i<POSE_MAX);
    int step=testPose.step-(int)flight.ready;
    // The carried image is the last slot strictly before the next step.
    int hz=cycle.rate;
    int n=flight.ready?((step+1)*hz-1)/60:(step*hz+cycle.phase)/60;
    assert(step>=0&&step<POSE_STEPS&&n*60/hz==step);
    assert(flight.ready||n*60%hz==cycle.phase);
    assert(!i||n>testPose.order[i-1]);
    testPose.order[i]=n;
    for(int k=0;k<MARKERS;k++){
        unsigned y=rowY(k,step)+12;
        D3D11_BOX line={0,y,0,3840,y+1,1};
        ID3D11DeviceContext_CopySubresourceRegion(CTX,(ID3D11Resource*)testPose.read,
            0,0,i*MARKERS+k,0,(ID3D11Resource*)testPose.back,0,&line);
    }
    // The widest step is 12 px. This column remains within the 36 px
    // footprint for the entire update, including any deferred final flip.
    unsigned xs[3]={1938-6*testPose.camera[step],1288,1558};
    for(int j=0;j<3;j++){
        unsigned x=xs[j];
        D3D11_BOX column={x,NPC_TOP,0,x+1,NPC_BOTTOM,1};
        ID3D11DeviceContext_CopySubresourceRegion(CTX,(ID3D11Resource*)testPose.vertical,
            0,i+j*POSE_MAX,0,0,(ID3D11Resource*)testPose.back,0,&column);
    }
    // Centre the sample between old/new marker X so it stays inside both.
    int old=step?step-1:0;
    for(int j=0;j<2;j++){
        int x=1938+3*(testPose.world[old][j]-testPose.camera[old]+
                      testPose.world[step][j]-testPose.camera[step]);
        D3D11_BOX column={x,SPEECH_TOP,0,x+1,SPEECH_BOTTOM,1};
        ID3D11DeviceContext_CopySubresourceRegion(CTX,(ID3D11Resource*)testPose.vertical,
            0,i+(j+3)*POSE_MAX,0,0,(ID3D11Resource*)testPose.back,0,&column);
    }
}
static void auditMarks(void){
    D3D11_MAPPED_SUBRESOURCE m,v;
    assert(SUCCEEDED(ID3D11DeviceContext_Map(CTX,(ID3D11Resource*)testPose.read,0,D3D11_MAP_READ,0,&m)));
    assert(SUCCEEDED(ID3D11DeviceContext_Map(CTX,(ID3D11Resource*)testPose.vertical,0,D3D11_MAP_READ,0,&v)));
    int prev[MARKERS]={0},different[MARKERS]={0},fault=0,largest=0;
    for(int i=0;i<testPose.delivered;i++){
        int hz=cycle.rate,n=testPose.order[i],step=n*60/hz,t=n*60%hz,old=step?step-1:0;
        for(int k=0;k<MARKERS;k++){
            const UINT *row=(const UINT*)((const BYTE*)m.pData+(i*MARKERS+k)*m.RowPitch);
            unsigned bg=row[120]&0xffffffu;
            int x0=-1,x1=-1,pixels=0;
            for(int x=121;x<3720;x++)if((row[x]&0xffffffu)!=bg){
                if(x0<0)x0=x;
                x1=x;pixels++;
            }
            int key=actorForMark(k);
            int a=(key<9?testPose.world[old][key]:0)-testPose.camera[old];
            int b=(key<9?testPose.world[step][key]:0)-testPose.camera[step];
            // All reference screen coordinates in this scene are positive.
            int wanted=k==10?1270:k==17?1540:(1920*hz+6*(a*(hz-t)+b*t)+hz/2)/hz;
            // The floor projects the rounded camera location with the
            // opposite sign. At an exact half pixel this differs from
            // rounding an independently moving sprite in screen space.
            if(anchored(k))wanted=1920-(-6*(a*(hz-t)+b*t)+hz/2)/hz;
            int error=abs(x0-wanted);
            if(error>largest)largest=error;
            if(pixels!=36||x1!=x0+35||error>(k==8?1:0)){
                if(fault++<5)fprintf(stderr,"slot %d step %d t %d object %d wanted %d got %d..%d pixels %d\n",n,step,t,k,wanted,x0,x1,pixels);
            }
            if(i&&x0!=prev[k])different[k]++;
            prev[k]=x0;
            // A dark backdrop alone could pass the coverage check even
            // if the glyphs inside it were still jumping independently.
            if(k==11||k==12||k==14||k==15||k==16||k>=20){
                int pitch=k==14?9:k==11||k==15||k==20||k==22?12:18;
                for(int j=0;j<36;j++){
                    int ink=j%pitch>=pitch/4&&j%pitch<pitch/4+pitch/2;
                    for(int s=0;s<24;s+=8){
                        int channel=(row[wanted+j]>>s)&255u;
                        int ref=ink?((0x50a0cd>>s)&255):((((bg>>s)&255)*122+127)/255);
                        if(abs(channel-ref)>2&&fault++<5)
                            fprintf(stderr,"tag color slot %d row %d x %d channel %d got %d want %d\n",n,k,j,s,channel,ref);
                    }
                }
            }
        }
        int dy=(6*(testPose.cameraY[old]*(hz-t)+testPose.cameraY[step]*t)+hz/2)/hz;
        unsigned ground=((const UINT*)v.pData)[i]&0xffffffu;
        // Keep the player's speech fixed in screen Y as the camera tracks
        // the hero. The other speaker advances twice as far in world Y.
        for(int y=SPEECH_TOP;y<SPEECH_BOTTOM;y++){
            const UINT *line=(const UINT*)((const BYTE*)v.pData+(y-SPEECH_TOP)*v.RowPitch);
            int speaker=y>=sourceY(22);
            int top=speaker?sourceY(22)+dy:y>=sourceY(21)?sourceY(21):sourceY(20);
            int expected=y>=top&&y<top+24;
            if(((line[i+(3+speaker)*POSE_MAX]&0xffffffu)!=ground)!=expected&&fault++<5)
                fprintf(stderr,"speech vertical slot %d actor %d y %d wanted occupied=%d\n",n,speaker,y,expected);
        }
        for(int y=NPC_TOP;y<NPC_BOTTOM;y++){
            const UINT *line=(const UINT*)((const BYTE*)v.pData+(y-NPC_TOP)*v.RowPitch);
            int expected=0;
            for(int k=9;k<MARKERS;k++)if(anchored(k))
                expected|=y>=sourceY(k)-dy&&y<sourceY(k)-dy+24;
            if(((line[i]&0xffffffu)!=ground)!=expected&&fault++<5)
                fprintf(stderr,"tag vertical slot %d y %d wanted occupied=%d\n",n,y,expected);
            for(int j=1;j<=2;j++){
                int top=j==1?1956:2004;
                int fixed=y>=top&&y<top+24;
                if(((line[i+j*POSE_MAX]&0xffffffu)!=ground)!=fixed&&fault++<5)
                    fprintf(stderr,"fixed HUD slot %d layer %d y %d wanted occupied=%d\n",n,j,y,fixed);
            }
        }
    }
    ID3D11DeviceContext_Unmap(CTX,(ID3D11Resource*)testPose.vertical,0);DROP(testPose.vertical);
    ID3D11DeviceContext_Unmap(CTX,(ID3D11Resource*)testPose.read,0);DROP(testPose.read);
    printf("Position audit: %d/%d outputs, %d marker checks, %d bad, max error %d px. Changes:",testPose.delivered,cycle.rate,testPose.delivered*MARKERS,fault,largest);
    for(int j=0;j<MARKERS;j++)printf(" %d",different[j]);
    puts("");fflush(stdout);
    assert(!fault&&testPose.delivered*10>=cycle.rate*9&&different[10]==0&&different[17]==0);
    for(int j=0;j<10;j++)assert(different[j]>=40);
    for(int j=11;j<=16;j++)assert(different[j]==different[9]);
    assert(different[18]==different[1]&&different[19]==different[2]);
    assert(different[20]==different[0]&&different[21]==different[0]&&different[22]==different[1]);
    puts("PASS hero and enemy speech plates and glyphs follow independent bodies, then reset for stationary speaker");
    puts("PASS independently moving enemy and companion labels stay aligned to both bodies");
    puts("PASS NPC name, title, translucent RGB backings and icon match floor in X/Y with fixed HUD");
    puts("PASS portal and two speech rows track the floor in X/Y across fixed minimap; no residual glyphs");
    puts("PASS real output positions for hero, enemy, pet, projectile, skill, effect, shadow, aura, half-size lamp, floor and stationary HUD");
}
static void exercisePositions(BYTE *camera,ID3D11Texture2D *bb,ID3D11RenderTargetView *br,ID3D11RenderTargetView *wr,int split){
    int wasExtras=extras,wasOther=missions;
    extras=5;missions=0;rich=1;
    int velocity[5][7]={{1,2,-1,1,4,-3,3},{2,2,1,-1,-4,3,-3},{0,-1,-1,2,3,2,1},{-1,1,2,1,3,-2,1},{1,-1,-2,-2,-3,2,-1}};
    D3D11_TEXTURE2D_DESC td={3840,POSE_MAX*MARKERS,1,1,DXGI_FORMAT_B8G8R8A8_UNORM,
        {1,0},D3D11_USAGE_STAGING,0,D3D11_CPU_ACCESS_READ,0};
    assert(SUCCEEDED(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&testPose.read)));
    td.Width=5*POSE_MAX;td.Height=NPC_BOTTOM-NPC_TOP;
    assert(SUCCEEDED(ID3D11Device_CreateTexture2D(DEVICE,&td,0,&testPose.vertical)));
    testPose.back=bb;testPose.active=1;testPose.delivered=0;
    history=0;resetClock(&cycle,0);flight.armed=flight.heavy=0;
    unsigned before=npcCalls,portals=portalCalls,speeches=speechCalls;
    for(int i=0;i<POSE_STEPS;i++){
        testPose.step=i;
        const int *v=velocity[i/12];
        testPose.camera[i]=i?testPose.camera[i-1]+v[0]:0;
        // Add diagonal movement and stops. Y moves by at most 6 px/step.
        int phase=(i<36?i:i-36)%8;
        testPose.cameraY[i]=i>=24&&i<36?0:phase<=4?phase:8-phase;
        for(int j=0;j<9;j++)testPose.world[i][j]=i?testPose.world[i-1][j]+v[j>=6?1:j+1]:0;
        *(float*)(camera+0x188)=testPose.camera[i];
        *(float*)(camera+0x18c)=testPose.cameraY[i];
        vx.real=320+testPose.world[i][0];
        vy.real=180+testPose.cameraY[i];
        sampleScene(&sceneCalls,640,360);
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&wr,NULL);
        prim(0,0,3840,2160,1,rawView,gamePS);
        ID3D11DeviceContext_OMSetBlendState(CTX,multiply,NULL,~0u);
        prim(0,0,3840,2160,1,ls,lampPS);
        ID3D11DeviceContext_OMSetBlendState(CTX,NULL,NULL,~0u);
        if(i%3==0){
            sampleLight(&sceneCalls,0,&nativeCalls,0,0);
            // Exercise fixed UI both before and after the tag group.
            prim(850,2100,45,20,1,sprite,playerPS);
        }else if(i%3==1||!path.cameraMoving){
            sampleBar(&sceneCalls,0,&hudCalls,2,0);
        }
        fixturePortal(0,323,302);
        fixtureTag(0,323,294);
        if(i%3==2&&path.cameraMoving)assert(saved==1&&stage==4);
        for(int j=0;j<2;j++)assert(sampleRTS(fixtures[j],&hudCalls,&barCalls,2,av)==&barCalls);
        sampleGUI(&sceneCalls,&hudCalls,&nativeCalls,0,NULL);
        drawMark(10);
        if(i>0){
            assert(!overlay.failed&&(overlay.enabled||overlay.post));
            assert(overlay.tagged);
            if(path.cameraMoving)assert(overlay.post&&!!overlay.split==(i%3==0));
        }
        ID3D11DeviceContext_OMSetRenderTargets(CTX,1,&br,NULL);
        prim(0,0,3840,2160,0,worldView,gamePS);
        if(i>0)assert(modeMask==511&&mirror.queued&&!mirror.failed);
        flight.armed=split&&i+1<POSE_STEPS?90:0;
        showFrame();
    }
    if(flight.ready){testPose.step++;assert(presentTail(CTX,bb,CHAIN,1)==S_OK);}
    assert(npcCalls==before+POSE_STEPS&&portalCalls==portals+POSE_STEPS&&speechCalls==speeches+POSE_STEPS);
    *(float*)(camera+0x18c)=0;vy.real=180;
    testPose.active=0;testPose.back=0;
    auditMarks();
    extras=wasExtras;missions=wasOther;rich=0;
    flight.armed=0;history=0;resetClock(&cycle,0);
}
