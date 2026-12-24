// ===== skybox kustom: digambar di titik CClouds::Render (0x53DFA0) =====
static const char*SKYNAMES[7]={"Asli game","Langit Merah","Galaksi","Aurora","Senja","Gambar saya","Pulau Melayang"};
static int skySel=0,skyMoon=1;static float skySpin=1;
static IDirect3DTexture9*skyTex[7],*moonTex,*cloudTex;static int skyAni=1;
static float h3(int x,int y,int z){unsigned n=x*374761393u+y*668265263u+z*1442695041u;n=(n^(n>>13))*1274126177u;return (n&0xFFFF)/65535.f;}
static float vn(float x,float y,float z){int X=(int)floorf(x),Y=(int)floorf(y),Z=(int)floorf(z);float a=x-X,b=y-Y,c=z-Z;a=a*a*(3-2*a);b=b*b*(3-2*b);c=c*c*(3-2*c);
  auto L=[](float p,float q,float t){return p+(q-p)*t;};
  return L(L(L(h3(X,Y,Z),h3(X+1,Y,Z),a),L(h3(X,Y+1,Z),h3(X+1,Y+1,Z),a),b),L(L(h3(X,Y,Z+1),h3(X+1,Y,Z+1),a),L(h3(X,Y+1,Z+1),h3(X+1,Y+1,Z+1),a),b),c);}
static float fbm(float x,float y,float z){float s=0,a=.5f;for(int i=0;i<5;i++){s+=vn(x,y,z)*a;x*=2.1f;y*=2.1f;z*=2.1f;a*=.5f;}return s;}
static DWORD rgb3(float r,float g,float b,float a=255){auto c=[](float v){return (DWORD)(v<0?0:v>255?255:v);};return (c(a)<<24)|(c(r)<<16)|(c(g)<<8)|c(b);}
static IDirect3DTexture9*makeTex(IDirect3DDevice9*d,int w,int h,int kind){
  IDirect3DTexture9*t=0;D3DLOCKED_RECT lr;
  if(FAILED(d->CreateTexture(w,h,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&t,0))||FAILED(t->LockRect(0,&lr,0,0)))return 0;
  for(int y=0;y<h;y++){DWORD*o=(DWORD*)((BYTE*)lr.pBits+y*lr.Pitch);float v=y/(h-1.f);
    for(int x=0;x<w;x++){float an=x*6.2831853f/w,cx=cosf(an)*2.2f,cy=sinf(an)*2.2f;DWORD c=0;
      if(kind==0){float dx=x/(w-1.f)*2-1,dy=v*2-1,r=sqrtf(dx*dx+dy*dy);float disc=r<.45f?1:0,glow=r<1?(1-r)*(1-r):0;
        c=rgb3(255,250,245,disc*255+glow*330);}
      else if(kind==6){float el=(1-v)*1.82f-.25f;
        float ridge=.02f+.14f*fbm(cx*1.6f+3,cy*1.6f,0.f)-.05f,far_=ridge+.05f*fbm(cx*3,cy*3,5);
        float k=clamp01(el/.9f);c=rgb3(175-k*150,215-k*105,250-k*35);
        if(el<far_)c=rgb3(140,185,200);if(el<ridge)c=rgb3(120+el*200,170+el*200,140);}
      else if(kind==7){float n=fbm(cx*1.7f+2,cy*1.7f,v*9),el=(1-v)*1.82f-.25f;
        float k=clamp01((n-.5f)*7)*clamp01((el-.05f)*8)*clamp01((1.1f-el)*3),lit=clamp01((fbm(cx*1.7f+2,cy*1.7f,v*9-.35f)-n)*5+.6f);
        c=rgb3(190+lit*65,205+lit*50,230+lit*25,k*245);}
      else{float n=fbm(cx+7,cy+7,v*6),m=fbm(cx*2+n*3,cy*2,v*9+n*3);
        if(kind==1){float k=m>.52f?1:m>.47f?(m-.47f)*20:0;c=rgb3(175-k*160+n*50,28-k*24,18-k*14);if(m<.33f)c=rgb3(235,150,135);}
        else if(kind==2){float k=n*n*2.2f-.25f;if(k<0)k=0;float s=h3(x,y,9)>.996f?255:0;c=rgb3(8+k*150*m+s,6+k*50+s,28+k*220+s);}
        else if(kind==3){float band=fbm(cx,cy,v*2),g=fabsf(v-.3f-band*.45f);g=g<.22f?1-g/.22f:0;g*=.4f+m;c=rgb3(5+g*70*n,12+g*240,30+g*170*m*1.3f);}
        else{float k=m>.48f?(m-.48f)*4:0;c=rgb3(60+v*200+k*90,30+v*90+k*40,110-v*60+k*50);}}
      o[x]=c;}}
  t->UnlockRect(0);return t;
}
static IDirect3DTexture9*loadImg(IDirect3DDevice9*d,const char*base){
  typedef HRESULT(WINAPI*F)(IDirect3DDevice9*,const char*,IDirect3DTexture9**);static F fn;
  for(int v=43;!fn&&v>=24;v--){char n[32];sprintf(n,"d3dx9_%d.dll",v);HMODULE m=LoadLibraryA(n);if(m)fn=(F)GetProcAddress(m,"D3DXCreateTextureFromFileA");}
  if(!fn)return 0;const char*ext[2]={".png",".jpg"};
  for(int i=0;i<2;i++){char p[64];sprintf(p,"%s%s",base,ext[i]);IDirect3DTexture9*t=0;if(SUCCEEDED(fn(d,p,&t)))return t;}
  return 0;
}
static IDirect3DTexture9*skyGet(IDirect3DDevice9*d,int i){
  static bool tried[7];if(i<1||i>6)return 0;
  if(!tried[i]){tried[i]=true;skyTex[i]=i==5?loadImg(d,"KillFX_sky"):makeTex(d,i==6?1024:512,i==6?512:256,i);}
  return skyTex[i];
}
// ---- animasi langit: semua digambar sebagai segitiga berwarna di layar
struct CV{float x,y,z,w;DWORD c;};
static void stri(IDirect3DDevice9*d,float x1,float y1,DWORD c1,float x2,float y2,DWORD c2,float x3,float y3,DWORD c3){
  CV v[3]={{x1,y1,1,1,c1},{x2,y2,1,1,c2},{x3,y3,1,1,c3}};d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,1,v,sizeof(CV));}
