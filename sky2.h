// ===== Tambahan langit: aset animasi 3D di atas langit BAWAAN game (tidak mengganti skybox) =====
// Semua segitiga berwarna, digambar di titik CClouds::Render (sebelum dunia), jadi tertutup gedung/gunung.
#include <vector>
#include <algorithm>
enum{SK_SUN,SK_MOON,SK_SATURN,SK_EARTH,SK_GALAXY,SK_STARS,SK_SHOOT,SK_COMET,SK_AURORA,SK_RAINBOW,SK_CLOUDS,SK_BIRDS,
  SK_BALLOON,SK_BLIMP,SK_JET,SK_UFO,SK_DRAGON,SK_WHALE,SK_KITES,SK_LANTERN,SK_FIREWORK,SK_ISLAND,SK_BLACKHOLE,SK_SATELLITE,NSKY};
static const char*SKY_NAMES[NSKY]={"Matahari","Bulan","Planet Cincin","Planet Bumi","Galaksi Spiral","Bintang Kelip","Bintang Jatuh","Komet",
  "Aurora","Pelangi","Awan Gumpal","Kawanan Burung","Balon Udara","Kapal Udara","Pesawat Jet","UFO","Naga Langit","Paus Langit",
  "Layang-layang","Lampion","Kembang Api","Pulau Melayang","Lubang Hitam","Satelit"};
struct SkyItem{int on;float az,el,size,speed,alpha;int count;float extra;}; // az/el derajat
struct SkyCfg{int magic,master,sunClock,moonClock;SkyItem it[NSKY];};
static const SkyCfg SKYDEF={0x32594B53,1,0,0,{
  {1,110,35,1,1,1,1,0},{0,290,30,1,1,1,1,.35f},{0,40,40,1,1,1,1,0},{0,200,45,1,1,1,1,0},{0,330,55,1,1,.9f,1,0},{0,0,35,1,1,1,350,0},
  {0,0,45,1,1,1,4,0},{0,70,48,1,1,1,1,0},{0,0,25,1,1,.8f,3,0},{0,20,8,1,1,.55f,1,0},{0,0,22,1,1,.85f,10,0},{1,45,20,1,1,1,12,0},
  {0,75,18,1,1,1,3,0},{0,300,20,1,1,1,1,0},{0,160,30,1,1,1,1,0},{0,250,28,1,1,1,2,0},{0,10,26,1,1,1,1,0},{0,130,30,1,1,.95f,2,0},
  {0,190,16,1,1,1,5,0},{0,0,20,1,1,1,30,0},{0,30,28,1,1,1,4,0},{0,340,18,1,1,1,3,0},{0,220,50,1,1,1,1,0},{0,100,55,1,1,1,1,0}}};
static SkyCfg sky=SKYDEF;
static float skyPh[NSKY]; // waktu animasi tiap aset (ikut slider kecepatan tanpa loncat)
static const float D2R=.0174533f;
// gerak keliling (derajat per detik); 0 = diam di tempat
static const float SKY_DRIFT[NSKY]={0,0,0,0,0,0,0,0,0,0,1.1f,2.2f,.7f,1.4f,5,0,3,1.8f,0,0,0,.25f,0,3.5f};
static void skySave(){FILE*f=fopen("KillFX_sky.cfg","wb");if(f){fwrite(&sky,sizeof sky,1,f);fclose(f);}}
static void skyLoad(){SkyCfg c=SKYDEF;FILE*f=fopen("KillFX_sky.cfg","rb");if(!f)return;size_t n=fread(&c,1,sizeof c,f);fclose(f);
  if(n!=sizeof c||c.magic!=SKYDEF.magic)return;
  for(int i=0;i<NSKY;i++){SkyItem&s=c.it[i];if(!(s.size>=.2f&&s.size<=4&&s.speed>=0&&s.speed<=4&&s.alpha>=0&&s.alpha<=1&&s.count>=1&&s.count<=800&&s.az>=-720&&s.az<=720&&s.el>=-10&&s.el<=90))s=SKYDEF.it[i];}
  sky=c;}

// ---- kumpulan vertex
struct KV{float x,y,z,w;DWORD c;};
struct SkyBatch{int start;bool add;};
static std::vector<KV>kv;static std::vector<SkyBatch>kb;
static float kW,kH,kX,kY;static const float*kM;
static void kBlend(bool add){if(kb.empty()||kb.back().add!=add)kb.push_back({(int)kv.size(),add});}
static DWORD kc(U rgb,float a){a=clamp01(a);return ((DWORD)(a*255)<<24)|(rgb&0xFFFFFF);}
// bingkai lokal satu aset: d = arah, r = kanan, u = atas, s = besar sudut
struct KF{P d,r,u;float s;};
static KF kframe(float az,float el,float s){
  P d={sinf(az)*cosf(el),cosf(az)*cosf(el),sinf(el)},r={cosf(az),-sinf(az),0},u=cross(r,d);return {d,r,u,s};}
static P kw(const KF&f,P p){return f.d+(f.r*p.x+f.u*p.y-f.d*p.z)*f.s;} // z+ = mendekati penonton
static bool kproj(P a,float&X,float&Y){
  float z=a.x*kM[2]+a.y*kM[6]+a.z*kM[10];if(z<.15f)return false;
  X=kX+(a.x*kM[0]+a.y*kM[4]+a.z*kM[8])/z*kW;Y=kY+(a.x*kM[1]+a.y*kM[5]+a.z*kM[9])/z*kH;return true;}
static void ktriW(P a,P b,P c,DWORD ca,DWORD cb,DWORD cc){
  float x1,y1,x2,y2,x3,y3;if(!kproj(a,x1,y1)||!kproj(b,x2,y2)||!kproj(c,x3,y3))return;
  kv.push_back({x1,y1,1,1,ca});kv.push_back({x2,y2,1,1,cb});kv.push_back({x3,y3,1,1,cc});}
static void ktri(const KF&f,P a,P b,P c,DWORD ca,DWORD cb,DWORD cc){ktriW(kw(f,a),kw(f,b),kw(f,c),ca,cb,cc);}
static void kline(const KF&f,P a,P b,float w,DWORD c1,DWORD c2){
  float x1,y1,x2,y2;if(!kproj(kw(f,a),x1,y1)||!kproj(kw(f,b),x2,y2))return;
  float dx=x2-x1,dy=y2-y1,l=sqrtf(dx*dx+dy*dy);if(l<.1f)return;float nx=-dy/l*w*kH/1400,ny=dx/l*w*kH/1400;
  KV A={x1+nx,y1+ny,1,1,c1},B={x1-nx,y1-ny,1,1,c1},C_={x2+nx,y2+ny,1,1,c2},D={x2-nx,y2-ny,1,1,c2};
  kv.push_back(A);kv.push_back(B);kv.push_back(C_);kv.push_back(B);kv.push_back(D);kv.push_back(C_);}
static void kdisc(const KF&f,P c,float rx,float ry,DWORD in,DWORD out,int n=28){
  for(int i=0;i<n;i++){float a=i*TAU/n,b=(i+1)*TAU/n;ktri(f,c,c+P{cosf(a)*rx,sinf(a)*ry,0},c+P{cosf(b)*rx,sinf(b)*ry,0},in,out,out);}}
// ---- mesh lokal dengan urutan kedalaman
struct KT{P a,b,c;DWORD ka,kb,kc;float z;};
static std::vector<KT>km;
static P kLight={-.5f,.55f,.67f};
static DWORD kshade(P n,U rgb,float al,float amb=.4f){
  float d=n.x*kLight.x+n.y*kLight.y+n.z*kLight.z;d=d>0?d:0;float s=d*d;s*=s;s*=s;
  return kc(mixU(mixU(0x000000,rgb,amb+(1-amb)*d),0xFFFFFF,s*.4f),al);}
static void mtri(P a,P b,P c,DWORD ka,DWORD kb_,DWORD kc_){km.push_back({a,b,c,ka,kb_,kc_,a.z+b.z+c.z});}
static void mflat(P a,P b,P c,U rgb,float al){P n=unit(cross(b-a,c-a),P{0,0,1});if(n.z<0)n=n*-1;DWORD k=kshade(n,rgb,al);mtri(a,b,c,k,k,k);}
static void mflush(const KF&f){std::sort(km.begin(),km.end(),[](const KT&p,const KT&q){return p.z<q.z;});
  for(auto&x:km)ktri(f,x.a,x.b,x.c,x.ka,x.kb,x.kc);km.clear();}
// bola / elipsoid; warna tiap vertex dari fungsi col(normal)
template<class F>static void msphere(P c,float rx,float ry,float rz,int nu,int nv,F col){ // tiap vertex dihitung sekali
  static std::vector<P>p;static std::vector<DWORD>k;p.resize((size_t)(nu+1)*(nv+1));k.resize(p.size());
  for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){float a=(i%nu)*TAU/nu,b=j*3.14159f/nv-1.5708f;
    P n={cosf(b)*sinf(a),sinf(b),cosf(b)*cosf(a)};int v=j*(nu+1)+i;p[v]=c+P{n.x*rx,n.y*ry,n.z*rz};k[v]=col(n);}
  for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){int v=j*(nu+1)+i,w=v+nu+1;
    mtri(p[v],p[v+1],p[w+1],k[v],k[v+1],k[w+1]);mtri(p[v],p[w+1],p[w],k[v],k[w+1],k[w]);}}
