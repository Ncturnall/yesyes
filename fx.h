// Pembuat script: Tristan (Nocturnall)
#include <vector>
#include <memory>
#include <algorithm>
#include <stdint.h>
// ===== renderer 3D sederhana di atas ImDrawList + 8 efek =====
struct P{float x,y,z;};
static P operator+(P a,P b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
static P operator-(P a,P b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
static P operator*(P a,float s){return {a.x*s,a.y*s,a.z*s};}
static P lerp(P a,P b,float t){return a+(b-a)*t;}
struct Cam{const float*m;float ox,oy,w,h;};
static Cam cam; static ImDrawList*dl; static P org; static float scl=1,px=1,hueT=0;
static IDirect3DDevice9*gDev;
typedef ImVec2 V2; typedef unsigned U;
#define TAU 6.2831853f
static bool gFig=true,gGround=true,gPart=true; // opsi tampilan
static float gW=1,gR=1,wThick=2;static int wDense=2; // tebal, sebaran, kepadatan efek senjata
static float clamp01(float v){return v<0?0:v>1?1:v;}
static float ease(float v){v=clamp01(v);return 1-(1-v)*(1-v)*(1-v);}
static float rnd(int i){float s=sinf(i*12.9898f)*43758.5453f;return s-floorf(s);}

static int colorMode=0; static float custom[3]={.2f,1,.5f};
static ImU32 C(U rgb,float a){
  float r=((rgb>>16)&255)/255.f,g=((rgb>>8)&255)/255.f,b=(rgb&255)/255.f;
  if(colorMode){float h,s,v;ImGui::ColorConvertRGBtoHSV(r,g,b,h,s,v);
    if(colorMode==1){float ch,cs,cv;ImGui::ColorConvertRGBtoHSV(custom[0],custom[1],custom[2],ch,cs,cv);h=ch;s*=clamp01(cs*1.3f);v*=.35f+.65f*cv;}
    else h=fmodf(hueT*.22f+h*.15f,1);
    ImGui::ColorConvertHSVtoRGB(h,s,v,r,g,b);}
  return IM_COL32((int)(r*255),(int)(g*255),(int)(b*255),(int)(clamp01(a)*255));
}
static bool proj(P a,V2&o){
  a=org+(a-org)*scl; const float*m=cam.m;
  float x=a.x*m[0]+a.y*m[4]+a.z*m[8]+m[12], y=a.x*m[1]+a.y*m[5]+a.z*m[9]+m[13], z=a.x*m[2]+a.y*m[6]+a.z*m[10]+m[14];
  if(z<.6f)return false; o=V2(cam.ox+x/z*cam.w,cam.oy+y/z*cam.h); return true;
}
static float ppu(P p){V2 a,b;P q=p;q.z+=1;if(!proj(p,a)||!proj(q,b))return 0;return sqrtf((a.x-b.x)*(a.x-b.x)+(a.y-b.y)*(a.y-b.y));}
// penutup badan (kapsul di layar) untuk efek senjata
struct Occ{V2 a,b;float r,za,zb;};
static Occ occ[24];static int nocc=0;static V2 gunA,gunB;static float gunZa,gunZb;
static void Traw(V2 a,V2 b,V2 c,ImU32 ca,ImU32 cb,ImU32 cc){
  V2 uv=ImGui::GetFontTexUvWhitePixel(); dl->PrimReserve(3,3); dl->PrimVtx(a,uv,ca);dl->PrimVtx(b,uv,cb);dl->PrimVtx(c,uv,cc);
}
static float segT(V2 p,V2 a,V2 b){float x=b.x-a.x,y=b.y-a.y,l=x*x+y*y;return l>.01f?clamp01(((p.x-a.x)*x+(p.y-a.y)*y)/l):0;}
// masker siluet badan: kedalaman terdekat per sel 2x2 piksel, dibuat dari model karakter sendiri
static std::vector<float>mask;static int maskX,maskY,maskW,maskH;const float CELL=2;
static std::vector<int>maskSat; // jumlah sel tertutup (tabel kumulatif)
static void maskTri(V2 a,V2 b,V2 c,float za,float zb,float zc){
  float det=(b.y-c.y)*(a.x-c.x)+(c.x-b.x)*(a.y-c.y);if(fabsf(det)<1e-4f)return;
  int x0=(int)floorf((fminf(a.x,fminf(b.x,c.x))-maskX)/CELL),x1=(int)floorf((fmaxf(a.x,fmaxf(b.x,c.x))-maskX)/CELL);
  int y0=(int)floorf((fminf(a.y,fminf(b.y,c.y))-maskY)/CELL),y1=(int)floorf((fmaxf(a.y,fmaxf(b.y,c.y))-maskY)/CELL);
  if(x0<0)x0=0;if(y0<0)y0=0;if(x1>=maskW)x1=maskW-1;if(y1>=maskH)y1=maskH-1;
  for(int j=y0;j<=y1;j++)for(int i=x0;i<=x1;i++){
    float x=maskX+(i+.5f)*CELL-c.x,y=maskY+(j+.5f)*CELL-c.y;
    float u=((b.y-c.y)*x+(c.x-b.x)*y)/det,v=((c.y-a.y)*x+(a.x-c.x)*y)/det,w=1-u-v;
    if(u<-.001f||v<-.001f||w<-.001f)continue;
    float z=u*za+v*zb+w*zc,&m=mask[j*maskW+i];if(z<m)m=z;}
}
static void maskBuild(){
  maskSat.assign((size_t)(maskW+1)*(maskH+1),0);
  for(int j=0;j<maskH;j++)for(int i=0,row=0;i<maskW;i++){row+=mask[j*maskW+i]<1e8f;maskSat[(j+1)*(maskW+1)+i+1]=maskSat[j*(maskW+1)+i+1]+row;}
}
static bool maskTouches(V2 a,V2 b,V2 c){
  if(maskSat.size()!=(size_t)(maskW+1)*(maskH+1))return true;
  int x0=(int)floorf((fminf(a.x,fminf(b.x,c.x))-maskX)/CELL),x1=(int)floorf((fmaxf(a.x,fmaxf(b.x,c.x))-maskX)/CELL)+1;
  int y0=(int)floorf((fminf(a.y,fminf(b.y,c.y))-maskY)/CELL),y1=(int)floorf((fmaxf(a.y,fmaxf(b.y,c.y))-maskY)/CELL)+1;
  if(x0<0)x0=0;if(y0<0)y0=0;if(x1>maskW)x1=maskW;if(y1>maskH)y1=maskH;if(x1<=x0||y1<=y0)return false;
  int w=maskW+1;return maskSat[y1*w+x1]-maskSat[y0*w+x1]-maskSat[y1*w+x0]+maskSat[y0*w+x0]>0;
}
static bool hidden(V2 p){
  float z=gunZa+(gunZb-gunZa)*segT(p,gunA,gunB);
  if(maskW){int i=(int)floorf((p.x-maskX)/CELL),j=(int)floorf((p.y-maskY)/CELL);
    // toleransi 6 cm supaya tangan yang menggenggam tidak memakan efek
    return i>=0&&j>=0&&i<maskW&&j<maskH&&mask[j*maskW+i]<z-.06f;}
  for(int i=0;i<nocc;i++){Occ&o=occ[i];float u=segT(p,o.a,o.b);
    float x=p.x-(o.a.x+(o.b.x-o.a.x)*u),y=p.y-(o.a.y+(o.b.y-o.a.y)*u);
    if(x*x+y*y<o.r*o.r&&o.za+(o.zb-o.za)*u<z)return true;}
  return false;
}
static ImU32 mixc(ImU32 a,ImU32 b){return ((a>>1)&0x7F7F7F7F)+((b>>1)&0x7F7F7F7F);}
static void Tclip(V2 a,V2 b,V2 c,ImU32 ca,ImU32 cb,ImU32 cc,int depth){
  auto len=[](V2 p,V2 q){return (p.x-q.x)*(p.x-q.x)+(p.y-q.y)*(p.y-q.y);};
  if(depth<5&&(len(a,b)>36||len(b,c)>36||len(c,a)>36)){
    V2 ab((a.x+b.x)/2,(a.y+b.y)/2),bc((b.x+c.x)/2,(b.y+c.y)/2),ca2((c.x+a.x)/2,(c.y+a.y)/2);
    ImU32 kab=mixc(ca,cb),kbc=mixc(cb,cc),kca=mixc(cc,ca);
    Tclip(a,ab,ca2,ca,kab,kca,depth+1);Tclip(ab,b,bc,kab,cb,kbc,depth+1);Tclip(ca2,bc,c,kca,kbc,cc,depth+1);Tclip(ab,bc,ca2,kab,kbc,kca,depth+1);return;}
  if(!hidden(V2((a.x+b.x+c.x)/3,(a.y+b.y+c.y)/3)))Traw(a,b,c,ca,cb,cc);
}
static void T(V2 a,V2 b,V2 c,ImU32 ca,ImU32 cb,ImU32 cc){
  if(nocc||(maskW&&maskTouches(a,b,c)))Tclip(a,b,c,ca,cb,cc,0);else Traw(a,b,c,ca,cb,cc);
}
static void tri(P a,P b,P c,ImU32 ca,ImU32 cb,ImU32 cc){V2 A,B,D;if(proj(a,A)&&proj(b,B)&&proj(c,D))T(A,B,D,ca,cb,cc);}
static void quad(P a,P b,P c,P d,ImU32 k){tri(a,b,c,k,k,k);tri(a,c,d,k,k,k);}
static void sline(V2 a,V2 b,float w,ImU32 c){
  float dx=b.x-a.x,dy=b.y-a.y,l=sqrtf(dx*dx+dy*dy);if(l<.5f)return;
  V2 n(-dy/l*w,dx/l*w); ImU32 e=c&0x00FFFFFF;
  for(int s=-1;s<=1;s+=2){V2 a2(a.x+n.x*s,a.y+n.y*s),b2(b.x+n.x*s,b.y+n.y*s);T(a,b,b2,c,c,e);T(a,b2,a2,c,e,e);}
}
static void line(P a,P b,float w,ImU32 c){V2 A,B;if(proj(a,A)&&proj(b,B))sline(A,B,w*px*gW,c);}
static void cbAdd(const ImDrawList*,const ImDrawCmd*){gDev->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_ONE);}
static void addOn(){dl->AddCallback(cbAdd,0);}
static void addOff(){dl->AddCallback(ImDrawCallback_ResetRenderState,0);}
static void glow(P a,P b,float w,U rgb,float al){
  addOn();line(a,b,w*6,C(rgb,al*.28f));line(a,b,w*2.6f,C(rgb,al*.65f));addOff();
  line(a,b,w*.9f,C(rgb|0x909090,al));
}
static void dot(V2 c,float r,ImU32 k){ImU32 e=k&0x00FFFFFF;for(int i=0;i<16;i++)T(c,V2(c.x+cosf(i*TAU/16)*r,c.y+sinf(i*TAU/16)*r),V2(c.x+cosf((i+1)*TAU/16)*r,c.y+sinf((i+1)*TAU/16)*r),k,e,e);}
static void spot(P p,float worldR,ImU32 k){V2 c;if(proj(p,c))dot(c,worldR*gW*ppu(p),k);}
static P at(P p,float a,float r,float z){return {p.x+cosf(a)*r,p.y+sinf(a)*r,p.z+z};}
static void disc(P p,float r,ImU32 in,ImU32 out){if(!gGround)return;P c=p+P{0,0,.04f};for(int i=0;i<40;i++)tri(c,at(p,i*TAU/40,r,.04f),at(p,(i+1)*TAU/40,r,.04f),in,out,out);}
static void band(P p,float r,float w,float z,ImU32 k){ImU32 e=k&0x00FFFFFF;
  for(int i=0;i<64;i++){float a=i*TAU/64,b=(i+1)*TAU/64;
    for(int s=-1;s<=1;s+=2){P A=at(p,a,r,z),B=at(p,b,r,z),C2=at(p,b,r+w*s,z),D=at(p,a,r+w*s,z);tri(A,B,C2,k,k,e);tri(A,C2,D,k,e,e);}}
}
static void ring(P p,float r,float w,U rgb,float al){if(!gGround)return;addOn();band(p,r,w*3.5f,.05f,C(rgb,al*.55f));addOff();band(p,r,w,.06f,C(rgb|0x606060,al));}
static void sparkle(P p,float s,U rgb,float al){V2 c;if(!proj(p,c))return;float r=s*gW*ppu(p);addOn();
  sline(V2(c.x-r,c.y),V2(c.x+r,c.y),r*.12f,C(rgb,al));sline(V2(c.x,c.y-r),V2(c.x,c.y+r),r*.12f,C(rgb,al));dot(c,r*.5f,C(0xFFFFFF,al));addOff();}
static void motes(P g,int n,float rad,float ht,float t,U rgb,float al,float size){
  if(!gPart)return;
  addOn();for(int i=0;i<n;i++){P q=at(g,rnd(i)*TAU+t*.3f,.2f+rnd(i+7)*rad,fmodf(rnd(i+3)*ht+t*(.4f+rnd(i+5)),ht));spot(q,size*(.5f+rnd(i+9)),C(rgb,al));}addOff();
}

static void cap(P a,P b,float r,ImU32 k){V2 A,B;if(!proj(a,A)||!proj(b,B))return;float w=r*ppu(lerp(a,b,.5f));sline(A,B,w*1.5f,k);}
// ---- hantu 3D: salinan model korban dalam POSE TERAKHIRNYA + tekstur skin
// p relatif ke titik tanah korban (posisi ped, z-1), arah hadap asli dunia.
// part: 0 badan, 1 lengan kanan, 2 lengan kiri, 3 kaki kiri, 4 kaki kanan. lw = bobot tulang anggota itu
struct GTri{P p[3];float u[3],v[3];float lw[3];BYTE part[3];IDirect3DTexture9*tex;};
struct Ghost{std::vector<GTri>t,frag;P lo,hi;bool posed;P at,piv[5],head,mid,lat,fwd;~Ghost(){for(auto&x:t)if(x.tex)x.tex->Release();}};
typedef std::shared_ptr<Ghost> GhostP;
static GhostP curGhost;static int orient=4;
static bool ok(const void*p,size_t n){return p&&(size_t)p>0x10000&&!IsBadReadPtr(p,n);}
static P xf(const float*m,P v){return {v.x*m[0]+v.y*m[4]+v.z*m[8]+m[12],v.x*m[1]+v.y*m[5]+v.z*m[9]+m[13],v.x*m[2]+v.y*m[6]+v.z*m[10]+m[14]};}
static P cross(P a,P b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static P unit(P a,P fallback){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z);return l>.001f?a*(1/l):fallback;}
static int limbOf(int id){return id>=22&&id<=26?1:id>=32&&id<=36?2:id>=41&&id<=44?3:id>=51&&id<=54?4:0;}
// hitung posisi vertex sesuai tulang saat ini (skinning di CPU). false = data skin tidak terbaca
static bool skinPose(BYTE*cl,BYTE*atomic,BYTE*ge,const P*vs,int nv,P root,Ghost&g,std::vector<P>&out,std::vector<BYTE>&part,std::vector<float>&lw){
  BYTE*skin=((BYTE*(__cdecl*)(BYTE*))0x7C7550)(ge);if(!ok(skin,4))return false;
  BYTE*h=((BYTE*(__cdecl*)(BYTE*))0x7C7540)(atomic);
  if(!ok(h,0x18))h=((BYTE*(__cdecl*)(BYTE*))0x734A40)(cl);
  if(!ok(h,0x18))return false;
  const float*wt=((const float*(__cdecl*)(BYTE*))0x7C77F0)(skin);
  const BYTE*id=((const BYTE*(__cdecl*)(BYTE*))0x7C7800)(skin);
  const float*inv=((const float*(__cdecl*)(BYTE*))0x7C7810)(skin);
  int nb=*(int*)(h+4);const float*mat=*(const float**)(h+8);const int*node=*(const int**)(h+0x10);
  if(nb<1||nb>128||!ok(wt,nv*16)||!ok(id,nv*4)||!ok(inv,nb*64)||!ok(mat,nb*64)||!ok(node,nb*16))return false;
  for(int i=0;i<nv;i++){P s={0,0,0};float sum=0,limb[5]={0,0,0,0,0};
    for(int k=0;k<4;k++){float w=wt[i*4+k];int b=id[i*4+k];if(!(w>0)||b>=nb)continue;
      s=s+xf(mat+b*16,xf(inv+b*16,vs[i]))*w;sum+=w;limb[limbOf(node[b*4])]+=w;}
    if(sum<.01f)return false;
    s=s*(1/sum)-root;
    if(!(fabsf(s.x)<4&&fabsf(s.y)<4&&fabsf(s.z)<4))return false; // matriks tidak wajar
    int best=1;for(int j=2;j<5;j++)if(limb[j]>limb[best])best=j;
    out[i]=s;part[i]=limb[best]>0?best:0;lw[i]=clamp01(limb[best]/sum);}
  // sendi untuk gerakan meronta
  P J[64];bool has[64]={0};
  for(int b=0;b<nb;b++){int n=node[b*4];if(n>=0&&n<64){const float*m=mat+b*16;J[n]=P{m[12],m[13],m[14]}-root;has[n]=true;}}
  static const int need[]={1,4,5,22,32,41,51};for(int n:need)if(!has[n])return false;
  g.piv[1]=J[22];g.piv[2]=J[32];g.piv[3]=J[41];g.piv[4]=J[51];g.head=J[5];g.mid=lerp(J[1],J[4],.4f);
  g.lat=unit(J[22]-J[32],P{1,0,0});g.fwd=unit(cross(J[4]-J[1],g.lat),P{0,1,0});
  return true;
}
static GhostP grab(BYTE*ped,bool pose=true){
  if(!ok(ped,0x540))return 0;BYTE*cl=*(BYTE**)(ped+0x18);if(!ok(cl,0x10))return 0;
  GhostP g=std::make_shared<Ghost>();g->lo={1e9f,1e9f,1e9f};g->hi={-1e9f,-1e9f,-1e9f};g->posed=pose;
  BYTE*mx=*(BYTE**)(ped+0x14);g->at=*(P*)(mx?mx+0x30:ped+4);P root=g->at-P{0,0,1};
  if(pose){P tmp; // minta game memperbarui matriks tulang ke animasi saat ini
    ((void(__thiscall*)(void*,P*,unsigned,bool))0x5E4280)(ped,&tmp,1,true);}
  int ext=*(int*)0xB4E9E0;if(ext<0x30||ext>0x100)ext=0x34;
  BYTE*head=cl+8,*ln=*(BYTE**)head;
  for(int k=0;k<8&&ln!=head&&ok(ln,4);k++,ln=*(BYTE**)ln){
    BYTE*at_=ln-0x40;if(!ok(at_,0x50)||!(at_[2]&4))continue;
    BYTE*ge=*(BYTE**)(at_+0x18);if(!ok(ge,0x60))continue;
    int nt=*(int*)(ge+0x10),nv=*(int*)(ge+0x14),nm=*(int*)(ge+0x24);
    BYTE**mats=*(BYTE***)(ge+0x20);WORD*tr=*(WORD**)(ge+0x2C);float*uv=*(float**)(ge+0x34);BYTE*mt=*(BYTE**)(ge+0x5C);
    if(nt<1||nt>30000||nv<1||nv>20000||!ok(tr,nt*8)||!ok(uv,nv*8)||!ok(mt,0x1C)||!ok(mats,4))continue;
    P*vs=*(P**)(mt+0x14);if(!ok(vs,nv*12))continue;
    std::vector<P>sk;std::vector<BYTE>part(nv,0);std::vector<float>lw(nv,0);
    if(pose){sk.resize(nv);
      if(!skinPose(cl,at_,ge,vs,nv,root,*g,sk,part,lw))return grab(ped,false); // cadangan: pose bawaan
      vs=sk.data();}
    for(int i=0;i<nt;i++){WORD*w=tr+i*4;if(w[0]>=nv||w[1]>=nv||w[2]>=nv||w[3]>=nm)continue;
      GTri x;x.tex=0;BYTE*m=mats[w[3]];
      if(ok(m,8)){BYTE*tx=*(BYTE**)m;if(ok(tx,4)){BYTE*ra=*(BYTE**)tx;if(ok(ra,ext+4))x.tex=*(IDirect3DTexture9**)(ra+ext);}}
      if(!ok(x.tex,4))continue;x.tex->AddRef();
      for(int j=0;j<3;j++){P q=vs[w[j]];x.p[j]=q;x.u[j]=uv[w[j]*2];x.v[j]=uv[w[j]*2+1];x.part[j]=part[w[j]];x.lw[j]=lw[w[j]];
        g->lo={fminf(g->lo.x,q.x),fminf(g->lo.y,q.y),fminf(g->lo.z,q.z)};g->hi={fmaxf(g->hi.x,q.x),fmaxf(g->hi.y,q.y),fmaxf(g->hi.z,q.z)};}
      g->t.push_back(x);
    }
  }
  return g->t.empty()?GhostP():g;
}
// putar v mengelilingi sumbu k (satuan) di titik c
static P spinAt(P v,P c,P k,float an){P d=v-c;float cs=cosf(an),sn_=sinf(an),dt=k.x*d.x+k.y*d.y+k.z*d.z;
  return c+d*cs+cross(k,d)*sn_+k*(dt*(1-cs));}
// pose terakhir + meronta/terjungkal. Saat flail=0 dan tumble=0 hasilnya persis pose aslinya
static P struggle(const Ghost&g,const GTri&x,int j,float t,float flail,float tumble){
  P v=x.p[j];int s=x.part[j];float f=x.lw[j]*flail;
  if(s==1||s==2){float side=s==1?1.f:-1.f;v=spinAt(v,g.piv[s],g.fwd,side*f*(.9f+.6f*sinf(t*9+side*2)));}
  else if(s)v=spinAt(v,g.piv[s],g.lat,f*.8f*sinf(t*11+(s==3?3.14159f:0)));
  return tumble!=0?spinAt(v,g.mid,g.lat,tumble):v;
}
// belah sisi terpanjang sampai jadi serpihan kecil
static void dice(std::vector<GTri>&out,const GTri&x,int depth){
  int e=0;float best=0;for(int j=0;j<3;j++){P d=x.p[(j+1)%3]-x.p[j];float l=d.x*d.x+d.y*d.y+d.z*d.z;if(l>best){best=l;e=j;}}
  if(depth>=4||best<.09f*.09f){out.push_back(x);return;}
  int i=e,j=(e+1)%3;GTri a=x,b=x;P m=lerp(x.p[i],x.p[j],.5f);int big=x.lw[i]>x.lw[j]?i:j;
  a.p[j]=m;b.p[i]=m;a.u[j]=b.u[i]=(x.u[i]+x.u[j])/2;a.v[j]=b.v[i]=(x.v[i]+x.v[j])/2;
  a.lw[j]=b.lw[i]=(x.lw[i]+x.lw[j])/2;a.part[j]=b.part[i]=x.part[big];
  dice(out,a,depth+1);dice(out,b,depth+1);
}
// tampilan korban pada satu frame
struct Look{
  P move={0,0,0},to={0,0,0};                      // geser dari posisi mati; titik sedot
  float spin=0,flail=0,tumble=0,alpha=1,suck=0,glow=0,glitch=0;
  float brk=-1,wave=0,rise=0,floorZ=-1e9f;        // waktu mulai pecah, lama gelombang, kecepatan naik, batas tenggelam
  U tint=0xFFFFFF,glowRgb=0xFFFFFF;int mode=0;    // mode pecah: 0 runtuh, 1 meledak, 2 terbang ke atas
};
static U mixU(U a,U b,float k){k=clamp01(k);U r=0;for(int s=0;s<24;s+=8)r|=(U)(((a>>s)&255)*(1-k)+((b>>s)&255)*k)<<s;return r;}
static float depth(P p){p=org+(p-org)*scl;return p.x*cam.m[2]+p.y*cam.m[6]+p.z*cam.m[10]+cam.m[14];}
static bool drawGhost(P ground,float t,float al,const Look&L){
  if(!curGhost||al*L.alpha<=.003f)return false;Ghost&g=*curGhost;const bool posed=g.posed;
  float lo[3]={g.lo.x,g.lo.y,g.lo.z},ex[3]={g.hi.x-g.lo.x,g.hi.y-g.lo.y,g.hi.z-g.lo.z};
  int up=orient/2,a=(up+1)%3,b=(up+2)%3;if(ex[b]>ex[a]){int s=a;a=b;b=s;}
  if(!posed&&ex[up]<.01f)return false;float k=posed?1:1.8f/ex[up],cs=cosf(L.spin),sn_=sinf(L.spin);
  // mulai dengan ukuran asli, lalu pelan-pelan ikut slider "Ukuran"
  const float grow=ease(t/.6f),fit=1/scl+(1-1/scl)*grow;
  const bool broken=L.brk>=0&&t>=L.brk;
  if(broken&&g.frag.empty())for(auto&x:g.t)dice(g.frag,x,0);
  const std::vector<GTri>&src=broken?g.frag:g.t;
  const P base=ground+L.move;
  struct D{float z,al;const GTri*tr;V2 s[3];};std::vector<D>d;d.reserve(src.size());
  int id=0;
  for(auto&x:src){id++;D o;o.tr=&x;o.al=1;P w[3];float hz=0;
    for(int j=0;j<3;j++){float h,sx,sy,head;
      if(posed){P v=struggle(g,x,j,t,L.flail,L.tumble);sx=v.x;sy=v.y;h=v.z;
        P e=x.p[j]-g.head;head=clamp01(1-sqrtf(e.x*e.x+e.y*e.y+e.z*e.z)/1.7f);hz+=(x.p[j].z-g.lo.z)/(ex[2]+.01f)/3;}
      else{const float*f=&x.p[j].x;h=(f[up]-lo[up])*k;if(orient&1)h=1.8f-h;
        sx=(f[a]-lo[a]-ex[a]/2)*k;sy=(f[b]-lo[b]-ex[b]/2)*k;head=clamp01(h/1.8f);hz+=head/3;}
      w[j]=base+P{sx*cs-sy*sn_,sx*sn_+sy*cs,h};
      w[j]=org+(w[j]-org)*fit;
      if(L.suck>0){float q=clamp01((L.suck-.3f)*2.3f-(1-head)*.55f);q=q*q*(3-2*q); // kepala tersedot dulu
        float sw=q*(1-q)*.8f;w[j]=lerp(w[j],L.to,q*q)+P{cosf(q*8+t*6)*sw,sinf(q*8+t*6)*sw,0};}
    }
    P c=(w[0]+w[1]+w[2])*(1/3.f);
    if(L.glitch>0){int row=(int)(c.z*9),step=(int)(t*14);
      if(rnd(row*7+step)>.8f){float off=(rnd(row+step*3)-.5f)*.35f*L.glitch;for(int j=0;j<3;j++)w[j].x+=off;c.x+=off;}}
    if(broken){
      float order=L.mode==1?rnd(id):L.mode==2?clamp01((1-hz)*.8f+rnd(id)*.2f):clamp01(hz*.85f+rnd(id)*.15f); // runtuh mulai dari kaki
      float u=t-(L.brk+L.wave*order);
      if(u>0){
        o.al=1-clamp01((u-.25f)/.75f);if(o.al<=0)continue;
        P out=c-(base+P{0,0,.9f});out.z=0;out=unit(out,P{1,0,0});
        P axis=unit(P{rnd(id+1)-.5f,rnd(id+2)-.5f,rnd(id+3)-.5f},P{0,0,1});
        float shrink=1-.55f*clamp01(u),turn=u*(3+rnd(id+4)*7);
        P mv=L.mode==2?out*(.25f*u)+P{cosf(u*5+id)*.3f*u,sinf(u*5+id)*.3f*u,(.8f+rnd(id+6)*1.6f)*u}
            :L.mode==1?out*((1+rnd(id+5)*2.4f)*u)+P{0,0,rnd(id+6)*3*u-2.8f*u*u}
                      :out*((.15f+rnd(id+5)*.5f)*u)+P{(rnd(id+7)-.5f)*.4f*u,(rnd(id+8)-.5f)*.4f*u,-L.rise*u-2.4f*u*u};
        P nc=c+mv;if(nc.z<ground.z+.03f)nc.z=ground.z+.03f; // serpihan berhenti di tanah
        for(int j=0;j<3;j++)w[j]=nc+(spinAt(w[j],c,axis,turn)-c)*shrink;
        c=nc;
      }
    }
    if(c.z<L.floorZ)continue;
    if(!proj(w[0],o.s[0])||!proj(w[1],o.s[1])||!proj(w[2],o.s[2]))continue;
    o.z=depth(c);d.push_back(o);}
  std::sort(d.begin(),d.end(),[](const D&p,const D&q){return p.z>q.z;});
  for(int pass=0;pass<2;pass++){
    if(pass&&L.glow<=0)break;
    if(pass)addOn();else addOff();
    ImU32 col=pass?C(L.glowRgb,al*L.alpha*L.glow):L.tint==0xFFFFFF?IM_COL32(255,255,255,(int)(255*clamp01(al*L.alpha))):C(L.tint,al*L.alpha);
    for(auto&o:d){ImU32 k2=(col&0x00FFFFFF)|((U)((col>>24)*o.al)<<24);
      dl->PushTextureID((ImTextureID)(uintptr_t)o.tr->tex);dl->PrimReserve(3,3);
      for(int j=0;j<3;j++)dl->PrimVtx(o.s[j],V2(o.tr->u[j],o.tr->v[j]),k2);
      dl->PopTextureID();}
  }
  addOff();return true;
}
// ---- naga giok (desain sendiri): badan tabung bersisik + kepala bertanduk
struct Face{P a,b,c;ImU32 k;float z;};
typedef std::vector<Face> Mesh;
static void face(Mesh&m,P a,P b,P c,U rgb,float al){
  P n=unit(cross(b-a,c-a),P{0,0,1});float lit=.55f+.45f*fabsf(n.x*.35f-n.y*.5f+n.z*.8f);
  m.push_back({a,b,c,C(mixU(0x000000,rgb,lit),al),depth((a+b+c)*(1/3.f))});
}
// gambar mesh dari yang jauh; hanya bagian dengan kedalaman di (dekat, jauh]
static void flush(Mesh&m,float nearZ=-1e9f,float farZ=1e9f){
  std::sort(m.begin(),m.end(),[](const Face&p,const Face&q){return p.z>q.z;});
  for(auto&x:m)if(x.z>nearZ&&x.z<=farZ)tri(x.a,x.b,x.c,x.k,x.k,x.k);
}
static void body(Mesh&m,const std::vector<P>&p,float r,float al){
  int n=(int)p.size();if(n<3)return;P prev[6];
  for(int i=0;i<n;i++){
    P d=unit(p[i<n-1?i+1:i]-p[i>0?i-1:i],P{1,0,0});P s=unit(cross(d,P{0,0,1}),P{0,1,0}),u=cross(s,d);
    float u01=i/(float)(n-1),w=r*(.15f+.85f*sinf(clamp01(u01*.8f+.05f)*1.5708f));P cur[6];
    for(int k=0;k<6;k++)cur[k]=p[i]+s*(cosf(k*TAU/6)*w)+u*(sinf(k*TAU/6)*w);
    if(i){for(int k=0;k<6;k++){int j=(k+1)%6;U col=k==4||k==3?0xD8E890:(i+k)&1?0x18C060:0x0A6848;
        face(m,prev[k],prev[j],cur[j],col,al);face(m,prev[k],cur[j],cur[k],(i&1)?col:0x0C8050,al);}
      if(i%2==0&&i<n-1)face(m,p[i-1]+u*w*.8f,p[i]+u*w*.9f,p[i]+u*(w*2.3f)-d*(w*.9f),0x9CFF30,al);} // sirip punggung
    for(int k=0;k<6;k++)prev[k]=cur[k];
  }
}
static void head(Mesh&m,P o,P f,float sz,float jaw,float al){
  f=unit(f,P{1,0,0});P s=unit(cross(f,P{0,0,1}),P{0,1,0}),u=cross(s,f);
  auto at3=[&](float x,float y,float z){return o+f*(x*sz)+s*(y*sz)+u*(z*sz);};
  P top=at3(.35f,0,.55f),nose=at3(1.5f,0,.2f),nape=at3(-.35f,0,.35f),throat=at3(-.1f,0,-.3f),chin=at3(1.15f,0,-.18f-jaw*.75f);
  for(int i=-1;i<=1;i+=2){float y=(float)i;
    P cheek=at3(.15f,.52f*y,.08f),lip=at3(1.05f,.24f*y,.02f),jl=at3(.9f,.2f*y,-.12f-jaw*.6f);
    face(m,nose,lip,top,0x20D070,al);face(m,lip,cheek,top,0x129858,al);face(m,top,cheek,nape,0x0C7048,al);
    face(m,cheek,throat,nape,0x0A5C3C,al);face(m,nose,lip,at3(1.3f,0,-.02f),0x35E080,al);
    face(m,throat,cheek,jl,0x0E7A4C,al);face(m,throat,jl,chin,0xC8E080,al);
    face(m,at3(1.25f,.15f*y,0),at3(1.08f,.22f*y,0),at3(1.18f,.17f*y,-.32f),0xF8FFF0,al);                 // taring
    face(m,at3(1.0f,.13f*y,-.12f-jaw*.65f),at3(.85f,.18f*y,-.12f-jaw*.55f),at3(.95f,.14f*y,.14f-jaw*.6f),0xF8FFF0,al);
    face(m,at3(.15f,.22f*y,.45f),at3(-.15f,.42f*y,.3f),at3(-1.15f,.65f*y,1.0f),0xF0D060,al);             // tanduk
    face(m,at3(-.1f,.4f*y,.15f),at3(-.25f,.3f*y,-.12f),at3(-.95f,.9f*y,.05f),0x9CFF30,al);               // surai
    face(m,at3(.82f,.3f*y,.3f),at3(.55f,.47f*y,.3f),at3(.6f,.4f*y,.17f),0xFFF060,al);                    // mata
  }
}
static void flame(P q,float h,float w,float al,U c0=0x30FF50,U c1=0xC0FF20,U c2=0x108040){ // lidah api hijau, menghadap kamera
  V2 c;if(!proj(q,c))return;float u=ppu(q)*gW;addOn();
  V2 tip(c.x,c.y-h*u),l(c.x-w*u,c.y),r(c.x+w*u,c.y),btm(c.x,c.y+w*u);
  T(l,r,tip,C(c0,al*.8f),C(c0,al*.8f),C(c1,0));T(l,btm,r,C(c0,al*.8f),C(c2,0),C(c0,al*.8f));addOff();
}
// korban mulai dari pose terakhirnya (dipakai semua efek)
static bool victim(P g,float t,float a,const Look&L){return drawGhost(g,t,a,L);}
// ---- 8 efek. g = titik tanah korban, t = detik, a = alpha
static void fxLaser(P g,float t,float a){
  float gr=ease(t/.45f); P c=g+P{0,0,1.1f};
  addOn();disc(g,5.2f*gr,C(0xFF50E0,a*.5f),C(0x8020FF,a*.08f));addOff();
  ring(g,4.6f*gr,.09f,0xF050FF,a);ring(g,3.1f*gr,.05f,0xFF80F0,a);ring(g,1.5f*gr,.05f,0xFFA0FF,a);
  for(int i=0;i<10;i++){float an=i*TAU/10+t*.5f;line(at(g,an,1.5f*gr,.06f),at(g,an,4.6f*gr,.06f),1.2f,C(0xFFB0FF,a*.55f));
    P s=at(g,an,3.8f*gr,.08f);for(int j=0;j<10;j++){float r1=j&1?.11f:.3f,r2=j&1?.3f:.11f;
      tri(s,at(s,j*TAU/10-an,r1,0),at(s,(j+1)*TAU/10-an,r2,0),C(0xFFFFFF,a),C(0xFFD0FF,a),C(0xFFD0FF,a));}}
  for(int i=0;i<18;i++){float an=i*TAU/18+t*.12f;glow(c,at(g,an,15*gr,.1f+(i%5)*1.25f),2.6f,0xA040FF,a);}
  addOn();V2 m;if(proj(c,m)){float u=ppu(c);for(int k=0;k<3;k++){float rx=u*(.45f+k*.35f),ry=u*(1.25f+k*.4f);
    for(int i=0;i<28;i++)T(m,V2(m.x+cosf(i*TAU/28)*rx,m.y+sinf(i*TAU/28)*ry),V2(m.x+cosf((i+1)*TAU/28)*rx,m.y+sinf((i+1)*TAU/28)*ry),C(0xFFD8FF,a*.42f),C(0xFF80FF,0),C(0xFF80FF,0));}}
  if(t<.3f)spot(c,4*(t/.3f)+1,C(0xFFFFFF,1-t/.3f));addOff();
  for(int i=0;i<38;i++){P q=at(g,rnd(i)*TAU+t*.35f,(1+rnd(i+1)*4.8f)*gr,.3f+fmodf(rnd(i+2)*3.6f+t*.5f,3.6f));float s=.09f+rnd(i+4)*.17f,rot=t*2+i;
    for(int k=0;k<4;k++){P m1=at(q,rot+k*TAU/4,s*.75f,0),n=at(q,rot+(k+1)*TAU/4,s*.75f,0),u=q+P{0,0,s},d=q-P{0,0,s};
      ImU32 f=C(k&1?0xC03098:0xFF70D0,a*.6f);tri(u,m1,n,f,f,f);tri(d,m1,n,f,f,f);ImU32 e=C(0xFFC8F8,a);line(u,m1,.8f,e);line(d,m1,.8f,e);line(m1,n,.8f,e);}}
  // korban terangkat ke titik laser, bercahaya, lalu pecah jadi serpihan cahaya
  Look L;float r=ease((t-.5f)/1.1f);L.move={0,0,.8f*r};L.spin=r*r*2.5f;L.flail=.25f*r;
  L.tint=mixU(0xFFFFFF,0xFF90F0,(t-.6f)/.8f);L.glow=.6f*clamp01((t-.9f)/.9f);L.glowRgb=0xFF60E0;L.brk=1.9f;L.wave=.5f;L.mode=1;
  victim(g,t,a,L);
}
static void link(P a,P b,bool flat,float al){
  P d=b-a;float l=sqrtf(d.x*d.x+d.y*d.y)+.001f;P side={-d.y/l,d.x/l,0},mid=lerp(a,b,.5f),q[12];
  for(int k=0;k<12;k++){float an=k*TAU/12;q[k]=mid+d*(cosf(an)*.78f)+(flat?side*(sinf(an)*.13f):P{0,0,sinf(an)*.13f});}
  for(int k=0;k<12;k++)line(q[k],q[(k+1)%12],4.6f,C(0x3A0804,al));
  for(int k=0;k<12;k++)line(q[k],q[(k+1)%12],2.6f,C(0xD02C14,al));
  for(int k=2;k<5;k++)line(q[k],q[k+1],1.1f,C(0xFFA060,al));
}
static void fxChains(P g,float t,float a){
  float gr=ease(t/.5f);
  for(int i=0;i<24;i++){float an=i*TAU/24+rnd(i)*.2f,len=(1.8f+rnd(i+2)*1.6f)*gr;P m=at(g,an+.12f*(rnd(i+5)-.5f),len*.6f,.03f);
    tri(at(g,an-.14f,.5f,.03f),at(g,an+.14f,.5f,.03f),m,C(0x100404,a*.9f),C(0x100404,a*.9f),C(0x200806,a*.8f));line(m,at(g,an+.1f,len,.03f),3,C(0x140505,a*.85f));}
  addOn();disc(g,2.4f*gr,C(0xFF6000,a*.85f),C(0xFF1000,0));
  for(int i=0;i<170;i++){float an=rnd(i)*TAU,r=sqrtf(rnd(i+1))*1.75f,h=(.3f+.95f*fabsf(sinf(t*9+i*1.7f)))*gr*(1.35f-r*.5f),w=.1f+rnd(i+2)*.12f;
    P tip=at(g,an,r,h)+P{sinf(t*7+i)*.12f,0,0};tri(at(g,an-w/(r+.2f),r,0),at(g,an+w/(r+.2f),r,0),tip,C(0xFF2400,a*.55f),C(0xFF2400,a*.55f),C(0xFFC020,0));}
  addOff();motes(g,70,1.9f,2.6f,t*1.5f,0xFFA020,a,.045f);
  P hub=g+P{0,0,1.35f};
  auto chains=[&](bool back){for(int i=0;i<6;i++){float an=i*TAU/6+.35f;P s=at(g,an,3.7f,.08f);if((depth(s)>depth(hub))!=back)continue;
    int n=17,show=(int)(n*ease((t-.12f-i*.04f)/.4f)+.5f);
    for(int j=0;j<show;j++)link(lerp(s,hub,j/(float)n),lerp(s,hub,(j+1)/(float)n),j&1,a);}};
  chains(true);
  // korban meronta terlilit, menghitam terbakar, lalu ditarik tenggelam ke lava
  Look L;float down=clamp01((t-1.9f)/1.3f);L.flail=.3f*ease((t-.4f)/.4f);L.tint=mixU(0xFFFFFF,0xC04020,(t-.6f)/1.2f);
  L.move={0,0,-2.0f*down*down};L.floorZ=g.z;victim(g,t,a,L);
  chains(false);
  band(hub-P{0,0,.1f},.34f,.09f,0,C(0xE03018,a));
  float burst=clamp01((t-.55f)/.25f);
  if(t>.55f){addOn();V2 c;if(proj(hub,c)){float u=ppu(hub);for(int i=0;i<22;i++){float an=i*TAU/22,r0=u*.2f,r1=u*(.55f+rnd(i)*.6f)*burst*(.85f+.15f*sinf(t*18+i));
    sline(V2(c.x+cosf(an)*r0,c.y+sinf(an)*r0),V2(c.x+cosf(an)*r1,c.y+sinf(an)*r1),2.2f*px,C(0xFFB050,a*.9f));}dot(c,u*.7f,C(0xFF7020,a*.5f));}addOff();}
}
static void fxPyramid(P g,float t,float a){
  float gr=ease((t-.15f)/.7f),H=3.1f*gr; P top=g+P{0,0,H};
  addOn();disc(g,3*ease(t/.3f),C(0xFFC030,a*.45f),C(0xFFA000,0));addOff();
  ring(g,2.5f*ease(t/.35f),.1f,0xFFC020,a);ring(g,2.9f*ease(t/.45f),.025f,0xFFE080,a);
  // korban jadi patung emas di dalam piramida, lalu naik bersama cahaya
  {Look L;float gold=ease((t-.4f)/.6f);L.tint=mixU(0xFFFFFF,0xFFC840,gold);L.glow=.35f*gold+.6f*clamp01((t-1.6f)/.8f);L.glowRgb=0xFFD040;
   L.move={0,0,1.1f*ease((t-1.4f)/1.2f)};L.alpha=1-clamp01((t-2.3f)/.8f);victim(g,t,a,L);}
  float fa=curGhost?.45f:1;
  if(gr>0)for(int i=0;i<4;i++){float r=.5f+t*.1f;P b=at(g,i*TAU/4+r,2.25f,.02f),c=at(g,(i+1)*TAU/4+r,2.25f,.02f);
    U side[4]={0xD8A428,0x8C6212,0xB07E18,0xE8B838};
    tri(top,b,c,C(0xFFE070,a*.82f*fa),C(side[i],a*.78f*fa),C(side[i],a*.78f*fa));
    for(int j=1;j<8;j++){float u=j/8.f;P l=lerp(b,top,u),r2=lerp(c,top,u);line(l,r2,.9f,C(0xFFE8A0,a*.55f));
      for(int k=0;k<8-j;k++){float f=(k+(j&1)*.5f+.25f)/(8-j);line(lerp(l,r2,f),lerp(lerp(b,top,u+.125f),lerp(c,top,u+.125f),f),.7f,C(0x5A3C08,a*.5f));}}
    glow(top,b,1.6f,0xFFD850,a);glow(b,c,1.6f,0xFFD850,a);}
  if(t>1){float k=ease((t-1)/.4f);glow(top,top+P{0,0,14*k},3,0xFFD040,a*k);sparkle(top,.9f*k*(1+.15f*sinf(t*12)),0xFFE080,a);}
  motes(g,45,2.7f,3.5f,t,0xFFD860,a,.05f);
}
static void box(P c,float r,float h,float rot,U rgb,float al){
  P b[4],u[4];for(int i=0;i<4;i++){b[i]=at(c,rot+i*TAU/4+TAU/8,r*1.414f,0);u[i]=b[i]+P{0,0,h};}
  for(int i=0;i<4;i++){int j=(i+1)%4;quad(b[i],b[j],u[j],u[i],C(rgb,al*.22f));}
  quad(u[0],u[1],u[2],u[3],C(rgb,al*.3f));
  for(int i=0;i<4;i++){int j=(i+1)%4;glow(b[i],b[j],1.4f,rgb,al);glow(u[i],u[j],1.4f,rgb,al);glow(b[i],u[i],1.4f,rgb,al);
    for(int k=1;k<4;k++){line(b[i]+P{0,0,h*k/4},b[j]+P{0,0,h*k/4},.6f,C(rgb|0x808080,al*.45f));line(lerp(b[i],b[j],k/4.f),lerp(u[i],u[j],k/4.f),.6f,C(rgb|0x808080,al*.3f));}}
}
static void fxCube(P g,float t,float a){
  U c=t<.9f?0x3070FF:0xA040FF;
  if(t<1.7f){float gr=ease(t/.35f);addOn();disc(g,1.8f,C(c,a*.5f),C(c,0));addOff();ring(g,1.4f,.04f,c,a);box(g,.72f,2.45f*gr,t*.7f,c,a);
    float s=fmodf(t*1.8f,1);
    {Look L;L.glitch=clamp01((t-.5f)/.9f);L.tint=mixU(0xFFFFFF,0x80C0FF,(t-.5f)/.6f);L.glow=.3f*L.glitch;L.glowRgb=c;victim(g,t,a,L);}
    band(g,.9f,.07f,s*2.45f*gr,C(0xC0E0FF,a*.8f));}
  else{float u=t-1.7f;ring(g,.8f+ease(u/.8f)*2.8f,.1f,0xFF50B0,a);
    {Look L;L.brk=1.7f;L.wave=.08f;L.mode=1;L.tint=0xC0A0FF;L.glow=.5f*(1-clamp01(u));L.glowRgb=c;victim(g,t,a,L);}
    static const U pal[5]={0x40E0FF,0xFF50C0,0x80FF60,0xFFD040,0xA060FF};
    for(int i=0;i<110;i++){float an=rnd(i)*TAU,sp=.8f+rnd(i+1)*2.6f,z=.3f+rnd(i+2)*2+rnd(i+3)*3.2f*u-2.6f*u*u;if(z<.07f)z=.07f;
      P q=at(g,an,.5f+sp*ease(u/1.3f),z);float s=.05f+rnd(i+4)*.1f,rot=u*6*(rnd(i+5)-.5f);U k=pal[i%5];
      s*=1.2f;auto cr=[&](float an){return q+P{cosf(an)*s,0,sinf(an)*s};};P p1=cr(rot),p2=cr(rot+1.571f),p3=cr(rot+3.142f),p4=cr(rot+4.712f);quad(p1,p2,p3,p4,C(k,a*.85f));line(p1,p2,.6f,C(0xFFFFFF,a*.7f));line(p3,p4,.6f,C(k,a));}
    if(u<.25f){addOn();spot(g+P{0,0,1.2f},2.5f,C(0xFFFFFF,1-u*4));addOff();}}
}
static void fxSpirit(P g,float t,float a){
  addOn();disc(g,2.3f*ease(t/.3f),C(0x9030FF,a*.6f),C(0x6000FF,0));addOff();
  ring(g,1.9f*ease(t/.3f),.09f,0xA040FF,a);ring(g,1.15f,.04f,0xC080FF,a);
  float lift=t>.35f?t-.35f:0;P b=g+P{0,0,.55f*lift};float al=a*clamp01(t*3);
  // korban naik, makin tinggi makin pudar dan runtuh jadi serpihan kecil (mulai dari kaki)
  {Look L;L.move=b-g;L.spin=lift*lift*.6f;L.tint=mixU(0xFFFFFF,0xC8B8FF,lift);L.alpha=1-.5f*clamp01((t-.8f)/2);
   L.glow=.3f*clamp01(lift);L.glowRgb=0x9060FF;L.brk=.9f;L.wave=1.7f;L.rise=.55f;victim(g,t,a,L);}
  addOn();
  if(!curGhost)for(int pass=0;pass<2;pass++){float r=pass?.085f:.19f;ImU32 k=C(pass?0xF4F0FF:0x9060FF,al*(pass?.8f:.3f));
    spot(b+P{0,0,1.72f},r*2.4f,k);spot(b+P{0,0,1.72f},r*1.8f,k);
    for(int n=0;n<3;n++)cap(b+P{0,0,.85f},b+P{0,0,1.45f},r*1.35f,k);
    for(int s=-1;s<=1;s+=2){cap(b+P{s*.2f,0,1.42f},b+P{s*(.55f+.06f*sinf(t*3)),0,.92f},r*.75f,k);cap(b+P{s*.12f,0,.88f},b+P{s*.2f,0,.05f},r,k);}}
  for(int i=0;i<4;i++){float u=fmodf(t*.8f+i*.25f,1);band(g,1.1f-u*.5f,.04f,u*3,C(0xB060FF,a*(1-u)));}
  addOff();
  for(int i=0;i<24;i++){P q=at(g,rnd(i)*TAU+t,.5f+rnd(i+2),fmodf(rnd(i+1)*3.4f+t*.8f,3.4f));float s=.05f+rnd(i+3)*.05f;
    quad(q+P{-s,0,-s},q+P{s,0,-s},q+P{s,0,s},q+P{-s,0,s},C(i&1?0xD0B0FF:0x90E0C0,a*.75f));}
  motes(g,35,1.6f,3.8f,t,0xC090FF,a,.05f);
}
static void fxEclipse(P g,float t,float a){
  addOff();dl->AddRectFilled(V2(cam.ox,cam.oy),V2(cam.ox+cam.w,cam.oy+cam.h),IM_COL32(4,0,14,(int)(170*a*ease(t/.45f))));
  P o=g+P{0,0,1.4f+1.3f*ease(t/1.1f)};V2 c;
  addOn();disc(g,2.8f*ease(t/.4f),C(0x7020E0,a*.55f),C(0x300080,0));addOff();ring(g,2.2f*ease(t/.4f),.05f,0x8030FF,a);
  if(proj(o,c)){float u=ppu(o),R=u*.75f*ease(t/.6f);
    addOn();dot(c,R*3.4f,C(0x8020FF,a*.8f));
    for(int i=0;i<40;i++){float an=i*TAU/40+t*.4f,len=R*(1.4f+rnd(i)*1.3f+.25f*sinf(t*6+i));sline(V2(c.x+cosf(an)*R*.9f,c.y+sinf(an)*R*.9f),V2(c.x+cosf(an)*len,c.y+sinf(an)*len),2*px,C(0xB060FF,a*.7f));}
    for(int k=0;k<48;k++){float x=k*TAU/48,y=(k+1)*TAU/48;sline(V2(c.x+cosf(x)*R,c.y+sinf(x)*R),V2(c.x+cosf(y)*R,c.y+sinf(y)*R),R*.22f,C(0xE0B0FF,a));}
    addOff();for(int i=0;i<32;i++)T(c,V2(c.x+cosf(i*TAU/32)*R*.95f,c.y+sinf(i*TAU/32)*R*.95f),V2(c.x+cosf((i+1)*TAU/32)*R*.95f,c.y+sinf((i+1)*TAU/32)*R*.95f),IM_COL32(2,0,8,(int)(255*a)),IM_COL32(8,0,20,(int)(250*a)),IM_COL32(8,0,20,(int)(250*a)));}
  // korban terangkat sambil meronta, lalu ditarik masuk (kepala dulu)
  float k=clamp01((t-.4f)/2.4f);
  if(k<1){P base=at(g+P{0,0,.75f*ease(k/.4f)},k*9,.6f*sinf(k*3.14159f),0);
    Look L;L.move=base-g;L.spin=k*k*7;L.flail=clamp01(k*4);L.tumble=k*k*1.4f;L.suck=k;L.to=o;victim(g,t,a,L);}
  addOn();for(int i=0;i<80;i++){float u=fmodf(rnd(i)+t*(.5f+rnd(i+1)*.5f),1);P s=at(g,rnd(i+2)*TAU+u*2,3.5f,rnd(i+3)*3.5f),q=lerp(s,o,u),q2=lerp(s,o,u+.05f<1?u+.05f:1);line(q,q2,1.8f,C(0xC080FF,a*u));}addOff();
}
static void fxGem(P g,float t,float a){
  float gr=ease(t/.5f);P o=g+P{0,0,2.85f+.12f*sinf(t*3)};float R=.72f*gr,rot=t*1.6f;
  addOn();disc(g,2.6f*gr,C(0x20FF70,a*.35f),C(0x00A040,0));addOff();
  ring(g,2.3f*gr,.09f,0x30F070,a);ring(g,1.55f*gr,.04f,0x80FFB0,a);ring(g,fmodf(t,1)*3,.03f,0x60FF90,a*(1-fmodf(t,1)));
  addOn();spot(o,1.7f,C(0x20FF60,a*.55f));glow(o,g,.8f,0x40FF80,a*.5f);
  for(int i=0;i<130;i++){float u=fmodf(rnd(i)+t*(.45f+rnd(i+1)*.3f),1);P q=at(g,rnd(i+2)*TAU,u*(.15f+rnd(i+3)*1.1f),(1-u*u)*2.5f);spot(q,.035f+rnd(i+4)*.035f,C(i%3?0x70FFA0:0xFFFFFF,a*(1-u*.5f)));}
  addOff();
  // jiwa korban menghijau lalu tersedot masuk ke permata
  {float k=clamp01((t-.6f)/2.1f);Look L;L.move={0,0,.5f*ease(k*2)};L.spin=k*k*6;L.flail=.4f*clamp01(k*4);L.suck=k;L.to=o;
   L.tint=mixU(0xFFFFFF,0x60FF90,k*3);L.glow=.6f*k;L.glowRgb=0x30FF70;if(k<1)victim(g,t,a,L);}
  for(int i=0;i<8;i++){float x=rot+i*TAU/8,y=rot+(i+1)*TAU/8;
    P tc=o+P{0,0,R*.42f},t1=at(o,x,R*.6f,R*.42f),t2=at(o,y,R*.6f,R*.42f),g1=at(o,x,R,0),g2=at(o,y,R,0),bt=o-P{0,0,R*.95f};
    float lit=.5f+.5f*sinf(x+t*2);U dk=0x087830,md=0x18C050,hi=0x90FFB8;
    tri(bt,g1,g2,C(dk,a),C(lit>.5f?md:dk,a*.95f),C(md,a*.95f));
    quad(g1,g2,t2,t1,C(lit>.7f?hi:lit>.35f?md:dk,a*.95f));tri(tc,t1,t2,C(hi,a),C(md,a),C(i&1?hi:md,a));
    ImU32 e=C(0xD0FFE0,a*.85f);line(t1,t2,.8f,e);line(g1,g2,.9f,e);line(g1,t1,.7f,e);line(g1,bt,.7f,e);}
  for(int i=0;i<6;i++){float u=fmodf(t*1.3f+rnd(i),1);sparkle(o+P{(rnd(i+1)-.5f)*1.8f,0,(rnd(i+2)-.5f)*1.3f},.28f*sinf(u*3.14159f),0x80FFC0,a);}
}
static void sword(P tip,P dir,float al){ // tip bawah, dir = arah samping
  P u={0,0,1},s=dir*.11f,m=tip+u*.22f,h=tip+u*.95f;
  tri(tip,m+s,m-s,C(0xFFFFFF,al),C(0xC0C8D8,al),C(0x808898,al));
  quad(m-s,m,h,h-s,C(0x9098A8,al));quad(m,m+s,h+s,h,C(0xE8ECF4,al));
  line(tip,m+s,.8f,C(0xFF5060,al));line(m+s,h+s,.8f,C(0xFF5060,al));line(tip,m-s,.8f,C(0xFF5060,al));line(m-s,h-s,.8f,C(0xFF5060,al));
  line(h-dir*.25f,h+dir*.25f,3,C(0xE0A828,al));line(h,h+u*.28f,2.4f,C(0x70141C,al));spot(h+u*.33f,.06f,C(0xFFD050,al));
}
static void fxBlades(P g,float t,float a){
  float drop=clamp01((t-1.6f)/.18f);drop*=drop;
  addOn();disc(g,2.2f*ease(t/.3f),C(0xFF2030,a*.5f),C(0x800010,0));addOff();ring(g,1.7f*ease(t/.3f),.06f,0xFF2840,a);
  auto swords=[&](bool back){for(int i=0;i<10;i++){float show=ease((t-i*.06f)/.25f);if(show<=0)continue;
    float an=i*TAU/10+(t<1.6f?t:1.6f)*2.2f,r=1.05f+drop*.6f,z=(2.35f+(1-show)*1.5f)*(1-drop)-.12f*drop;
    P q=at(g,an,r,z),side={-sinf(an),cosf(an),0};if((depth(q)>depth(g+P{0,0,z}))!=back)continue;
    addOn();glow(q+P{0,0,.1f},q+P{0,0,1.1f},1.6f,0xFF2030,a*.5f);if(drop>0&&drop<1)glow(q,q+P{0,0,2},2,0xFF6060,a);addOff();
    sword(q,side,a*show);}};
  swords(true);
  // korban gemetar di tengah lingkaran, runtuh saat pedang menghantam
  {Look L;L.flail=.12f*clamp01((t-.4f)*2);L.tint=mixU(0xFFFFFF,0xFF7070,(t-.5f));L.brk=1.78f;L.wave=.35f;
   L.glow=t>1.78f?1-clamp01((t-1.78f)*3):0;L.glowRgb=0xFF5050;victim(g,t,a,L);}
  swords(false);
  if(t<1.6f){addOn();band(g,1.05f,.05f,2.9f,C(0xFF3040,a));addOff();}
  if(t>1.78f){float u=t-1.78f;ring(g,1.6f+ease(u/.6f)*3,.1f,0xFF3040,a*(1-clamp01(u/1.1f)));
    addOn();for(int i=0;i<60;i++){P d=at({0,0,0},rnd(i)*TAU,1,0);float sp=2+rnd(i+1)*4;P q=g+d*(1.5f+sp*u*.6f)+P{0,0,(2+rnd(i+2)*3)*u-4*u*u};if(q.z<g.z)continue;line(q,q+d*.22f,1.4f,C(0xFFA050,a*(1-clamp01(u))));}
    if(u<.2f)spot(g+P{0,0,.6f},3,C(0xFFD0D0,1-u*5));addOff();}
}
static void fxDragon(P g,float t,float a){
  float gr=ease(t/.4f);
  addOn();disc(g,2.6f*gr,C(0x20FF40,a*.5f),C(0x006020,0));addOff();
  ring(g,2.0f*gr,.09f,0x40FF50,a);ring(g,1.2f*gr,.04f,0xC0FF40,a);
  for(int i=0;i<18;i++){float an=i*TAU/18+t*.6f;flame(at(g,an,1.85f*gr,.05f),(.45f+.35f*fabsf(sinf(t*9+i*2.3f)))*gr,.14f,a);}
  // naga naik melilit korban, lalu menukik menyambar
  auto path=[&](float s){ // s = posisi kepala sepanjang jalur
    if(s<=1.6f){float u=clamp01(s/1.6f);return at(g,s*7.2f,1.15f-.35f*u,.1f+2.6f*u);}
    float u=clamp01((s-1.6f)/.45f);P a0=at(g,1.6f*7.2f,.8f,2.7f),up=g+P{0,0,4.1f},end=g+P{0,0,.8f};
    return lerp(lerp(a0,up,u),lerp(up,end,u),u);};
  float s=t-.25f;Mesh m;float fade=a*(1-clamp01((t-2.1f)/.35f));
  if(s>0&&fade>0){std::vector<P>p;for(int i=34;i>=0;i--){float q=s-i*.035f;if(q>0)p.push_back(path(q));}
    body(m,p,.2f,fade);if(p.size()>2)head(m,p.back(),path(s+.03f)-path(s-.03f),.34f,.35f+.65f*clamp01((t-1.6f)/.3f),fade);}
  float mid=depth(g+P{0,0,1});
  flush(m,mid);
  {Look L;L.flail=.25f*clamp01((t-.5f)*2);L.move={0,0,.35f*ease((t-.8f)/1.0f)};L.tint=mixU(0xFFFFFF,0x70FF70,(t-.5f)/1.2f);
   L.glow=.45f*clamp01((t-1.2f)/.8f);L.glowRgb=0x40FF30;L.brk=2.05f;L.wave=.2f;L.mode=1;victim(g,t,a,L);}
  flush(m,-1e9f,mid);
  if(s>0&&fade>0)for(int i=0;i<30;i+=2){float q=s-i*.04f;if(q>0)flame(path(q),.4f+.2f*sinf(t*14+i),.1f,fade*(1-i/32.f));}
  if(t>2.05f){float u=t-2.05f,k=1-clamp01(u/1.2f);
    ring(g,.8f+ease(u/.7f)*3.4f,.14f,0x60FF40,a*k);
    glow(g,g+P{0,0,6*ease(u/.2f)},9*k+1,0x30FF50,a*k);
    for(int i=0;i<26;i++){float an=rnd(i)*TAU,r=(.3f+rnd(i+1)*2.2f)*ease(u/.6f);flame(at(g,an,r,.05f),(.6f+rnd(i+2))*k,.18f*k,a*k);}
    if(u<.25f){addOn();spot(g+P{0,0,1},2.8f,C(0xD0FFD0,1-u*4));addOff();}}
  motes(g,50,2.0f,3.6f,t,0x90FF40,a,.05f);
}
// kelopak / serpih kecil yang berputar
static void petal(P q,float sz,float rot,U rgb,float al){
  sz*=gW;
  P a={cosf(rot)*sz,sinf(rot)*sz*.5f,sinf(rot*1.7f)*sz*.7f},b={-sinf(rot)*sz*.55f,cosf(rot)*sz*.3f,cosf(rot*1.3f)*sz*.55f};
  tri(q+a,q+b,q-b,C(0xFFFFFF,al),C(rgb,al),C(rgb,al));tri(q-a*.7f,q+b,q-b,C(rgb,al*.8f),C(rgb,al),C(rgb,al));
}
// bulu sayap meruncing
static void feather(P root,P tip,float w,U in,U out,float al){
  P d=tip-root,n=unit(cross(d,P{0,1,0}),P{0,0,1})*(w*gW),mid=lerp(root,tip,.45f);
  tri(root,mid+n,tip,C(in,al),C(out,al*.8f),C(out,0));tri(root,tip,mid-n,C(in,al),C(out,0),C(out,al*.8f));
}
// petir bergerigi
static void bolt(P a,P b,int seed,float spread,float w,U rgb,float al){
  P prev=a;for(int i=1;i<=10;i++){P q=lerp(a,b,i/10.f);
    if(i<10)q=q+P{(rnd(seed+i)-.5f)*spread,(rnd(seed+i+40)-.5f)*spread,(rnd(seed+i+80)-.5f)*spread*.4f};
    glow(prev,q,w,rgb,al);prev=q;}
}
static void fxPhoenix(P g,float t,float a){
  float gr=ease(t/.5f),open=ease((t-.35f)/.8f),lift=ease((t-1.0f)/1.6f)*1.2f,flap=sinf(t*5.5f)*.28f;
  addOn();disc(g,2.6f*gr,C(0xFF7000,a*.55f),C(0xC01000,0));addOff();ring(g,2.0f*gr,.09f,0xFF9020,a);ring(g,1.1f*gr,.04f,0xFFE060,a);
  P back=g+P{0,.25f,1.3f+lift};
  addOn();for(int side=-1;side<=1;side+=2)for(int i=0;i<14;i++){float k=i/13.f,an=-.35f+k*1.75f+flap*(.4f+k),len=(1.1f+1.6f*sinf(k*2.6f+.3f))*open;
      P root=back+P{side*.1f,0,k*.25f},tip=root+P{side*cosf(an)*len,0,sinf(an)*len};
      feather(root,tip,.15f*open,0xFFD060,i&1?0xFF4000:0xFF8010,a*.62f);feather(root,lerp(root,tip,.55f),.08f*open,0xFFF0C0,0xFFB020,a*.35f);}
  for(int i=-3;i<=3;i++)feather(back,back+P{i*.22f+sinf(t*4+i)*.12f,0,-1.5f*open},.12f*open,0xFFD060,0xFF2000,a*.7f);
  addOff();
  {Look L;L.move={0,0,lift};L.tint=mixU(0xFFFFFF,0xFFA040,(t-.4f)/1.0f);L.glow=.7f*clamp01((t-.9f)/1.0f);L.glowRgb=0xFF6010;
   L.brk=2.0f;L.wave=.9f;L.mode=2;victim(g,t,a,L);}
  for(int i=0;i<60;i++){float u=fmodf(rnd(i)+t*(.5f+rnd(i+1)*.6f),1);
    flame(at(g,rnd(i+2)*TAU+u*3,(.3f+rnd(i+3)*1.3f)*gr,u*3.6f),.22f*(1-u),.05f*(1-u),a*(1-u),0xFF7010,0xFFE060,0xA02000);}
}
static void fxStorm(P g,float t,float a){
  float gr=ease(t/.45f);P sky=g+P{0,0,5.2f};
  addOn();disc(g,2.8f*gr,C(0x3080FF,a*.5f),C(0x001880,0));
  for(int i=0;i<22;i++)spot(at(sky,i*TAU/22+t*.8f,(.4f+rnd(i)*1.5f)*gr,sinf(t*2+i)*.2f),.55f,C(i&1?0x283878:0x4050A0,a*.3f));addOff();
  ring(g,2.1f*gr,.08f,0x50A0FF,a);ring(g,1.2f*gr,.04f,0xC0E8FF,a);
  float struck=t>1.9f?1-clamp01((t-1.9f)*2.5f):0;
  {Look L;L.flail=.45f*clamp01((t-.4f)*3);L.move={0,0,.5f*ease((t-.4f)/1.2f)};L.tint=mixU(0xFFFFFF,0x80B0FF,(t-.4f));
   L.glow=struck+((t>.45f&&rnd((int)(t*18))>.55f)?.8f:0);L.glowRgb=0xC0E0FF;L.brk=1.95f;L.wave=.15f;L.mode=1;victim(g,t,a,L);}
  if(t>.4f&&t<2.0f){int step=(int)(t*14);for(int i=0;i<3;i++)if(rnd(step*5+i)>.3f)
      bolt(at(sky,rnd(step+i*9)*TAU,1.2f,0),at(g,rnd(step*3+i)*TAU,rnd(step+i)*1.1f,.1f),step*13+i*101,.55f,1.1f,0x60B0FF,a*.9f);
    for(int i=0;i<5;i++){float an=t*9+i*1.3f;bolt(at(g,an,.55f,.2f+i*.38f),at(g,an+1.9f,.55f,.5f+i*.38f),step*7+i,.2f,.5f,0xA0E0FF,a*.8f);}}
  if(struck>0){bolt(sky+P{0,0,2},g,(int)(t*30),.8f,4.5f*struck+1,0x80C0FF,a*struck);ring(g,.6f+(t-1.9f)*7,.14f,0x90D0FF,a*struck);
    addOn();spot(g+P{0,0,.9f},2.6f,C(0xE0F0FF,a*struck*.9f));addOff();}
  motes(g,45,2.2f,3.5f,t*2,0x90D0FF,a,.04f);
}
static void fxSakura(P g,float t,float a){
  float gr=ease(t/.7f);
  addOn();disc(g,2.5f*gr,C(0xFF70B0,a*.45f),C(0x902060,0));
  P prev={0,0,0};for(int i=0;i<=80;i++){float an=i*TAU/80,r=(1.5f+.75f*fabsf(cosf(an*2.5f)))*gr;P q=at(g,an+t*.5f,r,.07f);
    if(i)line(prev,q,3,C(0xFF90C8,a*.9f));prev=q;}addOff();
  ring(g,1.2f*gr,.035f,0xFFC0E0,a);
  auto storm=[&](bool back){float mid=depth(g+P{0,0,1});for(int i=0;i<150;i++){float u=fmodf(rnd(i)+t*(.22f+rnd(i+1)*.25f),1),an=rnd(i+2)*TAU+t*(2.2f+rnd(i+3))+u*5;
      P q=at(g,an,(.45f+u*1.3f+rnd(i+4)*.3f)*gr,u*3.3f+.05f);if((depth(q)>mid)!=back)continue;
      petal(q,.06f+rnd(i+5)*.07f,t*5+i,i%4?0xFF80C0:0xFFB8D8,a*gr*(1-u*u));}};
  storm(true);
  {Look L;float r=ease((t-.5f)/1.4f);L.move={0,0,.7f*r};L.spin=r*r*3;L.tint=mixU(0xFFFFFF,0xFF90C8,(t-.5f)/1.2f);
   L.glow=.45f*clamp01((t-1.1f));L.glowRgb=0xFF60B0;L.brk=1.8f;L.wave=1.0f;L.mode=2;victim(g,t,a,L);}
  storm(false);
  if(t>1.8f)for(int i=0;i<70;i++){float u=t-1.8f-rnd(i)*.8f;if(u<0||u>1.2f)continue;
    P q=at(g+P{0,0,.8f+rnd(i+1)*1.4f},rnd(i+2)*TAU+u*3,.2f+u*(.8f+rnd(i+3)),u*(.4f+rnd(i+4)));petal(q,.09f,u*7+i,0xFF70B8,a*(1-u/1.2f));}
}
#include "fx2.h"
#include "fx3.h"
#include "fx4.h"
#include "fx5.h"
typedef void(*FxFn)(P,float,float);
static const int NFX=39,NKLASIK=24,NFUTUR=32,IANGEL=14; // 24..31 finisher, 32..38 futuristik
static const FxFn FX[NFX]={fxLaser,fxChains,fxPyramid,fxCube,fxSpirit,fxEclipse,fxGem,fxBlades,fxDragon,fxPhoenix,fxStorm,fxSakura,
  fxGhostPull,fxRope,fxAngel,fxReaper,fxHands,fxPortal,fxUfo,fxGrave,fxMeteor,fxTornado,fxIce,fxFireworks,
  fxWhale,fxForge,fxHourglass,fxPuppet,fxTrain,fxOrbital,fxLotus,fxOrigami,
  fxMecha,fxSingularity,fxDecompile,fxDrones,fxSlash,fxWarp,fxFiringSquad};
static const char*NAMES[NFX]={"Laser Neon","Rantai Api","Piramida Emas","Kubus Neon","Arwah","Gerhana","Permata","Mahkota Pedang","Naga Giok","Phoenix","Badai Petir","Badai Sakura",
  "Tarikan Hantu","Jerat Tali","Cabut Nyawa","Malaikat Maut","Tangan Neraka","Portal Void","Diculik UFO","Batu Nisan","Meteor","Tornado","Beku Es","Kembang Api",
  "Paus Langit","Palu Penempa","Jam Pasir","Sang Dalang","Kereta Arwah","Serangan Orbit","Teratai Kristal","Bangau Kertas",
  "Mecha Algojo","Singularitas","Dekompilasi","Kawanan Drone","Tebasan Neon","Gerbang Warp","Regu Eksekusi"};
static const U TINT[NFX]={0xF060FF,0xFF5020,0xFFC030,0x50A0FF,0xB070FF,0x8040F0,0x30E070,0xFF3848,0x50F040,0xFF8020,0x60B0FF,0xFF80C0,
  0x80FFD0,0xE0B060,0xFFE060,0xB050FF,0xFF4020,0x9040FF,0x60FFB0,0xA0C0D8,0xFF7020,0xB0E0F0,0x80D8FF,0xFFD040,
  0x40C0FF,0xFF8020,0xFFD060,0xFF4060,0x40FFB0,0x40D0FF,0xD080FF,0xFF90B0,
  0xFF7030,0xC060FF,0x30FFB0,0x40C0FF,0xFF3080,0x60B0FF,0xFF9040};

// ---- efek senjata. h = tangan, tip = ujung laras
static const int NWFX=12;
static const char*WNAMES[NWFX]={"Mati","Api","Petir","Neon","Es","Galaksi","Naga Giok","Phoenix","Sakura","Aurora","Cyber","Void"};
// h = pangkal senjata, tip = ujung laras, shot = detik sejak tembakan terakhir
static void dragonGun(P h,P tip,float t,float shot){
  P d=tip-h;float len=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);P f=d*(1/len),s=unit(cross(P{0,0,1},f),P{0,1,0}),u=cross(f,s);s=s*gR;u=u*gR;
  float kick=shot<.35f?1-shot/.35f:0;
  Mesh m;std::vector<P>p;
  for(int i=0;i<=30;i++){float q=i/30.f,an=q*TAU*2.2f-t*1.5f,r=.075f-.02f*q;   // ekor di belakang popor, leher di laras
    p.push_back(lerp(h-f*.3f,tip-f*.05f,q)+s*(cosf(an)*r)+u*(sinf(an)*r*1.15f));}
  body(m,p,.038f*(1+(gW-1)*.6f),1);
  head(m,tip-f*.05f+u*.02f,f,.13f*(1+(gW-1)*.45f),.3f+kick*.7f,1);
  flush(m);
  addOn();P core=lerp(h,tip,.28f);spot(core,.07f+.012f*sinf(t*6),C(0x40FF60,.55f));spot(core,.022f,C(0xF0FFE0,.95f));addOff();
  for(int i=0;i<14;i++){float q=fmodf(rnd(i)+t*.35f,1),life=fmodf(rnd(i+1)+t*1.8f,1);
    flame(lerp(h-f*.2f,tip,q)+s*((rnd(i+2)-.5f)*.14f)+P{0,0,.05f+life*.14f},(.09f+.07f*rnd(i+3))*(1-life),.022f*(1-life),.9f);}
  if(shot<.45f){float x=shot/.45f,k=1-x;P mz=tip+f*.12f;   // semburan api hijau saat menembak
    addOn();spot(mz,.3f*k+.05f,C(0x60FF50,k));spot(mz,.12f*k,C(0xFFFFFF,k));
    for(int i=0;i<22;i++){float an=rnd(i)*TAU,sp=.15f+rnd(i+1)*.5f,go=(.4f+rnd(i+2)*1.4f)*ease(x);
      P dir=unit(f+s*(cosf(an)*sp)+u*(sinf(an)*sp),f);line(mz+dir*(go*.6f),mz+dir*go,2.2f*k,C(i&1?0x80FF30:0x20E860,k));}
    P prev={0,0,0};for(int i=0;i<=20;i++){float an=i*TAU/20,r=.05f+.4f*ease(x);P q=mz+f*(.35f*x)+s*(cosf(an)*r)+u*(sinf(an)*r);
      if(i)line(prev,q,3*k,C(0xA0FF60,k));prev=q;}
    addOff();}
}
// ledakan laras saat menembak
static void burst(P tip,P f,P s,P u,U rgb,float shot){
  if(shot>=.45f)return;float x=shot/.45f,k=1-x;P mz=tip+f*.06f;
  addOn();spot(mz,.24f*k+.03f,C(rgb,k));spot(mz,.09f*k,C(0xFFFFFF,k));
  for(int i=0;i<18;i++){float an=rnd(i)*TAU,sp=.15f+rnd(i+1)*.55f,go=(.3f+rnd(i+2)*1.2f)*ease(x);
    P dir=unit(f+s*(cosf(an)*sp)+u*(sinf(an)*sp),f);line(mz+dir*(go*.6f),mz+dir*go,2*k,C(rgb,k));}
  for(int w=0;w<2;w++){float e=ease(x-w*.18f);if(e<=0)continue;P prev={0,0,0};
    for(int i=0;i<=24;i++){float an=i*TAU/24,r=.03f+.34f*e;P q=mz+f*(.3f*e)+s*(cosf(an)*r)+u*(sinf(an)*r);if(i)line(prev,q,2.6f*k,C(rgb|0x404040,k));prev=q;}}
  addOff();
}
// efek 7..11: Phoenix, Sakura, Aurora, Cyber, Void
static void fancyGun(int id,P h,P tip,float t,float shot){
  P d=tip-h;float len=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);P f=d*(1/len),s=unit(cross(P{0,0,1},f),P{0,1,0}),u=cross(f,s),mid=lerp(h,tip,.45f);s=s*gR;u=u*gR;
  float kick=shot<.4f?1-shot/.4f:0;U main_=0xFF8020;
  if(id==7){addOn();float flap=sinf(t*4.2f)*.25f+kick*.5f;
    for(int side=-1;side<=1;side+=2)for(int i=0;i<10;i++){float k=i/9.f,an=.15f+k*1.25f+flap*(.3f+k),l=.16f+.26f*sinf(k*2.5f+.35f);
      P root=mid-f*(k*.1f)+s*(side*.03f),end=root+s*(side*cosf(an)*l*.6f)+u*(sinf(an)*l*.85f)-f*(cosf(an)*l*1.1f);
      feather(root,end,.028f,0xFFD060,i&1?0xFF3800:0xFF8010,.6f);}
    for(int b=-1;b<=1;b++){P prev=h;for(int i=1;i<=14;i++){float q=i/14.f;P p=h-f*(q*.45f)+u*(sinf(t*6-q*5+b)*.05f*q+b*.05f*q)+s*(cosf(t*5-q*4+b*2)*.05f*q);
        line(prev,p,3*(1-q),C(0xFF7010,.9f*(1-q)));prev=p;}}
    for(int i=0;i<26;i++){float q=fmodf(rnd(i)+t*(.5f+rnd(i+1)*.5f),1);spot(lerp(h,tip,rnd(i+2))+s*((rnd(i+3)-.5f)*.25f)+P{0,0,q*.35f},.014f*(1-q),C(0xFFC040,1-q));}
    addOff();}
  else if(id==8){main_=0xFF80C0;
    for(int i=0;i<30;i++){float q=fmodf(rnd(i)+t*(.12f+rnd(i+1)*.12f),1),an=rnd(i+2)*TAU+t*(1.6f+rnd(i+3))+q*4,r=.07f+rnd(i+4)*.1f+kick*.12f;
      float al=sinf(q*3.14159f);petal(lerp(h-f*.15f,tip+f*.1f,q)+s*(cosf(an)*r)+u*(sinf(an)*r),.022f+rnd(i+5)*.018f,t*4+i,i%3?0xFF80C0:0xFFC0E0,al);}
    addOn();for(int b=0;b<2;b++){P prev={0,0,0};for(int i=0;i<=40;i++){float q=i/40.f,an=q*TAU*1.5f-t*3+b*3.14159f,r=.085f*sinf(q*3.14159f)+.01f;
        P p=lerp(h,tip,q)+s*(cosf(an)*r)+u*(sinf(an)*r);if(i)line(prev,p,1.8f,C(0xFF90C8,.8f*sinf(q*3.14159f)));prev=p;}}addOff();}
  else if(id==9){main_=0x40FFC0;static const U pal[3]={0x30FF90,0x30D0FF,0xA060FF};addOn();
    for(int b=0;b<3;b++){P pa={0,0,0},pb={0,0,0};ImU32 pc=0;for(int i=0;i<=36;i++){float q=i/36.f,env_=sinf(q*3.14159f),w=sinf(q*7-t*2.6f+b*2.1f);
        P base=lerp(h-f*.2f,tip+f*.15f,q)+s*(w*.09f*env_+(b-1)*.045f)+u*(.04f+cosf(q*5-t*2+b)*.04f);
        P top=base+u*((.11f+.07f*sinf(q*11+t*4+b))*env_*(1+kick));ImU32 c=C(pal[b],.75f*env_);
        if(i){tri(pa,base,top,pc,c,C(pal[(b+1)%3],0));tri(pa,top,pb,pc,C(pal[(b+1)%3],0),C(pal[(b+1)%3],0));line(pa,base,1.2f,c);}
        pa=base;pb=top;pc=c;}}
    for(int i=0;i<18;i++){float q=fmodf(rnd(i)+t*.3f,1);spot(lerp(h,tip,rnd(i+1))+s*((rnd(i+2)-.5f)*.3f)+u*(q*.3f),.008f,C(0xD0FFF0,sinf(q*3.14159f)));}addOff();}
  else if(id==10){main_=0x00E8FF;addOn();
    for(int k=0;k<4;k++){float q=fmodf(k*.25f+t*.22f,1),r=(.075f+.02f*(k&1))*(1+kick*.8f),al=sinf(q*3.14159f),spin=t*(k&1?-3.f:2.2f);P c=lerp(h,tip+f*.1f,q),prev={0,0,0};
      for(int i=0;i<=36;i++){float an=i*TAU/36+spin;P p=c+s*(cosf(an)*r)+u*(sinf(an)*r);
        if(i&&(i/4)%3!=2){line(prev,p,1.7f,C(k&1?0xFF30C0:0x00E8FF,al));}if(i%9==0)spot(p,.008f,C(0xFFFFFF,al));prev=p;}}
    float scan=.5f+.5f*sinf(t*2.4f);P c=lerp(h,tip,scan);quad(c-s*.06f-u*.07f,c+s*.06f-u*.07f,c+s*.06f+u*.09f,c-s*.06f+u*.09f,C(0x00C0FF,.22f));
    line(c-u*.07f,c+u*.09f,1.4f,C(0xC0FFFF,.9f));line(h+u*.08f,tip+u*.08f,.7f,C(0x00E8FF,.55f));
    for(int i=0;i<16;i++){float q=fmodf(rnd(i)+t*.5f,1);P p=lerp(h,tip,rnd(i+1))+u*(.05f+q*.25f)+s*((rnd(i+2)-.5f)*.18f);float z=.009f;
      quad(p+P{0,0,z},p+s*z,p-P{0,0,z},p-s*z,C(0x40F0FF,1-q));}addOff();}
  else{main_=0xA040FF;addOn();
    spot(mid,.2f+.02f*sinf(t*5),C(0x7010E0,.55f));addOff();spot(mid,.055f,C(0x08000F,1));addOn();
    for(int i=0;i<48;i++){float an=i*TAU/48,bn=(i+1)*TAU/48,r=.085f;line(mid+f*(cosf(an)*r*1.5f)+s*(sinf(an)*r)+u*(sinf(an)*r*.45f),
        mid+f*(cosf(bn)*r*1.5f)+s*(sinf(bn)*r)+u*(sinf(bn)*r*.45f),1.6f,C(0xD090FF,.55f+.45f*sinf(an*2-t*6)));}
    for(int i=0;i<34;i++){float q=fmodf(rnd(i)+t*(.45f+rnd(i+1)*.4f),1),r=(1-q)*(.18f+rnd(i+2)*.22f),an=rnd(i+3)*TAU+q*7;
      P a0=mid+f*(cosf(an)*r*1.6f)+u*(sinf(an)*r),a1=mid+f*(cosf(an-.45f)*r*1.85f)+u*(sinf(an-.45f)*r*1.15f);line(a0,a1,1.3f,C(i%3?0xB060FF:0xFF60D0,q));}
    for(int i=0;i<2;i++){float q=fmodf(t*.9f+i*.5f,1);P prev={0,0,0};for(int j=0;j<=28;j++){float an=j*TAU/28;P p=lerp(mid,tip,q)+s*(cosf(an)*.1f*q)+u*(sinf(an)*.1f*q);
          if(j)line(prev,p,1,C(0x8040FF,1-q));prev=p;}}
    addOff();}
  burst(tip,f,s,u,main_,shot);
}
static void weaponOne(int id,P h,P tip,float t,bool firing,float shot){
  P d=tip-h;float l=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);if(id<1||id>=NWFX||l<.05f)return;
  if(id==6){dragonGun(h,tip,t,shot);return;}
  if(id>6){fancyGun(id,h,tip,t,shot);return;}
  P s1={-d.y,d.x,0};float n=sqrtf(s1.x*s1.x+s1.y*s1.y);s1=n>.001f?s1*(1/n):P{1,0,0};
  P s2={(d.y*s1.z-d.z*s1.y)/l,(d.z*s1.x-d.x*s1.z)/l,(d.x*s1.y-d.y*s1.x)/l};
  s1=s1*gR;s2=s2*gR;
  auto orbit=[&](float u,float an,float r){return lerp(h,tip,u)+s1*(cosf(an)*r)+s2*(sinf(an)*r);};
  U main_=0xFF8020;
  if(id==1){addOn();for(int i=0;i<60;i++){float u=fmodf(rnd(i)+t*(1.2f+rnd(i+1)),1);
      P q=orbit(rnd(i+2),rnd(i+3)*TAU,.035f)+P{sinf(t*8+i)*.02f,0,u*.2f};spot(q,.045f*(1-u)+.008f,C(u<.35f?0xFFD040:0xFF4008,1-u));}addOff();}
  else if(id==2){main_=0x50B0FF;int f=(int)(t*16);for(int b=0;b<3;b++){P prev=h;for(int i=1;i<=9;i++){int r=f*31+b*11+i;
      P q=i==9?tip:orbit(i/9.f,rnd(r)*TAU,.03f+rnd(r+5)*.09f);glow(prev,q,.7f,main_,.9f);prev=q;}}}
  else if(id==3){main_=0x30FFB0;glow(h,tip,1.6f,main_,.8f);for(int b=0;b<2;b++){P prev=orbit(0,t*7+b*3.14159f,.08f);
      for(int i=1;i<=32;i++){P q=orbit(i/32.f,t*7+b*3.14159f+i*.6f,.08f);glow(prev,q,.6f,b?0xFF40C0:main_,.95f);prev=q;}}}
  else if(id==4){main_=0xA0E8FF;glow(h,tip,.9f,main_,.6f);
    for(int i=0;i<14;i++){P q=orbit((i+.5f)/14,i*2.4f,.045f);float z=.04f+rnd(i)*.06f;P up=q+P{0,0,z},dn=q-P{0,0,z*.5f},a1=q+s1*(z*.3f),a2=q-s1*(z*.3f);
      quad(up,a1,dn,a2,C(main_,.75f));line(up,a1,.6f,C(0xFFFFFF,.9f));line(up,a2,.6f,C(0xFFFFFF,.9f));}
    addOn();for(int i=0;i<30;i++){float u=fmodf(rnd(i+9)+t*.8f,1);spot(orbit(rnd(i),rnd(i+1)*TAU,.07f)-P{0,0,u*.3f},.012f,C(0xD0F8FF,1-u));}addOff();}
  else{main_=0xB060FF;addOn();for(int i=0;i<9;i++)spot(lerp(h,tip,i/8.f),.1f,C(0x6020C0,.3f));
      for(int i=0;i<50;i++){float an=t*(2+rnd(i)*3)+i;spot(orbit(rnd(i+1),an,.05f+rnd(i+2)*.09f),.012f+rnd(i+3)*.012f,C(i%3?0xC080FF:0xFF70D0,.95f));}addOff();
      for(int i=0;i<4;i++){float u=fmodf(t*1.4f+rnd(i),1);sparkle(orbit(rnd(i+4),i*1.7f,.1f),.07f*sinf(u*3.14159f),0xE0C0FF,.95f);}}
  if(firing){float f=.8f+.4f*rnd((int)(t*30));addOn();spot(tip,.17f*f,C(main_,.9f));addOff();sparkle(tip,.25f*f,main_,1);}
  P fw=d*(1/l);burst(tip,fw,s1,s2,main_,shot);
}
// lapisan tambahan untuk semua efek: inti menyala, percikan berekor, bara, cincin berjalan, sambaran
static void aura(int id,P h,P tip,float t){
  static const U COL[NWFX]={0,0xFF7010,0x3090FF,0x20FFA0,0x80D8FF,0x9040FF,0x30FF30,0xFF5008,0xFF50A8,0x30FFC0,0x00D8FF,0x9030FF};
  U col=COL[id];P d=tip-h;float len=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);P f=d*(1/len),s=unit(cross(P{0,0,1},f),P{0,1,0}),u=cross(f,s);s=s*gR;u=u*gR;
  float pulse=.85f+.15f*sinf(t*7);
  line(h,tip,3.2f*pulse,C(col,.6f)); // warna pekat supaya tetap terlihat di latar terang
  addOn();
  line(h,tip,11*pulse,C(col,.12f));line(h,tip,5*pulse,C(col,.24f));line(h,tip,1.1f,C(col|0x808080,.45f));
  for(int i=0;i<=8;i++)spot(lerp(h,tip,i/8.f),.075f+.025f*sinf(t*5-i),C(col,.14f));
  for(int i=0;i<14*wDense;i++){float q=fmodf(rnd(i+200)+t*(.12f+rnd(i+201)*.25f),1),an=rnd(i+202)*TAU+t*(2.5f+rnd(i+203)*3)*(i&1?1:-1),r=.07f+rnd(i+204)*.13f,dir=i&1?1.f:-1.f;
    P prev={0,0,0};for(int k=0;k<6;k++){float b=an-dir*k*.22f;P p=lerp(h-f*.1f,tip+f*.1f,q)+s*(cosf(b)*r)+u*(sinf(b)*r);
      if(k)line(prev,p,2.2f*(1-k/6.f),C(col|(k<2?0x808080:0),sinf(q*3.14159f)*(1-k/6.f)));else spot(p,.008f,C(0xFFFFFF,sinf(q*3.14159f)));prev=p;}}
  for(int w=0;w<3;w++){float q=fmodf(t*.55f+w/3.f,1),r=.05f+.08f*sinf(q*3.14159f),al=sinf(q*3.14159f);P c=lerp(h,tip,q),prev={0,0,0};
    for(int i=0;i<=20;i++){float an=i*TAU/20;P p=c+s*(cosf(an)*r)+u*(sinf(an)*r);if(i)line(prev,p,1.8f,C(col,al*.85f));prev=p;}}
  addOff();
  for(int i=0;i<10*wDense;i++){float life=fmodf(rnd(i+300)+t*(.8f+rnd(i+301)),1);
    flame(lerp(h,tip,rnd(i+302))+s*((rnd(i+303)-.5f)*.14f)+P{0,0,life*.3f},.13f*(1-life),.028f*(1-life),.9f*(1-life),col,col|0x909090,col);}
  int step=(int)(t*12);if(rnd(step)>.55f)bolt(h,tip,step*31,.22f,.7f,col,.9f);
}
static void weaponFx(int id,P h,P tip,float t,bool firing,float shot=9){
  P d=tip-h;if(id<1||id>=NWFX||d.x*d.x+d.y*d.y+d.z*d.z<.0025f)return;
  gW=wThick;gR=1+(wThick-1)*.35f;aura(id,h,tip,t);
  int layers=id==6?1:wDense; // naga cukup satu
  for(int l=0;l<layers;l++){gR=(1+(wThick-1)*.35f)*(1+.42f*l);weaponOne(id,h,tip,t+l*1.37f,firing&&!l,l?9:shot);}
  gW=gR=1;
}
