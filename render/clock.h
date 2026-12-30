/* Two wall-clock deadlines, expressed in QPC units. The display owns the
   next refresh, including remainder and skipping. The next logical interval
   begins after the last display sample strictly before its boundary.
   No simulation calls are made here. */
typedef struct {
    long long update,display,lastDone;
    unsigned ur,dr;
    int phase,rate;
} Timeline;
// The driver handles fractional vblanks. Use the nearest nominal Hz for
// scheduling. Each 60 Hz step owns two to four display samples.
static int refreshRate(float hz){
    return hz>=MIN_GRID-.5f&&hz<MAX_GRID+.5f?(int)(hz+.5f):0;
}
static void resetClock(Timeline *t,long long base){
    t->update=t->display=base;
    t->ur=t->dr=0;t->lastDone=0;t->phase=0;
}
static void advanceDeadline(long long *deadline,unsigned *rem,long long freq,unsigned rate){
    *deadline+=freq/rate;
    *rem+=(unsigned)(freq%rate);
    if(*rem>=rate){*rem-=rate;(*deadline)++;}
}
static void nextUpdate(Timeline *t,long long freq){
    advanceDeadline(&t->update,&t->ur,freq,LOGIC_HZ);
}
static int insideUpdate(const Timeline *t){
    return t->display<t->update;
}
static void nextRefresh(Timeline *t,long long freq){
    advanceDeadline(&t->display,&t->dr,freq,t->rate);
    t->phase+=LOGIC_HZ;
    if(t->phase>=t->rate)t->phase-=t->rate;
}
static int discontinuity(const Timeline *t,long long now,long long frequency){
    return !t->update || now-t->update>frequency/12 || t->update-now>frequency/15;
}
static int overBudget(const Timeline *t,long long now,long long frequency){
    // With four samples a heavy scene can make two presentations stale.
    // Drop only the oldest samples; retain at least two on a four-slot
    // step and preserve the previous skip policy on all shorter steps.
    if(t->lastDone<=t->update+frequency/100&&now<=t->update+frequency/80)return 0;
    if(poseCount(t->phase,t->rate)==4&&now>t->display+3*frequency/t->rate)return 2;
    return 1;
}
static void slipDeadlines(Timeline *t,long long late){
    t->display+=late;t->update+=late;
}