static void mball(P c,float rx,float ry,float rz,U rgb,float al,int nu=14,int nv=9){msphere(c,rx,ry,rz,nu,nv,[&](P n){return kshade(n,rgb,al);});}
static void mtube(const std::vector<P>&p,const std::vector<float>&r,U top,U belly,float al,int sides,int stripe=0){
  int n=(int)p.size();if(sides>24)sides=24;P prev[24];DWORD pk[24];
  for(int i=0;i<n;i++){P d=unit(p[i<n-1?i+1:i]-p[i>0?i-1:i],P{1,0,0}),s=unit(cross(d,fabsf(d.y)>.95f?P{0,0,1}:P{0,1,0}),P{0,0,1}),up=cross(s,d);
    if(up.y<0){up=up*-1;s=s*-1;}P cur[24];DWORD ck[24];
    for(int k=0;k<sides;k++){float a=k*TAU/sides;P nm=s*cosf(a)+up*sinf(a);cur[k]=p[i]+nm*r[i];
      U c=nm.y<-.3f?belly:(stripe&&(i/stripe)&1)?mixU(top,0xFFFFFF,.25f):top;ck[k]=kshade(nm,c,al);}
    if(i)for(int k=0;k<sides;k++){int j=(k+1)%sides;mtri(prev[k],prev[j],cur[j],pk[k],pk[j],ck[j]);mtri(prev[k],cur[j],cur[k],pk[k],ck[j],ck[k]);}
    for(int k=0;k<sides;k++){prev[k]=cur[k];pk[k]=ck[k];}}}
static void mcyl(P a,P b,float r1,float r2,U rgb,float al,int sides=8){std::vector<P>p={a,b};std::vector<float>r={r1,r2};mtube(p,r,rgb,rgb,al,sides);}
// bentuk putar mengelilingi sumbu tegak: prof = {jari-jari, tinggi}
template<class F>static void mlathe(P c,const float(*prof)[2],int n,int sides,float spin,F col){
  for(int i=0;i<n-1;i++)for(int k=0;k<sides;k++){P p[4];DWORD cc[4];
    for(int q=0;q<4;q++){int ii=i+(q>=2?1:0),kk=k+((q==1||q==2)?1:0);float a=kk*TAU/sides+spin;
      float dr=prof[ii<n-1?ii+1:ii][0]-prof[ii>0?ii-1:ii][0],dy=prof[ii<n-1?ii+1:ii][1]-prof[ii>0?ii-1:ii][1];
      P nm=unit(P{sinf(a)*dy,-dr,cosf(a)*dy},P{0,1,0});if(dy<0)nm=nm*-1;
      p[q]=c+P{sinf(a)*prof[ii][0],prof[ii][1],cosf(a)*prof[ii][0]};cc[q]=col(nm,ii,k);}
    mtri(p[0],p[1],p[2],cc[0],cc[1],cc[2]);mtri(p[0],p[2],p[3],cc[0],cc[2],cc[3]);}}

static float kfbm(P p){return fbm(p.x,p.y,p.z);}
static float frac_(float v){return v-floorf(v);}

