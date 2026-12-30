// All samples are integer texels. Never interpolate the colours of two poses.
Texture2D<float4> world : register(t0);
Texture2D<float4> prior : register(t1);
Texture2D<float4> outputFrame : register(t2);
Texture2D<float4> replica : register(t3);
Buffer<uint> mismatch : register(t4);
Texture2D<float4> referenceFrame : register(t5);
Texture2D<float4> overDark : register(t6);
Texture2D<float4> overLight : register(t7);
Texture2D<float4> nameDark : register(t8);
Texture2D<float4> nameLight : register(t9);
Texture2D<float4> phaseDark : register(t10);
Texture2D<float4> phaseLight : register(t11);
cbuffer Motion : register(b0) {
    float2 travel;
    float2 screen;
    float2 offset;
    float haveReplica;
    float haveHUD;
}
float4 fullscreen(uint i : SV_VertexID) : SV_Position {
    float2 uv = float2((i<<1)&2,i&2);
    return float4(uv*float2(2,-2)+float2(-1,1),0,1);
}
float4 compose(float4 v : SV_Position) : SV_Target {
    int2 p=int2(v.xy);
    float4 original=outputFrame.Load(int3(p,0));
    // One mismatched control tile rejects the ENTIRE replica. A late
    // occluder, an untracked pass or an unsupported effect cannot leave
    // behind a partial head, weapon or shadow on its own.
    bool refused=haveReplica>0 && mismatch[0]!=0;
    if(refused&&haveReplica<1.5)return original;
    if(any(original.rgb!=world.Load(int3(p,0)).rgb))return original;
    if(haveHUD>0 && (any(overDark.Load(int3(p,0)).rgb!=0) ||
                    any(overLight.Load(int3(p,0)).rgb!=1)))return original;
    int2 q=p-int2(offset);
    int2 edge=int2(screen)-1;
    if(any(q<0) || any(q>edge)){
        // Only newly exposed border pixels may use the preceding world.
        int2 last=clamp(q+int2(travel),0,edge);
        return float4(prior.Load(int3(last,0)).rgb,original.a);
    }
    float3 shifted=haveReplica>0&&!refused ? replica.Load(int3(q,0)).rgb : world.Load(int3(q,0)).rgb;
    return float4(shifted,original.a);
}
// The game can disable alpha writes when drawing a name. RGB over black
// and over white gives both the additive term and the transmission of
// each channel, including black outlines and translucent backplates.
bool covered(float3 dark,float3 light){
    return any(dark!=0)||any(light!=1);
}
float3 applyCoverage(float3 dst,float3 dark,float3 light){
    return saturate(dark+(light-dark)*dst);
}
// Each sample was stamped in native draw order. Read HUD at p,
// translate the scene at q and never blend two temporal images.
float4 composeTags(float4 v : SV_Position) : SV_Target {
    int2 p=int2(v.xy);
    float4 original=outputFrame.Load(int3(p,0));
    bool refused=haveReplica>0 && mismatch[0]!=0;
    if(refused&&haveReplica<1.5)return original;
    float3 front=phaseDark.Load(int3(p,0)).rgb;
    float3 trans=phaseLight.Load(int3(p,0)).rgb;
    bool overlayHere=covered(front,trans);
    if(!overlayHere && any(original.rgb!=world.Load(int3(p,0)).rgb)){
        if(!covered(nameDark.Load(int3(p,0)).rgb,nameLight.Load(int3(p,0)).rgb))
            return original;
    }
    int2 q=p-int2(offset);
    int2 edge=int2(screen)-1;
    float3 dst;
    if(any(q<0)||any(q>edge)){
        int2 last=clamp(q+int2(travel),0,edge);
        dst=prior.Load(int3(last,0)).rgb;
    }else{
        dst=haveReplica>0&&!refused ? replica.Load(int3(q,0)).rgb : world.Load(int3(q,0)).rgb;
    }
    if(haveHUD>0)dst=applyCoverage(dst,overDark.Load(int3(p,0)).rgb,overLight.Load(int3(p,0)).rgb);
    return float4(applyCoverage(dst,front,trans),original.a);
}
#ifdef VALIDATION_CS
// No CPU/GPU synchronisation. Compile only for D3D11 FL11.0+.
RWBuffer<uint> gate : register(u0);
groupshared uint rejected;
[numthreads(16,16,1)]
void validate(uint3 pos:SV_DispatchThreadID, uint idx:SV_GroupIndex) {
    if(idx==0)rejected=0;
    GroupMemoryBarrierWithGroupSync();
    if(any(world.Load(int3(pos.xy,0)).rgb!=referenceFrame.Load(int3(pos.xy,0)).rgb)){
        InterlockedOr(rejected,1);
    }
    GroupMemoryBarrierWithGroupSync();
    if(idx==0&&rejected)InterlockedAdd(gate[0],1);
}
#endif
// Offline fixtures are compiled separately. They never enter the game.
float4 fixture(float4 v : SV_Position) : SV_Target {
    return world.Load(int3(int2(v.xy),0));
}
float4 solid(float4 v : SV_Position) : SV_Target {
    return world.Load(int3(0,0,0));
}
float4 copyGamma(float4 v : SV_Position) : SV_Target {
    float4 c=world.Load(int3(int2(v.xy),0));
    return float4(c.rgb*float3(.92,.84,.75)+float3(.02,.01,.005),c.a);
}