static void sseg(IDirect3DDevice9*d,float x1,float y1,float x2,float y2,float w,DWORD c1,DWORD c2){
  float dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy);if(l<.1f)return;float nx=-dy/l*w,ny=dx/l*w;
  stri(d,x1+nx,y1+ny,c1,x1-nx,y1-ny,c1,x2+nx,y2+ny,c2);stri(d,x1-nx,y1-ny,c1,x2-nx,y2-ny,c2,x2+nx,y2+ny,c2);}
static bool skyPoint(float az,float el,float W,float H,float&X,float&Y){
  const float*m=(const float*)0xB6FA2C;float x=sinf(az)*cosf(el),y=cosf(az)*cosf(el),z=sinf(el);
  float cz=x*m[2]+y*m[6]+z*m[10];if(cz<.25f)return false;
  X=(x*m[0]+y*m[4]+z*m[8])/cz*W;Y=(x*m[1]+y*m[5]+z*m[9])/cz*H;return true;}
static void island(IDirect3DDevice9*d,float X,float Y,float r,float t,int seed){
  float px0=X-r,py0=Y;
  for(int k=1;k<=8;k++){float u=k/8.f,px1=X-r+2*r*u,py1=k==8?Y:Y+r*(.25f+.75f*sinf(u*3.14159f))*(.6f+.6f*h3(seed,k,1));
    stri(d,X,Y,rgb3(150,130,115),px0,py0,rgb3(120,105,95),px1,py1,rgb3(75,65,70));px0=px1;py0=py1;}
  for(int k=0;k<20;k++){float a=k*.31416f,b=(k+1)*.31416f;
    stri(d,X,Y-r*.04f,rgb3(150,210,80),X+cosf(a)*r*1.03f,Y+sinf(a)*r*.2f,rgb3(80,150,55),X+cosf(b)*r*1.03f,Y+sinf(b)*r*.2f,rgb3(80,150,55));}
  for(int k=0;k<4;k++){float tx=X+(h3(seed,k,2)-.5f)*r*1.3f,th=r*(.18f+.14f*h3(seed,k,3));
    stri(d,tx,Y-th*1.6f,rgb3(70,160,70),tx-th*.6f,Y,rgb3(35,100,50),tx+th*.6f,Y,rgb3(35,100,50));}
  // air terjun: garis putus yang jatuh terus
  float wx=X+r*.45f,top=Y+r*.14f,len=r*2.1f;
  sseg(d,wx,top,wx,top+len,r*.09f,rgb3(200,235,255,170),rgb3(200,235,255,0));
  for(int i=0;i<22;i++){float u=fmodf(h3(seed,i,4)+t*.7f,1),x=wx+(h3(seed,i,5)-.5f)*r*.17f,y=top+u*len;
    sseg(d,x,y,x,y+r*.16f,r*.012f+.5f,rgb3(255,255,255,230*(1-u)),rgb3(255,255,255,0));}
}
static void skyAnim(IDirect3DDevice9*d,float W,float H){
  d->SetTexture(0,0);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
  d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
  float t=(GetTickCount()%1000000)/1000.f,X,Y;
  if(skySel==6){ // pulau melayang naik turun
    static const float P_[5][3]={{.0f,.34f,.10f},{1.3f,.24f,.065f},{2.6f,.42f,.08f},{-1.5f,.3f,.075f},{-2.7f,.2f,.055f}};
    for(int i=0;i<5;i++)if(skyPoint(P_[i][0],P_[i][1]+.012f*sinf(t*.6f+i*2),W,H,X,Y))island(d,X,Y,H*P_[i][2],t,i);}
  if(skySel==4||skySel==6){ // kawanan burung mengepak
    for(int i=0;i<9;i++){float az=t*.045f+(i%3)*.05f+i*.012f+(i/3)*2.1f,el=.27f+.025f*(i%4)+.01f*sinf(t+i);
      if(!skyPoint(az,el,W,H,X,Y))continue;float s=H*.011f,f=sinf(t*7+i*1.7f)*s*.7f;DWORD c=rgb3(40,45,60,220);
      sseg(d,X-s,Y-f,X,Y,1,c,c);sseg(d,X,Y,X+s,Y-f,1,c,c);}}
  if(skySel>=1&&skySel<=3){ // meteor / bintang jatuh
    for(int i=0;i<6;i++){float p=t*.45f+i*.37f,u=fmodf(p,1);int n=(int)p*7+i;if(u>.4f)continue;u/=.4f;
      float az=h3(n,i,6)*6.2831853f,el=.75f-h3(n,i,7)*.3f,x2,y2;
      if(!skyPoint(az+u*.35f,el-u*.28f,W,H,X,Y)||!skyPoint(az+(u-.25f)*.35f,el-(u-.25f)*.28f,W,H,x2,y2))continue;
      float a=sinf(u*3.14159f)*255;DWORD head=skySel==1?rgb3(255,190,90,a):rgb3(230,245,255,a);
      sseg(d,x2,y2,X,Y,2,head&0x00FFFFFF,head);}}
}
struct SV{float x,y,z,w,u,v;};
static void drawSky(IDirect3DDevice9*d){
  IDirect3DTexture9*tex=skyGet(d,skySel);if(!tex)return;
  if(!moonTex){moonTex=loadImg(d,"KillFX_moon");if(!moonTex)moonTex=makeTex(d,256,256,0);}
  const float*m=(const float*)0xB6FA2C;D3DVIEWPORT9 vp;d->GetViewport(&vp);float W=vp.Width,H=vp.Height;
  // baris matriks view -> dibalik untuk mendapat arah pandang tiap titik layar
  float a=m[0],b=m[4],c=m[8],e=m[1],f=m[5],g=m[9],h=m[2],i=m[6],j=m[10];
  float det=a*(f*j-g*i)-b*(e*j-g*h)+c*(e*i-f*h);if(fabsf(det)<1e-6f)return;
  float I[9]={(f*j-g*i)/det,(c*i-b*j)/det,(b*g-c*f)/det,(g*h-e*j)/det,(a*j-c*h)/det,(c*e-a*g)/det,(e*i-f*h)/det,(b*h-a*i)/det,(a*f-b*e)/det};
  IDirect3DStateBlock9*sb;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&sb)))return;
  d->SetVertexShader(0);d->SetPixelShader(0);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
  const D3DRENDERSTATETYPE rs[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_LIGHTING,D3DRS_FOGENABLE,D3DRS_ALPHATESTENABLE,D3DRS_ALPHABLENDENABLE,D3DRS_STENCILENABLE,D3DRS_SCISSORTESTENABLE};
  for(auto s:rs)d->SetRenderState(s,0);d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);
  d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_TEXTURE);
  d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_TEXTURE);
  d->SetTextureStageState(0,D3DTSS_TEXCOORDINDEX,0);d->SetTextureStageState(0,D3DTSS_TEXTURETRANSFORMFLAGS,0);d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
  d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_WRAP);d->SetSamplerState(0,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
  d->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);d->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
  d->SetTexture(0,tex);
  if(skySel==6&&!cloudTex)cloudTex=makeTex(d,1024,512,7);
  float drift=fmodf(GetTickCount()*.000004f*skySpin,1);
  auto vert=[&](float sx,float sy){float px_=sx/W,py_=sy/H;
    float x=I[0]*px_+I[1]*py_+I[2],y=I[3]*px_+I[4]*py_+I[5],z=I[6]*px_+I[7]*py_+I[8];
    float el=atan2f(z,sqrtf(x*x+y*y));SV v={sx+vp.X-.5f,sy+vp.Y-.5f,1,1,atan2f(x,y)/6.2831853f+drift,1-(el+.25f)/1.82f};return v;};
  const int NX=40,NY=24;
  for(int gy=0;gy<NY;gy++)for(int gx=0;gx<NX;gx++){
    SV q[4]={vert(gx*W/NX,gy*H/NY),vert((gx+1)*W/NX,gy*H/NY),vert(gx*W/NX,(gy+1)*H/NY),vert((gx+1)*W/NX,(gy+1)*H/NY)};
    for(int k=1;k<4;k++){while(q[k].u-q[0].u>.5f)q[k].u-=1;while(q[0].u-q[k].u>.5f)q[k].u+=1;}
    d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(SV));
    if(skySel==6&&cloudTex){ // awan putih, lapisan terpisah yang melaju lebih cepat
      for(auto&p:q)p.u+=drift*2;d->SetTexture(0,cloudTex);
      d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
      d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(SV));d->SetRenderState(D3DRS_ALPHABLENDENABLE,0);d->SetTexture(0,tex);}}
  // bulan / lambang di arah utara
  float dx=0,dy=.87f,dz=.5f,cz=h*dx+i*dy+j*dz;
  if(skyMoon&&skySel!=6&&moonTex&&cz>.15f){float X=(a*dx+b*dy+c*dz)/cz*W+vp.X,Y=(e*dx+f*dy+g*dz)/cz*H+vp.Y,r=H*.17f;
    d->SetTexture(0,moonTex);d->SetSamplerState(0,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
    d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);d->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
    SV q[4]={{X-r,Y-r,1,1,0,0},{X+r,Y-r,1,1,1,0},{X-r,Y+r,1,1,0,1},{X+r,Y+r,1,1,1,1}};d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,q,sizeof(SV));}
  if(skyAni)skyAnim(d,W,H);
  sb->Apply();sb->Release();
}
#include "sky2.h"
typedef void(__cdecl*VoidFn)();static VoidFn oClouds;
static bool skyHooked;
static void hClouds(){if(skySel&&gDev&&skyGet(gDev,skySel))drawSky(gDev);else oClouds();if(gDev)skyExtras(gDev);}
static void hookSky(IDirect3DDevice9*d){
  BYTE*at_=(BYTE*)0x53DFA0;if(*at_!=0xE8)return;gDev=d;
  oClouds=(VoidFn)(at_+5+*(int*)(at_+1));DWORD o;
  VirtualProtect(at_,5,PAGE_EXECUTE_READWRITE,&o);*(int*)(at_+1)=(int)((BYTE*)hClouds-(at_+5));VirtualProtect(at_,5,o,&o);
  FlushInstructionCache(GetCurrentProcess(),at_,5);skyHooked=true;
}
