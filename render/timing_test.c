#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "path.h"
#include "clock.h"
#define CK(t) do{if(!(t)){fprintf(stderr,"timing test failed at %d\n",__LINE__);exit(3);}}while(0)
static int gridPoints;
static unsigned long long randSeed=274119;
static double unit(void){randSeed=randSeed*6364136223846793005ull+1;return (randSeed>>32)/4294967296.;}
static int rnd(double f){return (int)floor(f+.5);}
static void matrix(void){
    int safe=0,changed=0;
    for(int k=0;k<50000;k++){
        unsigned dim=k%4,w=dim==0?3840:dim==1?2560:dim==2?3440:1920,h=dim==0?2160:dim==1?1440:dim==2?1440:1080;
        Camera a={(float)(unit()*1000-600),(float)(unit()*500-150),k%2?640.f:427.f,k%2?360.f:240.f,1,7,w,h};
        Camera b=a;
        b.x+=(float)(20*unit()-10);b.y+=(float)(18*unit()-9);
        double u=a.x+.5*a.w+unit()*40,v=a.y+.5*a.h+unit()*40;
        double x=u+unit()*8-4,y=v+unit()*6-3;
        if(k%3==0){x=u+((double)b.x-a.x);y=v+((double)b.y-a.y);}
        if(k%5==0){b.x=a.x;b.y=a.y;}
        Path p;
        int hz=120+k%121,first=(60-(k*hz)%60)%60;
        CK(makePath(&p,&a,&b,first,w,h,hz));
        CK(p.count==(hz-first+59)/60);
        Shift shift;
        int move=positionShift(&p,&shift,u,v,x,y,0);
        safe++;changed+=move;
        int lastx=0,lasty=0;
        for(int j=0;j<p.count;j++){
            int frame=phases(first,j);double t=frame/(double)hz;
            int dx=rnd((double)b.x*p.sx)-p.pan[j].x;
            int dy=rnd((double)b.y*p.sy)-p.pan[j].y;
            CK(fabs(dx-((1-t)*a.x+t*b.x)*p.sx)<=.500001);
            CK(fabs(dy-((1-t)*a.y+t*b.y)*p.sy)<=.500001);
            if(j){CK((dx-lastx)*p.delta.x>=0&&(dy-lasty)*p.delta.y>=0);}
            lastx=dx;lasty=dy;
            int heroX=rnd((x-b.x)*p.sx)+p.pan[j].x+(move?shift.pixels[j].x:0);
            int heroY=rnd((y-b.y)*p.sy)+p.pan[j].y+(move?shift.pixels[j].y:0);
            CK(fabs(heroX-((1-t)*(u-a.x)+t*(x-b.x))*p.sx)<=.500001);
            CK(fabs(heroY-((1-t)*(v-a.y)+t*(y-b.y))*p.sy)<=.500001);
            gridPoints++;
        }
    }
    printf("PASS %d moving/standing pairs, %d with private shifts, %d camera + actor samples with <=0.5 px error per axis\n",safe,changed,gridPoints);
}
static void scrolling(void){
    static const double speeds[]={1.25,-1.25,.1875,.0625,1.625,-1.625,.234375,-.234375,1.09375,2.,0};
    for(int k=0;k<sizeof(speeds)/sizeof(*speeds);k++){
        Camera a={0,0,640,360,1,8,3840,2160};
        double speed=speeds[k];
        int prevXI=0,prevXII=0,base=0,n=0;
        double xi=0,xii=0,ideal=6*speed*3/8;
        for(int i=0;i<=600;i++){
            Camera b=a;b.x+=(float)speed;
            Path p;
            CK(makePath(&p,&a,&b,(i%3)*20,3840,2160,160));
            for(int j=0;j<p.count;j++){
                if(n==1601)break;
                int f=phases(p.index,j);CK(i*160+f==n*60);
                double t=f/160.;
                int a11=rnd(b.x*6)-(abs((int)(speed*12))? (int)nearbyint(speed*6*(1-t)):0);
                int a12=rnd(b.x*6)-p.pan[j].x;
                if(n>0){
                    xi+=pow(a11-prevXI-ideal,2);xii+=pow(a12-prevXII-ideal,2);
                    CK((a12-prevXII)*speed>=0);
                    if(a12!=prevXII)base++;
                }
                n++;prevXI=a11;prevXII=a12;
            }
            a=b;
        }
        CK(n==1601);CK(xii<=xi+.00001);
        printf("10 s, %.2f px/s, %d/%d position changes. Step RMS jitter XI %.4f / XII %.4f px\n",speed*360,base,n-1,sqrt(xi/(n-1)),sqrt(xii/(n-1)));
    }
}
int main(void){
    matrix();scrolling();
    const long long rates[]={10000000,3579545,1000003,24000000,1000000000};
    CK(!refreshRate(119)&&!refreshRate(240.5f)&&!refreshRate(360));
    CK(!refreshRate(0)&&!refreshRate(NAN)&&!refreshRate(INFINITY));
    CK(refreshRate(119.88f)==120&&refreshRate(143.97f)==144&&refreshRate(179.99f)==180);
    CK(refreshRate(239.76f)==240&&refreshRate(240)==240);
    for(int i=0;i<5;i++)for(int hz=120;hz<=240;hz++){
        Timeline t;long long freq=rates[i],base=200000000000LL;
        t.rate=refreshRate((float)hz);
        resetClock(&t,base);
        unsigned long long out=0;
        for(int j=0;j<216000;j++){
            int slots=0;
            int first=(60-(j*hz)%60)%60;
            CK(t.phase==first);
            nextUpdate(&t,freq);
            while(insideUpdate(&t)){
                CK(t.phase==phases(first,slots)&&t.display==base+(long long)out*freq/hz);
                CK(t.phase/60==slots&&t.phase<hz);
                ++slots;++out;nextRefresh(&t,freq);
            }
            CK(slots==poseCount(first,hz)&&slots>=2&&slots<=4);
        }
        CK(t.update==t.display&&t.display==base+freq*3600&&out==3600*hz);
        CK(discontinuity(&t,t.update+freq, freq)); CK(!overBudget(&t,t.update,freq));
        CK(overBudget(&t,t.update+freq/60,freq));
        CK(overBudget(&t,t.update+freq/45,freq)==(hz>180?2:1));
        slipDeadlines(&t,34437); CK(t.display==t.update);
    }
    puts("PASS 60 logic + 120 through 240 Hz output, 121 grids x 5 timer frequencies x 1 h, no accumulated drift");
    Camera a={20,25,640,360,1,8,3840,2160},b=a;Path p;Shift s;
    CK(!makePath(&p,&a,&b,0,3840,2160,0));
    CK(!makePath(&p,&a,&b,0,3840,2160,241));
    CK(!makePath(&p,&a,&b,60,3840,2160,160));
    b.room++;CK(!makePath(&p,&a,&b,20,3840,2160,160));
    b=a;b.id++;CK(!makePath(&p,&a,&b,40,3840,2160,160));
    b=a;b.w+=.125f;CK(!makePath(&p,&a,&b,0,3840,2160,160));
    b=a;b.y+=24;CK(!makePath(&p,&a,&b,0,3840,2160,160));
    b=a;CK(makePath(&p,&a,&b,0,3840,2160,160));
    CK(!positionShift(&p,&s,100,100,100,100,0));
    CK(!positionShift(&p,&s,100,100,176,100,0));
    CK(!positionShift(&p,&s,100,100,160,100,1));
    CK(positionShift(&p,&s,100,100,144,100,1));
    CK(!positionShift(&p,&s,100,100,NAN,100,0));
    puts("PASS teleports, camera cut, zoom, standing and motion thresholds");
    return 0;
}