cbuffer Constants : register(b3){ float4 tint; };
struct InputVertex{float2 origin:POSITION;float2 uv:TEXCOORD0;};
struct ColoredVertex{float4 p:SV_Position;float2 uv:TEXCOORD0;float4 dye:COLOR;};
ColoredVertex dynamicVS(InputVertex i){
    ColoredVertex v;
    v.p=float4((i.origin+travel)*float2(2,-2)/screen+float2(-1,1),0,1);
    v.uv=i.uv;
    v.dye=tint;
    return v;
}
float4 dynamicPS(ColoredVertex v):SV_Target{
    float4 a=world.Load(int3(clamp(int2(v.uv),0,31),0));
    float3 b=prior.Load(int3(0,0,0)).rgb;
    return float4((a.rgb*v.dye.rgb+b*.125)*tint.rgb,a.a*tint.w);
}
// Offscreen fixtures only. A six-vertex textured quad under a full viewport.
struct SpriteCoord {float4 p:SV_Position;float2 uv:TEXCOORD0;};
SpriteCoord quad(uint i:SV_VertexID){
    float2 corner=float2(i==1||i==4||i==5,i==2||i==3||i==5);
    float2 xy=travel+corner*offset;
    SpriteCoord v;
    v.p=float4(xy*float2(2,-2)/screen+float2(-1,1),0,1);
    v.uv=corner*float2(32,32);
    return v;
}
float4 textureQuad(SpriteCoord v):SV_Target{
    return world.Load(int3(clamp(int2(v.uv),0,31),0));
}
// Screen-sized, deterministic tiled fixture anchored in simulated world coordinates.
float4 landscape(float4 v : SV_Position):SV_Target{
    uint2 p=uint2(v.xy+travel);
    uint2 q=p/uint2(6,6);
    float3 stone=float3(.54,.44,.35)+float3(.075,.082,.043)*((q.x/12+q.y/6)&1u);
    stone*=((q.x+6*((q.y/6)&1u))%12==0||q.y%6==0)?.52:1;
    stone+=float((q.x*133u+q.y*17u)%19u)/248.;
    return float4(stone,1);
}
float4 lampMultiply(float4 v : SV_Position):SV_Target{
    return world.Load(int3(uint2(v.xy)>>1,0));
}
float4 twoMaps(float4 v : SV_Position):SV_Target{
    int3 p=int3(int2(v.xy),0);
    return lerp(world.Load(p),prior.Load(p),.25);
}
float4 lightPass(float4 v : SV_Position):SV_Target{
    int2 p=int2(v.xy);
    float3 c=world.Load(int3(p,0)).rgb*.5;
    c+=(world.Load(int3(p+int2(1,0),0)).rgb+world.Load(int3(p+int2(0,1),0)).rgb)*.25;
    return float4(c*.985,.82);
}