// ================= aset =================
static void skSun(const KF&f,float t,float al,float W,float H){
  kBlend(true);
  kdisc(f,{0,0,0},6,6,kc(0xFFB050,al*.22f),kc(0xFF6000,0),48);
  kdisc(f,{0,0,0},2.8f,2.8f,kc(0xFFD070,al*.5f),kc(0xFF8000,0),48);
  for(int i=0;i<36;i++){float a=i*TAU/36+t*.06f*(i&1?1:-1),len=1.9f+1.6f*rnd(i)+.45f*sinf(t*1.7f+i*2.3f),w=.035f+.04f*rnd(i+5);
    ktri(f,{cosf(a-w),sinf(a-w),0},{cosf(a+w),sinf(a+w),0},{cosf(a)*len,sinf(a)*len,0},kc(0xFFD070,al*.34f),kc(0xFFD070,al*.34f),kc(0xFF9020,0));}
  for(int k=0;k<5;k++){float a0=k*1.37f+t*.04f,h=(.22f+.18f*sinf(t*.7f+k*2))*(1+.5f*rnd(k)),sp=.22f+.18f*rnd(k+2);P prev={0,0,0};
    for(int i=0;i<=24;i++){float q=i/24.f,a=a0+(q-.5f)*sp*2,r=.98f+h*sinf(q*3.14159f)+.025f*sinf(q*20+t*6);P p={cosf(a)*r,sinf(a)*r,0};
      if(i){kline(f,prev,p,5,kc(0xFF5010,al*.55f),kc(0xFF5010,al*.55f));kline(f,prev,p,1.6f,kc(0xFFD060,al*.8f),kc(0xFFD060,al*.8f));}prev=p;}}
  kBlend(false);
  // piringan bergranula: warna tiap vertex dari noise yang mengalir
  const int NA=64,NR=14;
  auto col=[&](float r,float a){float z=sqrtf(r>=1?0:1-r*r),rot=t*.06f;
    P p={cosf(a)*r*cosf(rot)-z*sinf(rot),sinf(a)*r,cosf(a)*r*sinf(rot)+z*cosf(rot)};
    float n=kfbm(p*7+P{0,t*.12f,0}),sp=kfbm(p*3.2f+P{11,3,7});
    U c=mixU(0xFFB020,0xFFFBE0,clamp01((n-.3f)*2.2f)*(.35f+.65f*z));if(sp<.32f)c=mixU(c,0xB04800,(.32f-sp)*9);
    return kc(mixU(0xFF7808,c,.25f+.75f*z),al);};
  for(int j=0;j<NR;j++)for(int i=0;i<NA;i++){float r0=j/(float)NR,r1=(j+1)/(float)NR,a0=i*TAU/NA,a1=(i+1)*TAU/NA;
    P p0={cosf(a0)*r0,sinf(a0)*r0,0},p1={cosf(a1)*r0,sinf(a1)*r0,0},p2={cosf(a1)*r1,sinf(a1)*r1,0},p3={cosf(a0)*r1,sinf(a0)*r1,0};
    DWORD c0=col(r0,a0),c1=col(r0,a1),c2=col(r1,a1),c3=col(r1,a0);ktri(f,p0,p1,p2,c0,c1,c2);ktri(f,p0,p2,p3,c0,c2,c3);}
  kBlend(true);kdisc(f,{0,0,0},1.25f,1.25f,kc(0xFFF0C0,al*.25f),kc(0xFF9020,0),48);
  float X,Y;if(kproj(f.d,X,Y)){ // pantulan lensa
    float cx=kX+W/2,cy=kY+H/2;static const float q[5][3]={{.45f,.018f,0},{.8f,.035f,1},{1.25f,.012f,2},{1.55f,.05f,0},{1.9f,.025f,1}};
    static const U lc[3]={0xFF9050,0x60C0FF,0x90FF90};
    for(auto&k:q){float x=X+(cx-X)*k[0],y=Y+(cy-Y)*k[0],r=H*k[1];DWORD in=kc(lc[(int)k[2]],al*.04f),out=kc(lc[(int)k[2]],al*.17f);
      for(int i=0;i<6;i++){float a=i*TAU/6,b=(i+1)*TAU/6;kv.push_back({x,y,1,1,in});kv.push_back({x+cosf(a)*r,y+sinf(a)*r,1,1,out});kv.push_back({x+cosf(b)*r,y+sinf(b)*r,1,1,out});}}}
}
static void skMoon(const KF&f,float t,float al,float phase){
  static const float cr[14][4]={{-.35f,.45f,.82f,.2f},{.3f,.1f,.95f,.26f},{-.55f,-.2f,.8f,.14f},{.15f,-.6f,.78f,.18f},{.62f,.35f,.7f,.12f},{-.1f,.15f,.98f,.09f},
    {.45f,-.3f,.84f,.1f},{-.7f,.3f,.65f,.1f},{-.25f,-.45f,.86f,.08f},{.05f,.7f,.71f,.11f},{.75f,-.15f,.64f,.09f},{-.4f,.05f,.91f,.06f},{.25f,.45f,.86f,.07f},{.4f,-.72f,.57f,.13f}};
  kBlend(true);kdisc(f,{0,0,0},2.6f,2.6f,kc(0x90B0FF,al*.3f),kc(0x203060,0),40);
  for(int k=0;k<2;k++){float r=1.5f+k*.45f+.04f*sinf(t+k*2);P prev={r,0,0};for(int i=1;i<=64;i++){float a=i*TAU/64;P p={cosf(a)*r,sinf(a)*r,0};
      kline(f,prev,p,2,kc(0xC0D8FF,al*.14f),kc(0xC0D8FF,al*.14f));prev=p;}}
  kBlend(false);
  float ph=phase*TAU;P L={sinf(ph),.1f,cosf(ph)};
  msphere({0,0,0},1,1,1,56,36,[&](P n){
    float maria=kfbm(n*2.1f+P{4,9,2}),fine=kfbm(n*9);U c=mixU(0x8C8C96,0xE8E6DC,clamp01((maria-.36f)*3.2f));c=mixU(c,0x606068,clamp01((fine-.5f)*1.6f));
    for(auto&k:cr){P d=n-unit(P{k[0],k[1],k[2]},P{0,0,1});float q=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z)/k[3];
      if(q<.8f)c=mixU(c,0x3C3C48,.65f);else if(q<1.2f)c=mixU(c,0xFFFFFF,.85f*(1-fabsf(q-.99f)/.22f));}
    float d=n.x*L.x+n.y*L.y+n.z*L.z,lit_=clamp01(d*4+.15f);
    return kc(mixU(0x1A2038,c,lit_*(.55f+.45f*clamp01(d))),al*(.25f+.75f*clamp01(lit_+.1f)));});
  mflush(f);
}
static void skSaturn(const KF&f,float t,float al){
  kBlend(true);kdisc(f,{0,0,0},1.8f,1.8f,kc(0xFFC080,al*.18f),kc(0x804020,0),36);kBlend(false);
  msphere({0,0,0},1,.94f,1,48,30,[&](P n){float rot=t*.12f,x=n.x*cosf(rot)-n.z*sinf(rot),z=n.x*sinf(rot)+n.z*cosf(rot);
    float w=kfbm(P{x*2,n.y*6,z*2}),b=sinf(n.y*19+w*5);U c=mixU(0xC88848,0xF4DCA8,clamp01(b*.5f+.5f));c=mixU(c,0x985838,clamp01((w-.55f)*3));
    return kshade(n,c,al,.18f);});
  auto rp=[&](float a,float r){P p={cosf(a)*r,0,sinf(a)*r};p=spinAt(p,{0,0,0},{1,0,0},.42f);return spinAt(p,{0,0,0},{0,0,1},-.3f);};
  for(int b=0;b<9;b++){float r0=1.3f+b*.12f,r1=r0+(b==5?.04f:.11f);U c=b&1?0xD8C098:b%3?0xB89870:0xF0E0C0;
    for(int i=0;i<96;i++){float a=i*TAU/96,bb=(i+1)*TAU/96,sh=.75f+.25f*sinf(a*5+b-t*.8f);DWORD k=kc(mixU(0x000000,c,sh),al*(b==5?.25f:.85f));
      P A=rp(a,r0),B=rp(bb,r0),C_=rp(bb,r1),D=rp(a,r1);mtri(A,B,C_,k,k,k);mtri(A,C_,D,k,k,k);}}
  for(int i=0;i<2;i++){float a=t*(.5f-.2f*i)+i*2.4f;P p=rp(a,2.7f+i*.5f);mball(p,.11f-.03f*i,.11f-.03f*i,.11f-.03f*i,i?0xA0C0E0:0xD8B090,al,12,8);}
  mflush(f);
}
static void skEarth(const KF&f,float t,float al){
  kBlend(true);kdisc(f,{0,0,0},1.45f,1.45f,kc(0x60B0FF,al*.55f),kc(0x1040A0,0),48);kBlend(false);
  msphere({0,0,0},1,1,1,56,36,[&](P n){float rot=t*.09f;P p={n.x*cosf(rot)-n.z*sinf(rot),n.y,n.x*sinf(rot)+n.z*cosf(rot)};
    float land=kfbm(p*2.3f+P{8,1,5}),det=kfbm(p*7);U c=mixU(0x0A3478,0x1C78C0,clamp01((land-.3f)*4));
    if(land>.5f){c=mixU(0x2E8838,0xB09858,clamp01((det-.42f)*4));if(land>.66f)c=mixU(c,0x786858,(land-.66f)*9);}
    if(fabsf(n.y)>.82f+det*.14f)c=0xF0F8FF;
    float rot2=t*.13f;P q={n.x*cosf(rot2)-n.z*sinf(rot2),n.y*2,n.x*sinf(rot2)+n.z*cosf(rot2)};
    c=mixU(c,0xFFFFFF,clamp01((kfbm(q*2.8f+P{2,t*.02f,0})-.5f)*5)*.9f);
    DWORD k=kshade(n,c,al,.15f);return k;});
  mflush(f);
}
static void skGalaxy(const KF&f,float t,float al){
  auto tilt=[&](float x,float y){P p={x,y*.52f,0};return spinAt(p,{0,0,0},{0,0,1},.55f);};
  kBlend(true);
  for(int i=0;i<3;i++)kdisc(f,{0,0,0},3.2f-i*.9f,(3.2f-i*.9f)*.5f,kc(i==2?0xFFF0D0:0x6050C0,al*(.12f+.14f*i)),kc(0x201060,0),40);
  for(int i=0;i<1100;i++){float r=.08f+powf(rnd(i),.8f)*3,arm=(i%3)*TAU/3,a=arm+r*1.9f+(rnd(i+2000)-.5f)*(.9f-.15f*r)+t*(.14f-r*.022f);
    P p=tilt(cosf(a)*r,sinf(a)*r);p.x+=(rnd(i+11)-.5f)*.12f;p.y+=(rnd(i+12)-.5f)*.12f;
    float s=.012f+.03f*rnd(i+4)*rnd(i+4),tw=.7f+.3f*sinf(t*3+i);U c=r<.7f?0xFFE8B0:(i%9==0?0xFF70C0:i%4?0x90B8FF:0xE8F0FF);DWORD k=kc(c,al*tw*(1-r/3.6f));
    ktri(f,p+P{-s,0,0},p+P{0,s,0},p+P{s,0,0},k,k,k);ktri(f,p+P{-s,0,0},p+P{s,0,0},p+P{0,-s,0},k,k,k);}
  kdisc(f,{0,0,0},.55f,.4f,kc(0xFFF8E0,al*.9f),kc(0xFFB060,0),28);kBlend(false);
}
static void skStars(float t,float al,float size,int n,float H){
  kBlend(true);
  for(int i=0;i<n;i++){float az=rnd(i+100)*TAU,el=asinf(.04f+.94f*rnd(i+901));KF f=kframe(az,el,1);float X,Y;if(!kproj(f.d,X,Y))continue;
    float tw=.55f+.45f*sinf(t*(1.5f+3*rnd(i+5))+i),big=rnd(i+33),r=H*.0023f*size*(.7f+2.2f*big*big*big);U c=i%11==0?0xFFD0A0:i%7==0?0xA0C8FF:0xFFFFFF;DWORD k=kc(c,al*tw),e=kc(c,0);
    kv.push_back({X-r,Y,1,1,k});kv.push_back({X,Y-r,1,1,k});kv.push_back({X+r,Y,1,1,k});kv.push_back({X-r,Y,1,1,k});kv.push_back({X+r,Y,1,1,k});kv.push_back({X,Y+r,1,1,k});
    if(big>.93f){float L=r*6*tw,w=r*.35f;const float d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
      for(auto&q:d){kv.push_back({X+q[1]*w,Y+q[0]*w,1,1,k});kv.push_back({X-q[1]*w,Y-q[0]*w,1,1,k});kv.push_back({X+q[0]*L,Y+q[1]*L,1,1,e});}}}
  kBlend(false);
}
static void skShoot(float t,float al,float size,int n,float el0){
  kBlend(true);
  for(int i=0;i<n;i++){float p=t*.33f+i*(1.f/n)+rnd(i)*.4f,u=frac_(p);int cyc=(int)floorf(p)*13+i;if(u>.35f)continue;u/=.35f;
    float az=rnd(cyc)*TAU,el=el0*D2R+(rnd(cyc+3)-.5f)*.5f,dir=rnd(cyc+7)<.5f?-1.f:1.f;KF f=kframe(az,el,.16f*size);
    float fade=sinf(u*3.14159f);P head={dir*(u*3-1.5f),1-u*2,0},tail=head-P{dir*1.3f,-.87f,0}*(.3f+fade);
    kline(f,tail,head,3.5f,kc(0x60A0FF,0),kc(0x80C0FF,al*fade*.6f));kline(f,tail,head,1.4f,kc(0xFFFFFF,0),kc(0xFFFFFF,al*fade));
    kdisc(f,head,.07f*fade,.07f*fade,kc(0xFFFFFF,al*fade),kc(0x60A0FF,0),12);}
  kBlend(false);
}
static void skComet(const KF&f,float t,float al){
  kBlend(true);P dir=unit(P{-1,.55f,0},P{1,0,0}),nr={-dir.y,dir.x,0};
  for(int tail=0;tail<2;tail++){float len=tail?5.5f:4.3f,bend=tail?0:.9f,wid=tail?.22f:.75f;U c=tail?0x50A0FF:0xFFE8C0;P pl={0,0,0},pr={0,0,0};
    for(int i=0;i<=30;i++){float q=i/30.f,w=.1f+wid*q;P m=dir*(len*q)+nr*(bend*q*q*1.6f),l=m+nr*w,r=m-nr*w;DWORD k=kc(c,al*.55f*(1-q)),e=kc(c,0);
      if(i){P pm=(pl+pr)*.5f;float q0=(i-1)/30.f;DWORD k0=kc(c,al*.55f*(1-q0));
        ktri(f,pm,m,l,k0,k,e);ktri(f,pm,l,pl,k0,e,e);ktri(f,pm,r,m,k0,e,k);ktri(f,pm,pr,r,k0,e,e);}pl=l;pr=r;}}
  for(int i=0;i<90;i++){float q=frac_(rnd(i)+t*(.2f+rnd(i+1)*.35f));P p=dir*(5*q)+nr*((rnd(i+2)-.5f)*(.3f+1.4f*q)+q*q);
    kdisc(f,p,.035f*(1-q),.035f*(1-q),kc(0xE0F0FF,al*(1-q)),kc(0x60A0FF,0),6);}
  kdisc(f,{0,0,0},.7f,.7f,kc(0xC0E0FF,al*.8f),kc(0x2060C0,0));kdisc(f,{0,0,0},.2f+.02f*sinf(t*9),.2f,kc(0xFFFFFF,al),kc(0xC0F0FF,al*.6f));
  kBlend(false);
}
static void skAurora(float t,float al,float az0,float el0,float size,int n){
  kBlend(true);
  static const U lo[3]={0x30FF90,0x20E8D0,0x60FF70},hi[3]={0x8040FF,0x3070FF,0xD040C0};
  for(int c=0;c<n&&c<6;c++){float a0=az0+c*1.15f,base=el0+(c%3)*.06f;P pb={0,0,0},pm={0,0,0},pt={0,0,0};float pi_=0;
    for(int i=0;i<=80;i++){float q=i/80.f,az=a0+(q-.5f)*1.9f*size+.07f*sinf(q*9+t*.35f+c);
      float el=base+.07f*sinf(q*7-t*.5f+c*2)+.03f*sinf(q*19+t*.9f),h=(.2f+.14f*vn(q*11,t*.25f,c*3.f))*size;
      float env_=sinf(q*3.14159f),ray=.35f+.65f*vn(q*55+c*9,t*.7f,0),I=env_*ray;
      auto dirv=[&](float e,float da){return P{sinf(az+da)*cosf(e),cosf(az+da)*cosf(e),sinf(e)};};
      P b=dirv(el,0),m=dirv(el+h*.3f,.01f),tp=dirv(el+h,.04f*sinf(t*.4f+q*5));
      if(i){DWORD m0=kc(lo[c%3],al*pi_*.9f),m1=kc(lo[c%3],al*I*.9f),z0=kc(lo[c%3],0),t0=kc(hi[c%3],al*pi_*.45f),t1=kc(hi[c%3],al*I*.45f),z1=kc(hi[c%3],0);
        ktriW(pb,b,m,z0,z0,m1);ktriW(pb,m,pm,z0,m1,m0);ktriW(pm,m,tp,t0,t1,z1);ktriW(pm,tp,pt,t0,z1,z1);}
      pb=b;pm=m;pt=tp;pi_=I;}}
  kBlend(false);
}
static void skRainbow(float t,float al,float az,float el,float size){
  static const U col[7]={0xFF3030,0xFF9020,0xFFE830,0x40E050,0x30B0FF,0x4050F0,0xA040E0};
  KF f=kframe(az,el,tanf(clamp01(size*.33f)*1.2f+.02f));
  for(int ring_=0;ring_<2;ring_++){float R=ring_?1.32f:1.f,A=al*(ring_?.3f:1)*(.9f+.1f*sinf(t*.7f));
    for(int b=0;b<7;b++){int ci=ring_?6-b:b;float r0=R-b*.028f,r1=r0-.028f;
      for(int i=0;i<72;i++){float q=i/72.f,q2=(i+1)/72.f,a=q*3.14159f,a2=q2*3.14159f;
        auto p=[&](float an,float r){return P{cosf(an)*r,sinf(an)*r-.35f,0};};
        DWORD k0=kc(col[ci],A*clamp01(sinf(a)*1.8f)),k1=kc(col[ci],A*clamp01(sinf(a2)*1.8f));
        ktri(f,p(a,r0),p(a2,r0),p(a2,r1),k0,k1,k1);ktri(f,p(a,r0),p(a2,r1),p(a,r1),k0,k1,k0);}}}
}
static void skClouds(float t,float al,float az0,float el0,float size,int n){
  for(int i=0;i<n;i++){float az=az0+rnd(i+3)*TAU,el=el0+(rnd(i+9)-.5f)*.3f;KF f=kframe(az,el,(.07f+.07f*rnd(i+21))*size);
    float X,Y;if(!kproj(f.d,X,Y))continue;
    for(int pass=0;pass<3;pass++)for(int k=0;k<13;k++){int s=i*31+k;float x=(k/12.f-.5f)*3.4f+(rnd(s)-.5f)*.35f,hump=sinf((k+.5f)/13*3.14159f);
      float y=(pass==0?-.1f:pass==1?.1f:.3f)*hump+(rnd(s+2)-.5f)*.12f+.012f*sinf(t*.3f+k);float r=(.28f+.5f*hump*rnd(s+4))*(pass==2?.62f:pass==1?.85f:1);
      U c=pass==0?0x9CA8C0:pass==1?0xDCE4F0:0xFFFFFF;
      kdisc(f,{x+(pass==2?-.08f:0),y,0},r,r*.68f,kc(c,al*(pass==0?.55f:.6f)),kc(c,0),16);}}
}
static void skBirds(float t,float al,float az0,float el0,float size,int n){
  for(int i=0;i<n;i++){int row=(i+1)/2,sd=i&1?1:-1;float az=az0-row*.022f*size+.006f*sinf(t*.8f+i),el=el0+sd*row*.012f*size+.006f*sinf(t*1.3f+i*2)+(i/12)*.05f;
    KF f=kframe(az,el,.017f*size*(1+.2f*rnd(i)));float fl=sinf(t*7+i*.7f);
    U dk=0x20242E,md=0x3A4050;
    for(int w=-1;w<=1;w+=2){P root={0,.05f,0},el_={w*.55f,.3f*fl+.08f,0},tip={w*1.25f,.55f*fl-.05f,0},back={w*.45f,.3f*fl-.14f,0};
      ktri(f,root,el_,back,kc(md,al),kc(dk,al),kc(dk,al));ktri(f,el_,tip,back,kc(dk,al),kc(dk,al),kc(dk,al));ktri(f,root,back,{0,-.14f,0},kc(md,al),kc(dk,al),kc(md,al));
      for(int q=0;q<3;q++)kline(f,tip,tip+P{w*.14f,-.02f-.06f*q+.06f*fl,0},1,kc(dk,al),kc(dk,al*.3f));}
    kdisc(f,{.05f,0,0},.34f,.11f,kc(md,al),kc(dk,al),12);kdisc(f,{.38f,.05f,0},.1f,.09f,kc(md,al),kc(dk,al),10);
    ktri(f,{.46f,.08f,0},{.62f,.03f,0},{.46f,.01f,0},kc(0xF0A020,al),kc(0xF0A020,al),kc(0xF0A020,al));
    ktri(f,{-.25f,0,0},{-.65f,.11f,0},{-.65f,-.11f,0},kc(dk,al),kc(dk,al),kc(dk,al));}
}
static void skBalloon(float t,float al,float az0,float el0,float size,int n){
  static const float env_[13][2]={{.22f,-.78f},{.3f,-.68f},{.55f,-.45f},{.8f,-.15f},{.95f,.15f},{1,.45f},{.96f,.72f},{.84f,.96f},{.65f,1.15f},{.45f,1.27f},{.28f,1.33f},{.12f,1.37f},{0,1.38f}};
  static const U pal[6][2]={{0xE83838,0xFFE860},{0x2870E0,0xF0F4FF},{0x30B860,0xFF9828},{0xA040D0,0xFFD0F0},{0xFF7020,0x20C0C0},{0xF0C020,0xD03060}};
  for(int i=0;i<n;i++){float az=az0+i*.42f+(rnd(i)-.5f)*.2f,el=el0+(rnd(i+4)-.5f)*.16f+.012f*sinf(t*.5f+i*2);
    KF f=kframe(az,el,(.055f-.008f*(i%3))*size);const U*p=pal[i%6];
    mlathe({0,0,0},env_,13,32,t*.12f+i,[&](P nm,int j,int k){U c=p[(k/2)&1];if(j==5||j==6)c=p[1-((k/2)&1)];return kshade(nm,c,al);});
    for(int k=0;k<4;k++){float a=k*TAU/4+TAU/8+t*.12f;P top={sinf(a)*.22f,-.78f,cosf(a)*.22f},bot={sinf(a)*.17f,-1.12f,cosf(a)*.17f};mcyl(top,bot,.008f,.008f,0x403020,al,4);}
    static const float bk[5][2]={{.02f,-1.4f},{.19f,-1.38f},{.21f,-1.26f},{.23f,-1.13f},{.2f,-1.1f}};
    mlathe({0,0,0},bk,5,16,t*.12f,[&](P nm,int j,int k){return kshade(nm,((j+k)&1)?0xA06828:0x704018,al);});
    mflush(f);
    for(int k=0;k<4;k++)mball({sinf(k*1.57f)*.2f,-1.2f,cosf(k*1.57f)*.2f},.05f,.07f,.05f,0xC8B080,al,6,4);mflush(f);
    kBlend(true);float fl=.75f+.25f*sinf(t*23+i*5);ktri(f,{-.07f,-.95f,.2f},{.07f,-.95f,.2f},{0,-.95f+.33f*fl,.2f},kc(0xFF8020,al),kc(0xFF8020,al),kc(0xFFF080,0));
    kdisc(f,{0,-.8f,0},.35f,.35f,kc(0xFF9030,al*.3f*fl),kc(0xFF6000,0),14);kBlend(false);}
}
static void skBlimp(const KF&f,float t,float al){
  std::vector<P>p;std::vector<float>r;for(int i=0;i<=24;i++){float q=i/24.f;p.push_back({-1.5f+3*q,0,0});r.push_back(.52f*sqrtf(fmaxf(0,sinf(q*3.14159f)))*(.75f+.35f*q)+.015f);}
  mtube(p,r,0xD8DCE4,0x8890A4,al,16,4);
  for(int i=8;i<16;i++)mtube({p[i],p[i+1]},{r[i]*1.012f,r[i+1]*1.012f},0xD02838,0xD02838,al,16); // pita merah
  const P fins[4]={{0,1,0},{0,-1,0},{0,0,1},{0,0,-1}};
  for(auto&d:fins){P a={-.85f,d.y*.3f,d.z*.3f},b={-1.45f,d.y*.1f,d.z*.1f},c={-1.55f,d.y*.66f,d.z*.66f},e={-1.18f,d.y*.66f,d.z*.66f};mflat(a,b,c,0x2858B0,al);mflat(a,c,e,0x2858B0,al);}
  mtube({{-.35f,-.62f,0},{-.2f,-.63f,0},{.35f,-.63f,0},{.5f,-.6f,0}},{.03f,.12f,.13f,.04f},0x404858,0x282C38,al,10);
  for(int i=0;i<5;i++)mball({-.18f+i*.13f,-.6f,.125f},.04f,.035f,.02f,0xFFE890,al,8,5);
  P hub={-.42f,-.62f,.05f};for(int b=0;b<3;b++){float a=t*19+b*TAU/3;mflat(hub,hub+P{0,cosf(a)*.19f,sinf(a)*.19f},hub+P{.03f,cosf(a+.25f)*.18f,sinf(a+.25f)*.18f},0x505868,al*.85f);}
  mflush(f);
  P prev={-1.55f,0,0};DWORD ks=kc(0x505050,al);kline(f,prev,{-1.9f,0,0},1,ks,ks);
  for(int i=0;i<20;i++){float x0=-1.9f-i*.09f,x1=x0-.09f,w0=.055f*sinf(i*.55f-t*7)*(i/20.f),w1=.055f*sinf((i+1)*.55f-t*7)*((i+1)/20.f);U c=(i/3)&1?0xFFFFFF:0xE03040;
    DWORD k=kc(c,al);ktri(f,{x0,w0+.14f,0},{x1,w1+.14f,0},{x1,w1-.14f,0},k,k,k);ktri(f,{x0,w0+.14f,0},{x1,w1-.14f,0},{x0,w0-.14f,0},k,k,k);}
}
static void skJet(const KF&f,float t,float al){
  for(int e=-1;e<=1;e+=2){P pa={-.55f,-.12f,e*.42f};for(int i=1;i<=34;i++){float q=i/34.f;P p={-.55f-q*9,-.12f+.05f*vn(q*30-t*9,e*3.f,0)*q,e*(.42f+q*.12f)};
      kline(f,pa,p,2+q*11,kc(0xFFFFFF,al*.65f*(1-q)),kc(0xFFFFFF,al*.65f*(1-q-1/34.f)));pa=p;}}
  std::vector<P>p={{-1,.04f,0},{-.75f,.02f,0},{-.3f,0,0},{.4f,0,0},{.75f,0,0},{.95f,-.02f,0},{1.05f,-.04f,0}};
  mtube(p,{.02f,.07f,.13f,.135f,.12f,.07f,.01f},0xF0F4FA,0xA8B0C0,al,12);
  for(int s=-1;s<=1;s+=2){float z=(float)s;
    mflat({.25f,-.05f,z*.1f},{-.25f,-.05f,z*.1f},{-.45f,.06f,z*1.05f},0xD0D8E4,al);mflat({.25f,-.05f,z*.1f},{-.45f,.06f,z*1.05f},{-.27f,.06f,z*1.05f},0xD0D8E4,al);
    mflat({-.7f,.02f,z*.05f},{-.95f,.02f,z*.05f},{-1.08f,.07f,z*.42f},0xC0C8D8,al);mflat({-.7f,.02f,z*.05f},{-1.08f,.07f,z*.42f},{-.94f,.07f,z*.42f},0xC0C8D8,al);
    mtube({{-.17f,-.13f,z*.42f},{.02f,-.13f,z*.42f},{.18f,-.13f,z*.42f}},{.045f,.075f,.065f},0x606878,0x404858,al,10);}
  mflat({-.7f,.08f,0},{-1,.06f,0},{-1.12f,.55f,0},0xE03848,al);mflat({-.7f,.08f,0},{-1.12f,.55f,0},{-.95f,.55f,0},0xE03848,al);
  for(int i=0;i<9;i++)mball({-.35f+i*.11f,.045f,.128f},.022f,.022f,.01f,0x204878,al,6,4);
  mball({.82f,.055f,.06f},.09f,.045f,.06f,0x182840,al,8,6);mflush(f);
  if(frac_(t*1.3f)<.12f){kBlend(true);kdisc(f,{0,-.2f,0},.25f,.25f,kc(0xFF4040,al),kc(0xFF0000,0),12);kdisc(f,{-.4f,.07f,1},.15f,.15f,kc(0xFFFFFF,al),kc(0xFFFFFF,0),10);kBlend(false);}
}
static void skUfo(float t,float al,float az0,float el0,float size,int n){
  static const float hull[8][2]={{.05f,-.3f},{.45f,-.26f},{.95f,-.12f},{1.35f,0},{1.05f,.1f},{.65f,.22f},{.48f,.27f},{.4f,.28f}};
  static const float dome[6][2]={{.45f,.25f},{.43f,.4f},{.36f,.52f},{.25f,.61f},{.12f,.66f},{0,.67f}};
  for(int i=0;i<n;i++){float ph=t*(.4f+.13f*i)+i*2.7f,az=az0+i*.5f+.13f*sinf(ph)+.05f*sinf(ph*2.7f),el=el0+.05f*sinf(ph*1.7f)+i*.04f;
    KF f=kframe(az,el,.052f*size);
    auto tiltp=[&](P p){return spinAt(spinAt(p,{0,0,0},{1,0,0},-.22f),{0,0,0},{0,0,1},.14f*cosf(ph));};
    bool beam=frac_(t*.11f+i*.37f)<.45f;
    if(beam){kBlend(true);for(int k=0;k<18;k++){float a=k*TAU/18,b=(k+1)*TAU/18;ktri(f,{0,-.25f,0},{sinf(a)*1.1f,-3.2f,cosf(a)*.3f},{sinf(b)*1.1f,-3.2f,cosf(b)*.3f},kc(0x90FFD0,al*.22f),kc(0x30FF90,0),kc(0x30FF90,0));}
      for(int k=0;k<4;k++){float u=frac_(t*.7f+k*.25f),y=-3+2.7f*u,r=.95f*(1-u)+.2f;P prev={r,y,0};for(int j=1;j<=24;j++){float a=j*TAU/24;P q={cosf(a)*r,y+sinf(a)*r*.2f,0};kline(f,prev,q,1.5f,kc(0xA0FFE0,al*.5f*u),kc(0xA0FFE0,al*.5f*u));prev=q;}}kBlend(false);}
    mlathe({0,0,0},hull,8,36,t*1.4f,[&](P nm,int j,int k){return kshade(nm,j==3?0x586480:(k%6==0?0x8C98B0:0xC0CADC),al,.3f);});
    mball({0,.33f,0},.12f,.17f,.12f,0x60E060,al,10,7);mball({-.045f,.36f,.11f},.035f,.05f,.02f,0x101010,al,6,4);mball({.045f,.36f,.11f},.035f,.05f,.02f,0x101010,al,6,4);
    mlathe({0,0,0},dome,6,24,0,[&](P nm,int,int){return kshade(nm,0x80E8FF,al*.45f);});
    for(auto&x:km){x.a=tiltp(x.a);x.b=tiltp(x.b);x.c=tiltp(x.c);x.z=x.a.z+x.b.z+x.c.z;}
    mflush(f);
    kBlend(true);for(int k=0;k<12;k++){float a=k*TAU/12+t*1.4f;P p=tiltp({sinf(a)*1.2f,-.02f,cosf(a)*1.2f});if(p.z<0)continue;
      U c=((k+(int)(t*6))%3)==0?0xFF4060:((k+(int)(t*6))%3)==1?0xFFE040:0x40FF90;kdisc(f,p,.17f,.17f,kc(c,al*.7f),kc(c,0),10);kdisc(f,p,.055f,.055f,kc(0xFFFFFF,al),kc(c,al),8);}
    kBlend(false);}
}
static void skDragon(float t,float al,float az0,float el0,float size){
  KF f=kframe(az0,el0+.02f*sinf(t*.8f),.085f*size);
  auto body=[&](float q){float x=1.6f-q*5.2f;return P{x,.55f*sinf(x*1.7f+t*2.2f)*(.25f+q*.75f),.4f*cosf(x*1.4f+t*2.2f)};};
  std::vector<P>p;std::vector<float>r;const int N=54;for(int i=N;i>=0;i--){float q=i/(float)N;p.push_back(body(q));r.push_back(.24f*(1-q*q*.92f)*(.75f+.25f*clamp01(q*8)));}
  mtube(p,r,0xD82828,0xFFD860,al,12,2);
  for(int i=2;i<N-2;i+=2){float q=i/(float)N,rr=.24f*(1-q*q*.92f);P c=body(q),a=body(q-.022f),b=body(q+.022f);
    mflat(a+P{0,rr*.85f,0},b+P{0,rr*.85f,0},c+P{-.12f,rr*2.1f,0},0xFFB020,al);}
  static const float legq[3]={.12f,.42f,.68f};
  for(int k=0;k<3;k++)for(int s=-1;s<=1;s+=2){P h=body(legq[k])+P{0,-.12f,s*.18f},kn=h+P{-.12f+.08f*sinf(t*3+k+s),-.28f,s*.1f},ft=kn+P{.2f,-.14f,0};
    mcyl(h,kn,.06f,.045f,0xC02020,al);mcyl(kn,ft,.045f,.03f,0xC02020,al);for(int c=-1;c<=1;c++)mcyl(ft,ft+P{.13f,c*.06f-.05f,0},.018f,.003f,0xFFF0C0,al,4);}
  P hd=body(0),fw=unit(hd-body(.04f),P{1,0,0}),up={-fw.y,fw.x,0};auto H_=[&](float x,float y,float z){return hd+fw*x+up*y+P{0,0,z};};
  float jaw=.12f+.08f*sinf(t*2);
  mtube({H_(-.05f,.02f,0),H_(.22f,.08f,0),H_(.45f,.05f,0),H_(.68f,.03f,0)},{.24f,.26f,.16f,.09f},0xE83030,0xFFD860,al,14);
  mtube({H_(.05f,-.14f,0),H_(.34f,-.15f-jaw*.6f,0),H_(.6f,-.14f-jaw,0)},{.13f,.09f,.045f},0xC82828,0xFFD860,al,10);
  for(int s=-1;s<=1;s+=2){float z=(float)s;
    mtube({H_(.12f,.24f,z*.13f),H_(-.14f,.46f,z*.22f),H_(-.46f,.56f,z*.27f)},{.06f,.04f,.006f},0xF8E8B0,0xD8C080,al,8);
    mcyl(H_(-.14f,.46f,z*.22f),H_(-.14f,.7f,z*.3f),.03f,.004f,0xF8E8B0,al,6);
    mball(H_(.34f,.17f,z*.19f),.062f,.055f,.04f,0xFFF060,al,10,7);mball(H_(.36f,.17f,z*.235f),.018f,.04f,.015f,0x100000,al,6,4);
    for(int k=0;k<4;k++)mcyl(H_(.34f+k*.085f,-.06f,z*.09f),H_(.35f+k*.085f,-.15f,z*.085f),.018f,.002f,0xFFFFFF,al,4);
    for(int k=0;k<6;k++){float wv=.07f*sinf(t*6+k);mflat(H_(-.02f,.18f-k*.07f,z*.2f),H_(-.02f,.11f-k*.07f,z*.2f),H_(-.55f,.2f-k*.09f+wv,z*.3f),0xFFA018,al);}}
  mflush(f);
  for(int s=-1;s<=1;s+=2){P prev=H_(.66f,.06f,s*.06f);for(int i=1;i<=18;i++){float q=i/18.f;P w=H_(.66f-q*1.3f,.06f+.3f*sinf(q*3)+.14f*sinf(t*4-q*7+s)*q,s*(.06f+q*.45f));
      kline(f,prev,w,3*(1-q)+.7f,kc(0xFFD040,al),kc(0xFFD040,al));prev=w;}}
  P pearl=H_(1.15f,.05f+.05f*sinf(t*3),0);kBlend(true);kdisc(f,pearl,.34f,.34f,kc(0xFFF0A0,al*.6f),kc(0xFF8000,0),20);kBlend(false);
  mball(pearl,.11f,.11f,.11f,0xFFF4D0,al,14,9);mflush(f);
}
static void skWhale(float t,float al,float az0,float el0,float size,int n){
  for(int w=0;w<n;w++){float ph=t+w*3.1f;KF f=kframe(az0-w*.34f,el0+w*.07f+.016f*sinf(ph*.6f),.095f*size*(w?.55f:1));
    auto sw=[&](float x){float q=clamp01((.4f-x)/2.2f);return .32f*q*q*sinf(ph*1.6f-q*2.4f);};
    static const float xs[11]={-1.7f,-1.4f,-1.05f,-.6f,-.1f,.4f,.8f,1.1f,1.35f,1.5f,1.57f};static const float rs[11]={.05f,.1f,.22f,.42f,.55f,.55f,.5f,.42f,.3f,.17f,.02f};
    std::vector<P>p;std::vector<float>r;for(int i=0;i<11;i++){p.push_back({xs[i],sw(xs[i]),0});r.push_back(rs[i]);}
    mtube(p,r,0x3868A8,0xD8E8F8,al,20);
    float ty=sw(-1.7f),tl=.08f*sinf(ph*1.6f-3);
    for(int s=-1;s<=1;s+=2){float z=(float)s;mflat({-1.66f,ty,0},{-2.12f,ty+tl+.05f,z*.62f},{-1.98f,ty+tl,z*.12f},0x2C5890,al);mflat({-1.66f,ty,0},{-1.85f,ty+tl*.6f,z*.45f},{-2.12f,ty+tl+.05f,z*.62f},0x3868A8,al);
      float fl=.24f*sinf(ph*1.6f+.8f);mflat({.55f,-.3f,z*.4f},{.15f,-.34f,z*.45f},{-.18f,-.72f+fl,z*.95f},0x2C5890,al);mflat({.55f,-.3f,z*.4f},{-.18f,-.72f+fl,z*.95f},{.14f,-.66f+fl,z*.9f},0x4878B8,al);}
    mball({1.02f,-.02f,.42f},.06f,.055f,.03f,0x101828,al,10,7);mball({1.035f,.0f,.452f},.018f,.018f,.01f,0xFFFFFF,al,6,4);
    mflush(f);
    {P pv={1.5f,-.08f,.24f};for(int i=1;i<=12;i++){float x=1.5f-i*.085f;P q={x,-.08f-.11f*sinf(i/12.f*2.4f)+sw(x),.25f+.2f*sinf(i/12.f*2.6f)};kline(f,pv,q,2.4f,kc(0x14284A,al),kc(0x14284A,al));pv=q;}}
    for(int i=0;i<14;i++){float x=.55f+rnd(i)*.75f,y=.16f+rnd(i+1)*.2f;kdisc(f,{x,y,.5f},.018f,.014f,kc(0xC8DCEC,al*.8f),kc(0x90A8C0,al*.2f),7);}
    for(int i=0;i<9;i++){float x=.2f+i*.14f;kline(f,{x-.4f,-.46f+i*.006f,.3f},{x,-.4f+i*.012f,.34f},1,kc(0x7090B8,al*.6f),kc(0x7090B8,al*.6f));}
    kBlend(true);
    for(int i=0;i<70;i++){float u=frac_(rnd(i)+ph*(.35f+rnd(i+1)*.25f));P q={.75f+(rnd(i+2)-.5f)*1.1f*u,.52f+1.6f*u-1.1f*u*u,(rnd(i+3)-.5f)*.4f};
      kdisc(f,q,.035f*(1-u*.6f),.035f*(1-u*.6f),kc(0xC0F0FF,al*(1-u)),kc(0x60C0FF,0),6);}
    for(int i=0;i<30;i++){float u=frac_(rnd(i+80)+ph*.12f);P q={-1.7f-u*2.5f,(rnd(i+81)-.5f)*1.1f,0};float s=.03f*sinf(u*3.14159f);
      kdisc(f,q,s,s,kc(0xE0F8FF,al),kc(0x60A0FF,0),6);}
    kBlend(false);}
}
static void skKites(float t,float al,float az0,float el0,float size,int n){
  static const U pal[5][2]={{0xF03030,0xFFFFFF},{0x2080F0,0xFFE020},{0x20C060,0x105030},{0xFF8020,0x7020A0},{0xE830A0,0x40E0E0}};
  for(int i=0;i<n;i++){float az=az0+(i-(n-1)*.5f)*.17f+.035f*sinf(t*.7f+i*2),el=el0+(rnd(i)-.5f)*.18f+.022f*sinf(t*1.1f+i);
    KF f=kframe(az,el,.033f*size*(.8f+.4f*rnd(i+3)));float roll=.22f*sinf(t*1.6f+i*1.9f);const U*c=pal[i%5];
    auto R=[&](float x,float y){return P{x*cosf(roll)-y*sinf(roll),x*sinf(roll)+y*cosf(roll),0};};
    P top=R(0,1),lf=R(-.75f,.25f),rt=R(.75f,.25f),bt=R(0,-1),mid=R(0,.25f);
    ktri(f,top,lf,mid,kc(c[0],al),kc(c[0],al),kc(mixU(c[0],0xFFFFFF,.35f),al));ktri(f,top,rt,mid,kc(c[1],al),kc(c[1],al),kc(mixU(c[1],0xFFFFFF,.35f),al));
    ktri(f,bt,lf,mid,kc(c[1],al),kc(c[1],al),kc(c[1],al));ktri(f,bt,rt,mid,kc(c[0],al),kc(c[0],al),kc(c[0],al));
    DWORD st=kc(0x503018,al);kline(f,top,bt,1.5f,st,st);P prev=lf;for(int k=1;k<=10;k++){float x=-.75f+1.5f*k/10.f;P q=R(x,.25f+.3f*sinf(k/10.f*3.14159f));kline(f,prev,q,1.3f,st,st);prev=q;}
    for(int tail=-1;tail<=1;tail++){P pv=bt;for(int k=1;k<=18;k++){float q=k/18.f;P p=bt+P{.32f*sinf(q*8-t*6+tail+i)*q+tail*.25f*q-q*.5f,-q*(tail?1.3f:2.3f),0};
        kline(f,pv,p,tail?2.f:3.f,kc(c[(k/3)&1],al),kc(c[(k/3)&1],al*(1-q*.4f)));pv=p;}}
    P pv=mid;for(int k=1;k<=16;k++){float q=k/16.f;P p=mid+P{-2.4f*q,-7*q+1.6f*q*q*q*.5f-sinf(q*3.14159f)*.8f,0};kline(f,pv,p,.8f,kc(0xE0E0E0,al*.55f*(1-q)),kc(0xE0E0E0,al*.55f*(1-q)));pv=p;}}
}
static void skLantern(float t,float al,float az0,float el0,float size,int n){
  static const float lp[7][2]={{.42f,-.75f},{.62f,-.5f},{.76f,-.1f},{.78f,.25f},{.68f,.55f},{.45f,.75f},{.02f,.85f}};
  for(int i=0;i<n;i++){float u=frac_(rnd(i)+t*(.008f+.006f*rnd(i+1))),az=az0+(rnd(i+2)-.5f)*2.8f+.04f*sinf(t*.4f+i),el=el0+(u-.5f)*.75f;
    float fade=al*clamp01(sinf(u*3.14159f)*3);KF f=kframe(az,el,(.012f+.012f*rnd(i+3))*size);float X,Y;if(!kproj(f.d,X,Y))continue;
    float fl=.85f+.15f*sinf(t*9+i*3);
    kBlend(true);kdisc(f,{0,0,0},2.6f,2.6f,kc(0xFF9030,fade*.3f*fl),kc(0xFF4000,0),18);kBlend(false);
    mlathe({0,0,0},lp,7,14,i+t*.2f,[&](P,int j,int k){U c=mixU(0xFFF0A0,0xF04818,j/6.f);if(k&1)c=mixU(c,0x801000,.14f);return kc(c,fade*.95f);});
    static const float lb[2][2]={{.45f,-.82f},{.43f,-.73f}};mlathe({0,0,0},lb,2,14,0,[&](P nm,int,int){return kshade(nm,0x702010,fade);});mflush(f);
    kBlend(true);kdisc(f,{0,-.6f,0},.22f,.34f*fl,kc(0xFFFFE0,fade),kc(0xFFA020,0),12);kBlend(false);}
}
static void skFirework(float t,float al,float az0,float el0,float size,int n){
  static const U pal[6]={0xFF4060,0xFFD040,0x40FF80,0x40C0FF,0xC060FF,0xFF80E0};
  kBlend(true);
  for(int i=0;i<n;i++){float p=t*.36f+i*(1.f/n),u=frac_(p)*2.8f;int cyc=(int)floorf(p)*7+i*3;
    float az=az0+(rnd(cyc)-.5f)*1.2f,el=el0+(rnd(cyc+1)-.5f)*.25f;KF f=kframe(az,el,(.09f+.05f*rnd(cyc+2))*size);U c=pal[cyc%6],c2=pal[(cyc+2)%6];
    if(u<.6f){float q=ease(u/.6f);P m={.15f*sinf(u*20)*(1-q),-3.5f*(1-q),0};kline(f,m-P{0,.9f*(1-q)+.1f,0},m,2.5f,kc(0xFF8020,0),kc(0xFFF0B0,al));continue;}
    float v=u-.6f,fade=1-clamp01(v/1.7f),e=ease(v/1.1f);if(fade<=0)continue;
    if(v<.2f)kdisc(f,{0,0,0},1.4f,1.4f,kc(c,al*(1-v*5)),kc(c,0),20);
    for(int k=0;k<90;k++){float a=rnd(k+cyc)*TAU,z=rnd(k+cyc+200)*2-1,r=sqrtf(1-z*z),sp=(k%3==0?.6f:1.25f);
      P d={cosf(a)*r*sp,sinf(a)*r*sp,0};auto at_=[&](float e_,float v_){return d*(e_*1.5f)-P{0,v_*v_*.38f,0};};
      P q=at_(e,v),q0=at_(ease((v-.13f)/1.1f),fmaxf(0,v-.13f));float tw=(v>.8f&&sinf(t*40+k)<0)?.25f:1;
      U cc=k%3==0?c2:c;kline(f,q0,q,3.8f*fade+.8f,kc(cc,0),kc(cc,al*fade*tw));
      if(k%3==1)kdisc(f,q,.035f,.035f,kc(0xFFFFFF,al*fade*tw),kc(cc,0),6);}}
  kBlend(false);
}
static void skIsland(float t,float al,float az0,float el0,float size,int n){
  static const float rock[8][2]={{.03f,-1.45f},{.2f,-1.1f},{.34f,-.95f},{.55f,-.62f},{.8f,-.42f},{.92f,-.18f},{1.05f,-.02f},{1,.06f}};
  static const float grass[4][2]={{1.04f,.02f},{1.07f,.12f},{.7f,.2f},{.02f,.24f}};
  static const float crown[4][2]={{.19f,0},{.13f,.14f},{.09f,.19f},{0,.4f}};
  for(int i=0;i<n;i++){float az=az0+i*.55f+(rnd(i+2)-.5f)*.2f,el=el0+(i%2)*.09f+.01f*sinf(t*.6f+i*2);
    KF f=kframe(az,el,(.09f-.02f*(i%3))*size);
    mlathe({0,0,0},rock,8,20,i*1.7f,[&](P nm,int j,int k){U c=((j*7+k*3)%5<2)?0x6C5848:0x8C7460;if(j>5)c=0x5A4030;return kshade(nm,c,al);});
    mlathe({0,0,0},grass,4,28,0,[&](P nm,int j,int k){return kshade(nm,(k+j)%4?0x58B038:0x74C840,al);});
    for(int k=0;k<7;k++){float a=rnd(i*9+k)*TAU,r=.25f+.6f*rnd(i*9+k+1);P b={sinf(a)*r,.17f,cosf(a)*r*.8f};float s=.8f+.7f*rnd(k+i);
      mcyl(b,b+P{0,.2f*s,0},.03f*s,.022f*s,0x70482C,al,6);
      for(int l=0;l<2;l++)mlathe(b+P{0,(.14f+.15f*l)*s,0},crown,4,9,(float)k,[&](P nm,int,int){return kshade(nm,l?0x3C9840:0x2C7834,al);});}
    static const float wall[2][2]={{.17f,0},{.17f,.24f}},roof[2][2]={{.25f,0},{0,.22f}};
    mlathe({-.1f,.22f,.12f},wall,2,4,TAU/8,[&](P nm,int,int){return kshade(nm,0xE8D8B8,al);});
    mlathe({-.1f,.46f,.12f},roof,2,4,TAU/8,[&](P nm,int,int){return kshade(nm,0xC04030,al);});
    mball({-.1f,.3f,.245f},.035f,.06f,.01f,0x503020,al,6,4);
    mflush(f);
    for(int k=0;k<6;k++){float u=frac_(t*.3f+k/6.f);P a={.6f+.035f*(k-2.5f),.1f,.8f};kline(f,a,a+P{.04f*sinf(t*2+k)*.3f,-2.1f,0},4,kc(0xB0E0FF,al*.45f),kc(0xB0E0FF,0));
      P q=a+P{(rnd(k)-.5f)*.1f,-2*u,0};kline(f,q,q-P{0,.18f,0},1.6f,kc(0xFFFFFF,al*(1-u)),kc(0xFFFFFF,0));}
    for(int k=0;k<16;k++){float u=frac_(rnd(k+i)+t*.09f);P q={sinf(k*2.3f+t*.3f)*1.2f,-1.6f+u*.9f,0};float s=.025f*sinf(u*3.14159f);
      kdisc(f,q,s,s,kc(0xA0FFE0,al),kc(0x20C0A0,0),6);}}
}
static void skBlackhole(const KF&f,float t,float al){
  auto ringAt=[&](float a,float r){return spinAt(P{cosf(a)*r,sinf(a)*r*.24f,0},{0,0,0},{0,0,1},-.22f);};
  auto disk=[&](float from,float to){kBlend(true);for(int b=0;b<8;b++){float r0=1.1f+b*.22f,r1=r0+.26f;U c=mixU(0xFFF4D0,0xFF3810,b/6.f);
      for(int i=0;i<60;i++){float a=from+(to-from)*i/60,a2=from+(to-from)*(i+1)/60.f;
        float w=vn(cosf(a-t*(1.6f-b*.13f))*3+b,sinf(a-t*(1.6f-b*.13f))*3,b*2.f),w2=vn(cosf(a2-t*(1.6f-b*.13f))*3+b,sinf(a2-t*(1.6f-b*.13f))*3,b*2.f);
        float fd=al*(1-b/9.f);DWORD k0=kc(c,fd*(.25f+w)),k1=kc(c,fd*(.25f+w2)),e=kc(c,0);
        ktri(f,ringAt(a,r0),ringAt(a2,r0),ringAt(a2,r1),k0,k1,e);ktri(f,ringAt(a,r0),ringAt(a2,r1),ringAt(a,r1),k0,e,e);}}kBlend(false);};
  kBlend(true);kdisc(f,{0,0,0},3.2f,2.2f,kc(0xFF6020,al*.16f),kc(0x400080,0),36);
  for(int i=0;i<64;i++){float a=i*TAU/64,b=(i+1)*TAU/64;float w=al*(.6f+.4f*sinf(a*3-t*3));
    P i0={cosf(a),sinf(a),0},i1={cosf(b),sinf(b),0};ktri(f,i0*.98f,i1*.98f,i1*1.55f,kc(0xFFD090,w),kc(0xFFD090,w),kc(0xFF4000,0));ktri(f,i0*.98f,i1*1.55f,i0*1.55f,kc(0xFFD090,w),kc(0xFF4000,0),kc(0xFF4000,0));}
  kBlend(false);disk(0,3.14159f);
  kdisc(f,{0,0,0},1,1,kc(0x000000,al),kc(0x000000,al),48);
  disk(3.14159f,TAU);
}
static void skSatellite(const KF&f,float t,float al){
  float yaw=t*.35f;auto R=[&](P p){return spinAt(spinAt(p,{0,0,0},{0,1,0},yaw),{0,0,0},{1,0,0},.45f);};
  mcyl({0,-.35f,0},{0,.35f,0},.24f,.24f,0xD8B040,al,8);mcyl({0,.35f,0},{0,.45f,0},.2f,.14f,0xC0C8D8,al,8);
  mcyl({-.55f,0,0},{.55f,0,0},.03f,.03f,0xA0A8B8,al,6);
  for(int s=-1;s<=1;s+=2)for(int c=0;c<4;c++)for(int row=0;row<2;row++){float x0=s*(.55f+c*.34f),x1=x0+s*.31f,y0=row?.015f:-.3f,y1=y0+.285f;
    DWORD a=kc(0x102868,al),b=kc(mixU(0x2858C0,0xC0E8FF,clamp01(sinf(t*.9f+c*.5f)*3-2)),al);mtri({x0,y0,0},{x1,y0,0},{x1,y1,0},a,a,b);mtri({x0,y0,0},{x1,y1,0},{x0,y1,0},a,b,b);}
  static const float dish[4][2]={{.02f,0},{.16f,.03f},{.27f,.1f},{.32f,.17f}};
  mlathe({0,-.66f,0},dish,4,18,0,[&](P nm,int,int){return kshade(nm,0xE8ECF4,al);});mcyl({0,-.66f,0},{0,-.35f,0},.025f,.025f,0x808898,al,6);
  mcyl({0,.45f,0},{.05f,.78f,0},.012f,.008f,0xB0B8C8,al,5);
  for(auto&x:km){x.a=R(x.a);x.b=R(x.b);x.c=R(x.c);x.z=x.a.z+x.b.z+x.c.z;}
  mflush(f);
  if(frac_(t)<.15f){kBlend(true);kdisc(f,R({.05f,.8f,0}),.16f,.16f,kc(0xFF5050,al),kc(0xFF0000,0),12);kBlend(false);}
}

