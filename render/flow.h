/* Same row start in both YYC scripts. Only an integer return value in the
   caller's own temporary is changed. Never alter/delete the source UTF-8.
   The game still owns paragraph breaks, glyphs, heights and input. */
typedef struct {const unsigned char *s; unsigned refCount,bytes;} UiString;
typedef struct {union{double real; int number; const UiString *str;}; unsigned flags,kind;} UiValue;
extern UiValue *dispatch(void*,void*,UiValue*,int,unsigned,UiValue**);
static const BYTE advance19[95]={
 9,14,23,23,23,36,27,14,14,14,18,23,14,14,14,18,23,23,23,23,23,23,23,23,23,23,14,14,23,23,23,18,
 36,27,27,27,27,23,23,27,32,14,23,27,23,36,32,32,27,32,27,27,23,32,27,36,27,27,27,14,18,14,23,23,
 27,23,27,23,27,23,18,23,27,14,14,23,14,36,27,27,27,27,18,18,18,27,23,36,23,23,23,14,14,14,23};
static const BYTE advance17[95]={
 8,12,20,20,20,36,24,12,12,12,16,20,12,12,12,16,20,20,20,20,20,20,20,20,20,20,12,12,20,20,20,16,
 36,24,24,24,24,20,20,24,28,12,20,24,20,32,28,28,24,28,24,24,20,28,24,32,24,24,24,12,16,12,20,20,
 24,20,24,20,24,20,16,20,24,12,12,20,12,36,24,24,24,24,16,16,16,24,20,32,20,20,20,12,12,12,20};
static int tailMark(unsigned c){
    return c==0x3001||c==0x3002||c==0xff0c||c==0xff1b||c==0xff1a||
      c==0xff01||c==0xff1f||c==0xff09||c==0x300b||c==0x3011||c==0x201d||
      c==0x2019||c==0x2026||c==','||c=='.'||c==';'||c=='!'||c=='?'||
      c==')'||c==']'||c=='%'||c==':'||c=='>'||c==0x300d||c==0x300f||c==0xff05;
}
static int headMark(unsigned c){
    return c==0xff08||c==0x300a||c==0x3010||c==0x201c||c==0x2018||c=='('||c=='['||c=='<'||c==0x300c||c==0x300e;
}
static int wordChar(unsigned c){
    return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||c=='_'||c=='/';
}
static int rowLimit(const UiString *str,int fid,int units,int *singleWidth){
    if(!str||!str->s||units<40||units>384||(fid!=19&&fid!=17))return 0;
    const BYTE *s=str->s;
    const BYTE *table=fid==19?advance19:advance17;
    // The runner stores a NUL-terminated UTF-8 buffer. The cached length
    // may not be initialised yet and can be a character count.
    unsigned len=0;
    while(len<=12288&&s[len])len++;
    if(!len||len>12288)return 0;
    int cap=fid==19?units*9/2:units*4;
    int n=0,w=0,hasCN=0,fit=0,safe=0,clause=0,earlier=0,earlierWidth=0;
    unsigned prev=0,nonblank=0;
    int done=0,ink=0;
    unsigned i=0;
    // Measure at most one row plus a short lookahead. Normal space and
    // punctuation breaks near the margin beat splitting a word or number.
    for(;i<len;){
        unsigned c=s[i++];
        if(c==10||c==13){done=1;break;}
        if(c>=0xc2&&c<=0xdf){
            if(i>=len||(s[i]&0xc0)!=0x80)return 0;
            c=(c&31)*64+(s[i++]&63);
        }else if(c>=0xe0&&c<=0xef){
            if(i+1>=len||(s[i]&0xc0)!=0x80||(s[i+1]&0xc0)!=0x80)return 0;
            c=(c&15)*4096+((s[i]&63)<<6)+(s[i+1]&63);
            if(c<0x800||(c>=0xd800&&c<=0xdfff))return 0;
            i+=2;
        }else if(c<32||c>=127)return 0; // native fallback for controls and non-BMP
        if(c>=0x3400&&c<=0x9fff)hasCN=1;
        if(w<=cap&&n){
            fit=n;
            int piece=wordChar(prev)&&wordChar(c);
            int number=(c>='0'&&c<='9')&&(prev=='+'||prev=='-'||prev=='.'||prev==',');
            if(c!=' '&&!tailMark(c)&&!headMark(nonblank)&&!piece&&!number){
                safe=n;
                if(w*10>=cap*7 && (prev==' '||tailMark(prev)))clause=n;
                if(w<=cap-72){earlier=n;earlierWidth=w;}
            }
        }
        n++;prev=c;if(c!=' ')nonblank=c;
        w+=c<127?table[c-32]:(c>=0xa3&&c<=0xa5)?(fid==19?23:20):
           ((c==0xbd||c==0x2014)&&fid==17)?32:36;
        if(c!=' ')ink=w;
        if(i==len)done=1;
        if(w>cap+108)break;
    }
    if(singleWidth&&i==len&&hasCN&&w<=cap)*singleWidth=ink;
    if(w<=cap||!fit)return 0;
    // One translated row may start with several markup tokens or numbers.
    // Look for the first Han character in the same paragraph in that case.
    if(!done&&!hasCN){
        unsigned last=i+384;
        while(i+2<len&&i<last&&s[i]!=13&&s[i]!=10&&s[i]){
            unsigned c=s[i++];
            if((c==0xe3&&s[i]>=0x90)||(c>=0xe4&&c<=0xe9)){
                if((s[i]&0xc0)==0x80&&(s[i+1]&0xc0)==0x80){hasCN=1;break;}
            }
        }
    }
    if(!hasCN)return 0;
    int split=clause?clause:safe?safe:fit;
    if(done&&n-split<=2&&earlier>0&&earlierWidth*2>=cap&&earlier<split)split=earlier;
    return split;
}
#ifdef UI_TIPS
#include "tooltip.h"
#endif
/* All three call sites originally used argc=2. They now pass the address
   of the local width in r9 instead. Always dispatch the real function. */
