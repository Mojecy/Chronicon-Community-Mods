// Stress the same three dynamic buffers at different offsets inside one tick.
// Reference rendering alters the underlying vertices; the plugin shifts viewports.
static ID3D11InputLayout *dynamicLayout;
static ID3D11Buffer *dynamicV,*dynamicC,*dynamicTint;
static ID3D11VertexShader *dynamicVertex;
static ID3D11PixelShader *dynamicPixel;
static void initDynamic(void){
    D3D11_BUFFER_DESC desc={512,D3D11_USAGE_DYNAMIC,D3D11_BIND_VERTEX_BUFFER,D3D11_CPU_ACCESS_WRITE,0,0};
    OK(ID3D11Device_CreateBuffer(d,&desc,0,&dynamicV));
    desc.ByteWidth=32;desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
    OK(ID3D11Device_CreateBuffer(d,&desc,0,&dynamicC));
    desc.ByteWidth=16;
    OK(ID3D11Device_CreateBuffer(d,&desc,0,&dynamicTint));
    OK(ID3D11Device_CreateVertexShader(d,dynamicVSCode,sizeof(dynamicVSCode),0,&dynamicVertex));
    OK(ID3D11Device_CreatePixelShader(d,dynamicPSCode,sizeof(dynamicPSCode),0,&dynamicPixel));
    D3D11_INPUT_ELEMENT_DESC layout[2]={
        {"POSITION",0,DXGI_FORMAT_R32G32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
        {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,8,D3D11_INPUT_PER_VERTEX_DATA,0}};
    OK(ID3D11Device_CreateInputLayout(d,layout,2,dynamicVSCode,sizeof(dynamicVSCode),&dynamicLayout));
}
static void releaseDynamic(void){
    DROP(dynamicV);DROP(dynamicC);DROP(dynamicTint);DROP(dynamicVertex);DROP(dynamicPixel);DROP(dynamicLayout);
}
static void rewriteBuffer(ID3D11Buffer *buf,const float *payload,size_t n){
    D3D11_MAPPED_SUBRESOURCE m;
    OK(ID3D11DeviceContext_Map(c,(ID3D11Resource*)buf,0,D3D11_MAP_WRITE_DISCARD,0,&m));
    memcpy(m.pData,payload,n);
    ID3D11DeviceContext_Unmap(c,(ID3D11Resource*)buf,0);
}
static void dynamicDraw(int x,int y,int pass,const Shift *s,int ref,int record){
    if(ref>=0&&s){x+=s->pixels[ref].x;y+=s->pixels[ref].y;}
    UINT stride=16,first=1+pass%6,offset=(pass%3+1)*16;
    float vertices[128]={0};
    for(unsigned v=0;v<6;v++){
        float *z=vertices+offset/4+(first+v)*4;
        float a=v==1||v==4||v==5,b=v==2||v==3||v==5;
        z[0]=x+16*a-pass;z[1]=y+16*b+pass;
        z[2]=a*32;z[3]=b*32;
    }
    float tr[]={pass,-pass,(float)W,(float)H,0,0,0,0};
    float tint[]={pass%2?.3f:.91f,pass%3?.6f:.94f,.8f,.77f};
    rewriteBuffer(dynamicV,vertices,sizeof(vertices));
    rewriteBuffer(dynamicC,tr,sizeof(tr));
    rewriteBuffer(dynamicTint,tint,sizeof(tint));
    ID3D11DeviceContext_IASetInputLayout(c,dynamicLayout);
    ID3D11DeviceContext_IASetVertexBuffers(c,0,1,&dynamicV,&stride,&offset);
    ID3D11DeviceContext_VSSetShader(c,dynamicVertex,0,0);
    ID3D11DeviceContext_PSSetShader(c,dynamicPixel,0,0);
    ID3D11DeviceContext_VSSetConstantBuffers(c,0,1,&dynamicC);
    ID3D11DeviceContext_VSSetConstantBuffers(c,3,1,&dynamicTint);
    ID3D11DeviceContext_PSSetConstantBuffers(c,3,1,&dynamicTint);
    ID3D11ShaderResourceView *slots[]={atlas.srv,colours[4+pass%3].srv};
    ID3D11DeviceContext_PSSetShaderResources(c,0,2,slots);
    D3D11_VIEWPORT vp={0,0,(float)W,(float)H,0,1};
    ID3D11DeviceContext_RSSetViewports(c,1,&vp);
    ID3D11DeviceContext_OMSetBlendState(c,blending,0,~0u);
    if(record){const Shift *outer=mirror.shift;mirror.shift=s;samplePrimitive(c,6,first);mirror.shift=outer;}
    else ID3D11DeviceContext_Draw(c,6,first);
}
static void resetDynamic(void){
    UINT zero=0;
    ID3D11Buffer *nul=0;
    ID3D11ShaderResourceView *empty=0;
    ID3D11DeviceContext_IASetInputLayout(c,NULL);
    ID3D11DeviceContext_IASetVertexBuffers(c,0,1,&nul,&zero,&zero);
    ID3D11DeviceContext_VSSetShader(c,gpu.vs,0,0);
    ID3D11DeviceContext_VSSetConstantBuffers(c,0,1,&nul);
    ID3D11DeviceContext_VSSetConstantBuffers(c,3,1,&nul);
    ID3D11DeviceContext_PSSetConstantBuffers(c,3,1,&nul);
    ID3D11DeviceContext_PSSetShaderResources(c,1,1,&empty);
    // Simulate the engine reusing its draw buffers right before presentation.
    float poison[128]={0};
    rewriteBuffer(dynamicV,poison,sizeof(poison));
    rewriteBuffer(dynamicC,poison,32);
    rewriteBuffer(dynamicTint,poison,16);
}
