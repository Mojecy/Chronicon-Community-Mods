/* HD tooltip layout. The native width routine wraps at spaces, whereas
   draw_text_outline may keep adding Chinese glyphs until the row is full.
   Reserve the actual bound for a wrapped paragraph. Never edit source text,
   runtime font state, explicit line breaks or the argument list. */
static double uiNumber(const UiValue *);
static void keepNumber(UiValue *,double);
static const BYTE advance3x[95]={
 9,12,18,21,21,33,27,12,12,12,18,21,12,12,12,15,21,21,21,21,21,21,21,21,21,21,12,12,21,21,21,18,
 36,24,24,24,24,21,21,24,27,12,21,24,21,30,27,27,24,27,24,21,21,27,24,33,21,21,21,12,15,12,21,21,
 21,21,24,18,24,21,15,21,24,9,12,21,12,33,24,21,24,24,15,18,15,24,21,30,21,21,18,12,12,12,21};

// Return the first row's preferred break (in characters), or the minimum
// safe panel width. A zero lets the original script make the decision.
static int tipSpan(const UiString *text,int font,int units,int findBreak){
    if(!text||!text->s)return 0;
    const BYTE *s=text->s;
    const BYTE *adv=font==17?advance17:font==19?advance19:advance3x;
    int cap=font==17?units*4:font==19?units*9/2:units*3;
    int w=0,han=0,count=0,split=0,cutWidth=0,digit=0,wrapped=0;
    unsigned prev=0;
    for(unsigned i=0;i<=12288;){
        unsigned c=s[i++];
        if(c==0||c==10||c==13){
            if(findBreak){
                // Only move a short numerical clause that fits on the last
                // line of a two-line paragraph. Keep both original rows.
                return han&&w>cap&&split&&digit&&w-cutWidth<=cap?split:0;
            }
            if(han&&w>cap)wrapped=1;
            if(!c)return wrapped?units:0;
            w=han=0;
            continue;
        }
        if(c>=0xc2&&c<=0xdf){
            if((s[i]&0xc0)!=0x80)return 0;
            c=(c&31)*64+(s[i++]&63);
        }else if(c>=0xe0&&c<=0xef){
            if((s[i]&0xc0)!=0x80||(s[i+1]&0xc0)!=0x80)return 0;
            c=(c&15)*4096+((s[i]&63)<<6)+(s[i+1]&63);
            i+=2;
            if(c<0x800||(c>=0xd800&&c<=0xdfff))return 0;
        }else if(c<32||c>=127)return 0;
        if(c>=0x3400&&c<=0x9fff)han=1;
        if(findBreak){
            if(w>cap*2)return 0;
            if(w<=cap&&w*10>=cap*7&&c!=' '&&!tailMark(c)&&
               !(prev==','&&c>='0'&&c<='9')&&
               (prev==','||prev==0xff0c||prev==';'||prev==0xff1b||prev==0x3002)){
                split=count;cutWidth=w;digit=0;
            }
            if(c>='0'&&c<='9')digit=1;
            if(c!=' ')prev=c;
            count++;
        }
        w+=c<127?adv[c-32]:(c>=0xa3&&c<=0xa5)?adv['0'-32]:
           (c==0xbd||c==0x2014)?adv['W'-32]:36;
    }
    return 0;
}

UiValue *uiTipWidth(void *self,void *other,UiValue *out,int argc,
                    unsigned fn,UiValue **argv){
    UiValue *v=dispatch(self,other,out,argc,fn,argv);
    if(argc!=3||!v||v!=out||!argv||!argv[0]||!argv[1]||!argv[2]||
       argv[0]->kind!=1||uiNumber(argv[1])!=-1)return v;
    double width=uiNumber(argv[2]),measured=uiNumber(v);
    if(!(width>=40&&width<=384&&measured>=0&&measured<width))return v;
    int font=ADDR(int,0x390ad58);
    if(font!=8&&font!=15&&font!=17&&font!=19)return v;
    if(tipSpan(argv[0]->str,font,(int)width,0))keepNumber(v,width);
    return v;
}