UiValue *uiLineEnd(void *self,void *other,UiValue *out,const UiValue *bound,
                   unsigned fn,UiValue **argv){
    UiValue *v=dispatch(self,other,out,2,fn,argv);
    if(!v||v!=out||!bound||!argv||!argv[0]||!argv[1]||
       argv[0]->kind!=1||argv[1]->kind!=1||(v->kind!=0&&v->kind!=7))return v;
    const UiString *key=argv[0]->str;
    if(!key||!key->s||key->s[0]!=10||key->s[1]!=0)return v;
#ifdef UI_TIPS
    double width=uiNumber(bound);
    if(!(width>=40&&width<=384))return v;
    int fid=ADDR(int,0x390ad58);
    int limit=(fid==8||fid==15)?tipSpan(argv[1]->str,fid,(int)width,1):
              rowLimit(argv[1]->str,fid,(int)width,0);
#else
    double width=bound->kind==0?bound->real:bound->kind==7?(double)bound->number:0;
    if(!(width>=40&&width<=384))return v;
    int limit=rowLimit(argv[1]->str,ADDR(int,0x390ad58),(int)width,0);
#endif
    if(limit>0){
        double old=v->kind==0?v->real:(double)v->number;
        if(old==0||old>limit){
            if(!v->kind)v->real=limit;else v->number=limit;
        }
    }
    return v;
}