// ---- susun semua aset (dari yang paling jauh)
static float skyGameHour(){return *(BYTE*)0xB70153+*(BYTE*)0xB70152/60.f;}
// posisi aset saat ini (derajat)
static void skyWhere(int i,float&az,float&el){
  const SkyItem&s=sky.it[i];az=s.az+skyPh[i]*SKY_DRIFT[i];el=s.el;
  if((i==SK_SUN&&sky.sunClock)||(i==SK_MOON&&sky.moonClock)){float h=skyGameHour()+(i==SK_MOON?12:0);h=fmodf(h,24);
    az=90+(h-6)*15;el=sinf((h-6)/12*3.14159f)*65;}
}
static void skyBuild(const float*m,float W,float H,float X,float Y,float dt){
  kM=m;kW=W;kH=H;kX=X;kY=Y;kv.clear();kb.clear();km.clear();kBlend(false);
  for(int i=0;i<NSKY;i++)skyPh[i]+=dt*sky.it[i].speed;
  static const int order[NSKY]={SK_STARS,SK_GALAXY,SK_AURORA,SK_BLACKHOLE,SK_SUN,SK_MOON,SK_SATURN,SK_EARTH,SK_COMET,SK_SHOOT,SK_SATELLITE,SK_RAINBOW,
    SK_CLOUDS,SK_FIREWORK,SK_JET,SK_WHALE,SK_ISLAND,SK_DRAGON,SK_UFO,SK_BLIMP,SK_BALLOON,SK_LANTERN,SK_KITES,SK_BIRDS};
  static const float BASE[NSKY]={.07f,.075f,.08f,.085f,.1f,0,0,.075f,0,0,0,0,0,.075f,.055f,0,0,0,0,0,0,0,.07f,.05f}; // besar sudut dasar
  for(int i:order){const SkyItem&s=sky.it[i];if(!s.on)continue;
    float azd,eld;skyWhere(i,azd,eld);float az=fmodf(azd,360)*D2R,el=eld*D2R,t=skyPh[i],al=s.alpha;
    if((i==SK_SUN||i==SK_MOON)&&eld<-6)continue;
    KF f=kframe(az,el,BASE[i]*s.size);
    switch(i){
      case SK_SUN:skSun(f,t,al,W,H);break;case SK_MOON:skMoon(f,t,al,s.extra);break;case SK_SATURN:skSaturn(f,t,al);break;
      case SK_EARTH:skEarth(f,t,al);break;case SK_GALAXY:skGalaxy(f,t,al);break;case SK_STARS:skStars(t,al,s.size,s.count,H);break;
      case SK_SHOOT:skShoot(t,al,s.size,s.count,s.el);break;case SK_COMET:skComet(f,t,al);break;case SK_AURORA:skAurora(t,al,az,el,s.size,s.count);break;
      case SK_RAINBOW:skRainbow(t,al,az,el,s.size);break;case SK_CLOUDS:skClouds(t,al,az,el,s.size,s.count);break;
      case SK_BIRDS:skBirds(t,al,az,el,s.size,s.count);break;case SK_BALLOON:skBalloon(t,al,az,el,s.size,s.count);break;
      case SK_BLIMP:skBlimp(f,t,al);break;case SK_JET:skJet(f,t,al);break;case SK_UFO:skUfo(t,al,az,el,s.size,s.count);break;
      case SK_DRAGON:skDragon(t,al,az,el,s.size);break;case SK_WHALE:skWhale(t,al,az,el,s.size,s.count);break;
      case SK_KITES:skKites(t,al,az,el,s.size,s.count);break;case SK_LANTERN:skLantern(t,al,az,el,s.size,s.count);break;
      case SK_FIREWORK:skFirework(t,al,az,el,s.size,s.count);break;case SK_ISLAND:skIsland(t,al,az,el,s.size,s.count);break;
      case SK_BLACKHOLE:skBlackhole(f,t,al);break;case SK_SATELLITE:skSatellite(f,t,al);break;}
    kBlend(false);}
}
// arah tengah layar -> az/el (untuk tombol "taruh di arah kamera")
static bool skyCameraDir(float&azd,float&eld){
  const float*m=(const float*)0xB6FA2C;
  float a=m[0],b=m[4],c=m[8],e=m[1],f=m[5],g=m[9],h=m[2],i=m[6],j=m[10];
  float det=a*(f*j-g*i)-b*(e*j-g*h)+c*(e*i-f*h);if(fabsf(det)<1e-6f)return false;
  // selesaikan M*d = (0.5, 0.5, 1)
  float x=(.5f*(f*j-g*i)+.5f*(c*i-b*j)+(b*g-c*f))/det,y=(.5f*(g*h-e*j)+.5f*(a*j-c*h)+(c*e-a*g))/det,z=(.5f*(e*i-f*h)+.5f*(b*h-a*i)+(a*f-b*e))/det;
  azd=atan2f(x,y)/D2R;if(azd<0)azd+=360;eld=atan2f(z,sqrtf(x*x+y*y))/D2R;return true;
}
static void skyExtras(IDirect3DDevice9*d){
  if(!sky.master)return;bool any=false;for(auto&s:sky.it)any|=s.on!=0;if(!any)return;
  static DWORD last;DWORD now=GetTickCount();float dt=(now-last)/1000.f;last=now;if(!(dt>=0&&dt<.1f))dt=1/60.f;
  // render kedua di frame yang sama (cermin dll.) tidak memajukan waktu karena dt = 0
  D3DVIEWPORT9 vp;d->GetViewport(&vp);
  skyBuild((const float*)0xB6FA2C,(float)vp.Width,(float)vp.Height,(float)vp.X,(float)vp.Y,dt);
  if(kv.size()<3)return;
  IDirect3DStateBlock9*sb;if(FAILED(d->CreateStateBlock(D3DSBT_ALL,&sb)))return;
  d->SetVertexShader(0);d->SetPixelShader(0);d->SetTexture(0,0);d->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
  const D3DRENDERSTATETYPE off[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_LIGHTING,D3DRS_FOGENABLE,D3DRS_ALPHATESTENABLE,D3DRS_STENCILENABLE,D3DRS_SCISSORTESTENABLE};
  for(auto s:off)d->SetRenderState(s,0);
  d->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);d->SetRenderState(D3DRS_COLORWRITEENABLE,15);d->SetRenderState(D3DRS_SHADEMODE,D3DSHADE_GOURAUD);
  d->SetRenderState(D3DRS_ALPHABLENDENABLE,1);d->SetRenderState(D3DRS_BLENDOP,D3DBLENDOP_ADD);d->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
  d->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
  d->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);d->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
  d->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
  for(size_t k=0;k<kb.size();k++){int a=kb[k].start,b=k+1<kb.size()?kb[k+1].start:(int)kv.size();
    d->SetRenderState(D3DRS_DESTBLEND,kb[k].add?D3DBLEND_ONE:D3DBLEND_INVSRCALPHA);
    for(int p=a;p<b;p+=30000){int n=b-p<30000?b-p:30000;d->DrawPrimitiveUP(D3DPT_TRIANGLELIST,n/3,&kv[p],sizeof(KV));}}
  sb->Apply();sb->Release();
}