extern BYTE drawPart(int,float,float,float,float,float,float,float,float,UINT,float);
// This call originally passed source-left = 0. A leaf change sends the
// caller's stack frame instead. Keep the logical surface, controller hit
// boxes and the original scroll, pause, exit and navigation state untouched.
BYTE displayDialogue(int id,const BYTE *frame,float top,float w,float h,float x,
                     float y,float sx,float sy,UINT colour,float alpha){
    const UiValue *maxScroll=(const UiValue*)(frame+0x1a0);
    const UiValue *text=(const UiValue*)(frame+0x1d0);
    double limit=maxScroll->kind==0?maxScroll->real:maxScroll->kind==7?maxScroll->number:0;
    if(w==206.f&&h==100.f&&limit>=19&&limit<=1800&&top>=0&&top<=limit+.001&&sx==sy&&sx>0&&sx<=8){
        int lines=((int)limit-5)/14;
        if(lines>0&&limit==5+14*lines){
            int visible=lines>6?6:lines;
            int row=(int)((lines-visible)*(double)top/limit+.5);
            float first=100.f+row*14.f;
            float block=visible*14.f;
            y+=(.5f*(100.f-block)+1.f)*sy;
            top=first;h=block;
            if(lines==1&&text->kind==1&&text->str){
                int ink=0;
                int font=ADDR(int,0x390ad58);
                rowLimit(text->str,font,200,&ink);
                // Single short replies sit on the centre of the bubble.
                // Dialogues with multiple rows share a left reading edge.
                float advance=ink/(font==19?4.5f:4.f);
                if(advance>0&&advance<186.f){
                    x+=(99.f-.5f*advance)*sx;
                    w=advance+8.f;
                }
            }
            y=(float)pixel(y);
            x=(float)pixel(x);
        }
    }
    return drawPart(id,0,top,w,h,x,y,sx,sy,colour,alpha);
}

extern void getGuiWidth(UiValue *);
extern void getGuiHeight(UiValue *);
extern void panelAlpha(float);
extern UiValue *plusValue(UiValue *,const UiValue *);
static double uiNumber(const UiValue *v){
    return v->kind==0?v->real:v->kind==7?(double)v->number:v->kind==10?(double)*(const long long*)v:1.e20;
}
static void keepNumber(UiValue *v,double n){
    if(v->kind==0)v->real=n;
    else if(v->kind==7)v->number=pixel(n);
    else if(v->kind==10)*(long long*)v=pixel(n);
}
static void placeBubble(BYTE *frame,int draw){
    UiValue *x=(UiValue*)(frame+(draw?-16:0x110));
    UiValue *y=(UiValue*)(frame+(draw?-48:0x30));
    double w=uiNumber((UiValue*)(frame+(draw?-32:0x1a0)));
    double h=uiNumber((UiValue*)(frame+(draw?0x28:0x190)));
    double vx=uiNumber(x),vy=uiNumber(y);
    if(!(w>=103&&w<=1648&&h*2.06-w<.1&&h*2.06-w>-.1&&
         magnitude(vx)<1.e7&&magnitude(vy)<1.e7))return;
    UiValue gw,gh;
    getGuiWidth(&gw);getGuiHeight(&gh);
    double width=uiNumber(&gw),height=uiNumber(&gh),scale=h*.01;
    if(!(width>0&&height>0&&width<=16384&&height<=16384))return;
    // The draw script works around the centre. The click handler works
    // from the left. Both get the same clipping margins for gamepad,
    // close glyph and transport controls, in effective GUI coordinates.
    double anchor=draw?w*.5:0;
    double left=vx-anchor,lower=18*scale,upper=width-w-12*scale;
    if(lower>upper){lower=0;upper=width-w;}
    if(lower<=upper){
        if(left<lower)left=lower;
        if(left>upper)left=upper;
        keepNumber(x,left+anchor);
    }
    double t=8*scale,bottom=height-h-18*scale;
#ifdef FOLLOW_DIALOGUE
    // Pin a clamped edge on its own axis only. Never move clickable
    // controls off screen; keep the original anchor on both input paths.
    if(draw&&overlay.inTag){
        overlay.lockX=lower>=upper||left<=lower||left>=upper;
        overlay.lockY=t>=bottom||vy<=t||vy>=bottom;
    }
#endif
    if(t<=bottom){
        if(vy<t)vy=t;
        if(vy>bottom)vy=bottom;
        keepNumber(y,vy);
    }
}
void anchorBubble(BYTE *frame){
    placeBubble(frame,1);
    panelAlpha(.84f);
}
UiValue *anchorInput(UiValue *top,const UiValue *scale){
    placeBubble((BYTE*)top-0x30,0);
    return plusValue(top,scale);
}
