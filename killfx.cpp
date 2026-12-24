// Pembuat script: Tristan (Nocturnall)
// KillFX 3 - efek eliminasi untuk GTA SA PC 1.0 US. Ctrl+L = menu
#define DIRECTINPUT_VERSION 0x0800
#include <windows.h>
#include <mmsystem.h>
#include <d3d9.h>
#include <dinput.h>
#include <math.h>
#include <stdio.h>
#include <stddef.h>
#include "imgui.h"
#include "imgui_impl_dx9.h"
#include "fx.h"
#include "snd.h"
#include "sky.h"

struct Cfg{int magic,sel;bool active,random,mine,self,text;int colorMode;float custom[3];float size,dur,vol,opa;int theme,word,orient,wfx;int wfxW[6],killW[6];float thick;int dense;float posX,posY,posZ;float speed,alpha;bool fig,ground,part,flash,cycle,streak;int maxFx;float txtY,txtSize,maxDist;unsigned pool;bool ghost;int cine;unsigned pool2;}; // wfxW/killW: per jenis senjata
static const Cfg DEF={0x3358464B,0,true,false,true,false,true,0,{.2f,1,.5f},1,1,.8f,.96f,0,0,4,1,{1,6,1,1,1,1},{-1,-1,-1,-1,-1,-1},2,2,0,0,0,1,1,true,true,true,false,false,true,8,.17f,1,150,0xFFFFFFFFu,true,1,0xFFFFFFFFu};
static const char*CATS[6]={"Desert Eagle","Shotgun","AK-47","M4","Sniper","Lainnya"};
static int catOf(int w){return w>=22&&w<=24?0:w>=25&&w<=27?1:w==30?2:w==31?3:w==33||w==34?4:5;}
static Cfg cfg=DEF;
struct Inst{P p;DWORD t0;int type;bool on;GhostP g;float rx,ry;bool live;}; // rx,ry = arah "kanan layar" saat efek muncul
// arah kanan kamera, diratakan ke tanah
static void camRight(float&x,float&y){const float*v=(const float*)0xB6FA2C;x=v[0]-.5f*v[2];y=v[4]-.5f*v[6];
  float l=sqrtf(x*x+y*y);if(l>.001f){x/=l;y/=l;}else{x=1;y=0;}}
// titik efek setelah digeser slider posisi
static P shifted(P o,float rx,float ry){return o+P{rx*cfg.posX-ry*cfg.posY,ry*cfg.posX+rx*cfg.posY,cfg.posZ};}
static Inst inst[8];static int ninst,kills,deaths;
static volatile bool menu=false;
static float mx,my;static int mdown;static DWORD lastDI;
static HWND hwnd;static WNDPROC oWnd;static ImFont*fBig,*fUi,*fHead;static float S=1;
static const int NWORD=8;
static const char*WORDS[NWORD]={"ELIMINADO","ELIMINATED","TERELIMINASI","WASTED","GG WP","RIP","TUMBANG","K.O."};
static int streakN;static DWORD streakAt;
// efek tambahan memakai ulang suara yang sudah ada
static bool inPool(int i){return ((i<32?cfg.pool:cfg.pool2)>>(i&31))&1;}
static int sndOf(int t){if(t==IANGEL)return 26;static const int m[12]={4,1,4,7,5,5,3,2,10,9,6,3};return t>=NKLASIK?t-12:t<12?t:m[t-12];} // finisher punya suara sendiri (12..19)
static float life(int type){return (type>=NKLASIK||type==IANGEL?5.f:type==7?3.4f:3.6f)*cfg.dur;}

static void saveCfg(){FILE*f=fopen("KillFX.cfg","wb");if(f){fwrite(&cfg,sizeof cfg,1,f);fclose(f);}skySave();}
static void loadCfg(){Cfg c=DEF;FILE*f=fopen("KillFX.cfg","rb");if(!f)return;
  size_t got=fread(&c,1,sizeof c,f);fclose(f);
  if(got<offsetof(Cfg,wfxW)||c.magic!=DEF.magic||c.sel<0||c.sel>=NFX||c.word<0||c.word>=NWORD)return;
  if(got<offsetof(Cfg,thick))for(int i=0;i<6;i++){c.wfxW[i]=c.wfx;c.killW[i]=-1;} // config versi lama
  if(!(c.thick>=1&&c.thick<=4))c.thick=DEF.thick;if(c.dense<1||c.dense>4)c.dense=DEF.dense;
  for(int i=0;i<6;i++){if(c.wfxW[i]<0||c.wfxW[i]>=NWFX)c.wfxW[i]=0;if(c.killW[i]<-1||c.killW[i]>=NFX)c.killW[i]=-1;}
  if(!(c.posX>=-5&&c.posX<=5))c.posX=0;if(!(c.posY>=-5&&c.posY<=5))c.posY=0;if(!(c.posZ>=-3&&c.posZ<=5))c.posZ=0;
  if(!(c.size>=.2f&&c.size<=3))c.size=1;
  if(!(c.speed>=.3f&&c.speed<=2.5f))c.speed=1;if(!(c.alpha>=.2f&&c.alpha<=1))c.alpha=1;if(c.maxFx<1||c.maxFx>8)c.maxFx=8;
  if(!(c.txtY>=.05f&&c.txtY<=.85f))c.txtY=.17f;if(!(c.txtSize>=.5f&&c.txtSize<=2))c.txtSize=1;if(!(c.maxDist>=20&&c.maxDist<=300))c.maxDist=150;
  cfg=c;}
static int curWeapon();
static float weaponLen(int w);
static BYTE*me();
static void spawn(P p,int type,BYTE*ped=0,GhostP g=GhostP(),bool live=false){
  if(!cfg.ghost)g=GhostP();else if(!g&&ped)g=grab(ped); // salinan karakter korban
  // kill effect khusus senjata yang dipakai (Naga Giok otomatis membawa kill effect naga)
  if(type<0&&ped!=me()){int w=curWeapon();if(weaponLen(w)>0){int c=catOf(w);if(cfg.killW[c]>=0)type=cfg.killW[c];else if(cfg.wfxW[c]==6)type=8;}}
  if(type<0){type=cfg.sel;
    if(cfg.random||cfg.cycle){int list[NFX],n=0;for(int i=0;i<NFX;i++)if(inPool(i))list[n++]=i;
      if(n){static unsigned next;type=list[(cfg.cycle?next++:GetTickCount()*2654435761u>>16)%n];}}}
  float rx,ry;camRight(rx,ry);
  inst[ninst++%8]={p,GetTickCount(),type,true,g,rx,ry,live};if(!live){playFx(sndOf(type),cfg.vol);
    if(ped!=me()){DWORD now=GetTickCount();streakN=now-streakAt<8000?streakN+1:1;streakAt=now;}}
  for(;;){int n=0,old=-1;for(int i=0;i<8;i++)if(inst[i].on){n++;if(old<0||inst[i].t0<inst[old].t0)old=i;}
    if(n<=cfg.maxFx)break;inst[old].on=false;}
}
// ---- game memory (1.0 US)
static BYTE*me(){return *(BYTE**)0xB6F5F0;}
static P pos(BYTE*e){BYTE*m=*(BYTE**)(e+0x14);return *(P*)(m?m+0x30:e+4);}
static bool dead(BYTE*p){int st=*(int*)(p+0x530);return *(float*)(p+0x540)<1||st==54||st==55;}
// ---- SA-MP: kill dibaca dari killfeed (pojok kanan atas)
#pragma pack(push,1)
struct KillEntry{char killer[25],victim[25];DWORD c1,c2;BYTE type;};
#pragma pack(pop)
static char myName[25];static bool sampOn;static char lastKiller[25];
static P aimPos;static DWORD aimT;static GhostP aimGhost;
static BYTE*aimPed;static DWORD aimPedT; // ped terakhir yang di depan crosshair saat menembak
static DWORD kfeedT; // kill terakhir yang sudah ditangani killfeed (cegah efek ganda)
// buang tag warna {RRGGBB}, spasi & tab dari nama pemain sebelum dibandingkan.
// server roleplay sering memakai nama berwarna, killfeed mencatat nama lengkap dengan tag-nya
static void cleanName(const char*src,char*dst,int n){int i=0;
  while(*src&&i<n-1){if(*src=='{'){const char*e=strchr(src,'}');if(e&&e-src<=7){src=e+1;continue;}}
    if(*src!=' '&&*src!='\t')dst[i++]=*src;src++;}
  dst[i]=0;}
static bool sameName(const char*a,const char*b){char x[52],y[52];cleanName(a,x,sizeof x);cleanName(b,y,sizeof y);
  return x[0]&&y[0]&&!_stricmp(x,y);}
static BYTE*killInfo(){
  BYTE*b=(BYTE*)GetModuleHandleA("samp.dll");if(!b)return 0;
  IMAGE_NT_HEADERS*nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);
  DWORD off;switch(nt->OptionalHeader.AddressOfEntryPoint){
    case 0x31DF13:off=0x21A0EC;break; // 0.3.7 R1
    case 0xCC4D0:off=0x26E8D0;break;  // R3-1
    case 0xCBCB0:off=0x26EA00;break;  // R4
    case 0xCBC90:off=0x26EB88;break;  // R5
    case 0xFDB60:off=0x2ACA18;break;  // 0.3.DL
    default:return 0;}
  return *(BYTE**)(b+off);
}
static void readName(){ // dari parameter "-n Nama", kalau tidak ada dari registry SA-MP
  const char*n=strstr(GetCommandLineA()," -n ");
  if(n){n+=4;while(*n==' '||*n=='"')n++;int i=0;while(n[i]&&n[i]!=' '&&n[i]!='"'&&i<24){myName[i]=n[i];i++;}myName[i]=0;return;}
  DWORD sz=sizeof myName-1;HKEY k;
  if(!RegOpenKeyExA(HKEY_CURRENT_USER,"Software\\SAMP",0,KEY_READ,&k)){RegQueryValueExA(k,"PlayerName",0,0,(BYTE*)myName,&sz);RegCloseKey(k);}
}
// ingat korban yang terakhir ada di dekat crosshair saat menembak
static void trackAim(float W,float H){
  BYTE*me_=me(),*pool=*(BYTE**)0xB74490;if(!me_||!pool||!(GetAsyncKeyState(VK_LBUTTON)&0x8000))return;
  BYTE*obj=*(BYTE**)pool,*fl=*(BYTE**)(pool+4);int n=*(int*)(pool+8);if(!obj||!fl)return;if(n>1024)n=1024;
  const float*v=(const float*)0xB6FA2C;float best=H*.15f;BYTE*hitPed=0;
  for(int i=0;i<n;i++){BYTE*p=obj+i*0x7C4;if((fl[i]&0x80)||p==me_)continue;P a=pos(p);
    float x=a.x*v[0]+a.y*v[4]+a.z*v[8]+v[12],y=a.x*v[1]+a.y*v[5]+a.z*v[9]+v[13],z=a.x*v[2]+a.y*v[6]+a.z*v[10]+v[14];
    if(z<1)continue;x=x/z*W;y=y/z*H;
    float d1=hypotf(x-W*.53f,y-H*.4f),d2=hypotf(x-W*.5f,y-H*.5f),d=d1<d2?d1:d2;
    if(d<best){best=d;hitPed=p;}
  }
  // korban yang sudah mati tidak menimpa data: yang disimpan pose terakhir selagi hidup
  if(!hitPed||dead(hitPed))return;
  aimPos=pos(hitPed);aimT=GetTickCount();aimPed=hitPed;aimPedT=aimT;
  static BYTE*last;static DWORD lastGrab;
  if(cfg.ghost&&(hitPed!=last||aimT-lastGrab>=150)){aimGhost=grab(hitPed);last=hitPed;lastGrab=aimT;}
}
static void detectSamp(){
  static KillEntry prev[5];static bool have=false;
  BYTE*ki=killInfo();sampOn=ki!=0;if(!ki){have=false;return;}
  KillEntry cur[5];memcpy(cur,ki+4,sizeof cur);
  if(have){int k=0;while(k<5&&memcmp(prev+k,cur,(5-k)*sizeof(KillEntry)))k++;
    for(int i=5-k;i<5;i++){
      memcpy(lastKiller,cur[i].killer,24);
      if(!sameName(lastKiller,myName))continue;
      kills++;BYTE*m=me();if(!cfg.active||!cfg.mine||!m)continue;
      P q=pos(m);
      if(aimT&&GetTickCount()-aimT<4000)q=aimGhost?aimGhost->at:aimPos;
      else{BYTE*mt=*(BYTE**)(m+0x14);if(mt){float*fw=(float*)(mt+0x10);q.x+=fw[0]*6;q.y+=fw[1]*6;}}
      bool aimed=aimT&&GetTickCount()-aimT<4000;
      spawn(q,-1,0,aimed?aimGhost:GhostP());kfeedT=GetTickCount();
    }
  }
  memcpy(prev,cur,sizeof cur);have=true;
}
static void detect(){
  static int ids[1024];static bool was[1024];static bool meWas=true;
  static float hp[1024];static DWORD hit[1024];
  BYTE*m=me(),*pool=*(BYTE**)0xB74490;if(!m||!pool)return;
  BYTE*obj=*(BYTE**)pool,*fl=*(BYTE**)(pool+4);int n=*(int*)(pool+8);if(!obj||!fl)return;if(n>1024)n=1024;
  bool md=dead(m);if(md&&!meWas&&cfg.self&&cfg.active)spawn(pos(m),-1,m);meWas=md;
  void*car=*(void**)(m+0x58C);
  for(int i=0;i<n;i++){
    BYTE*p=obj+i*0x7C4;if((fl[i]&0x80)||p==m){ids[i]=-1;continue;}
    bool d=dead(p);
    // catat kapan terakhir korban kena damage dari saya (atau mobil saya)
    void*by=*(void**)(p+0x764);bool byMe=by==m||(car&&by==car);float h=*(float*)(p+0x540);
    if(ids[i]!=fl[i])hit[i]=0;else if(byMe&&h<hp[i])hit[i]=GetTickCount();
    hp[i]=h;
    if(ids[i]==fl[i]&&d&&!was[i]&&cfg.active){
      deaths++;
      DWORD now_=GetTickCount();
      // kill dianggap milik saya jika: ped terakhir kena damage dari saya/mobil saya,
      // baru saja kena tembakan saya, atau saya menembak ke arahnya 4 detik terakhir
      bool aimHit=p==aimPed&&aimPedT&&now_-aimPedT<4000;
      bool mine=byMe||(hit[i]&&now_-hit[i]<5000)||aimHit;P q=pos(p),o=pos(m);
      float dist=(q.x-o.x)*(q.x-o.x)+(q.y-o.y)*(q.y-o.y);
      // killfeed tidak selalu muncul di server roleplay (dimatikan server, death via script,
      // versi samp.dll tidak dikenal), jadi deteksi ped tetap jalan walau SA-MP aktif.
      // kfeedT menahan 1.5 detik agar kill yang sudah ditangani killfeed tidak muncul dua kali
      bool kfeed=sampOn&&cfg.mine&&kfeedT&&now_-kfeedT<1500;
      if(mine)kills++;
      if((cfg.mine?mine&&!kfeed:dist<60*60)&&cfg.active)spawn(q,-1,p);
    }
    ids[i]=fl[i];was[i]=d;
  }
}
static void testKill(){
  BYTE*m=me();if(!m)return;P p=pos(m);BYTE*mt=*(BYTE**)(m+0x14);
  if(mt){float*fw=(float*)(mt+0x10);p.x+=fw[0]*6;p.y+=fw[1]*6;}
  spawn(p,cfg.sel,m); // tes memakai skin sendiri
}
static void banner(float t,float a,int type){
  char w[48];if(cfg.streak&&streakN>1)snprintf(w,sizeof w,"%s  x%d",WORDS[cfg.word],streakN);else snprintf(w,sizeof w,"%s",WORDS[cfg.word]);float pop=1+.7f*(1-clamp01(t/.18f));
  float sz=cam.h*.058f*cfg.txtSize*pop;V2 d=fBig->CalcTextSizeA(sz,9999,0,w);V2 p(cam.ox+(cam.w-d.x)/2,cam.oy+cam.h*cfg.txtY-d.y/2);
  for(int i=0;i<8;i++)dl->AddText(fBig,sz,V2(p.x+cosf(i*.785f)*2.5f*S,p.y+sinf(i*.785f)*2.5f*S),IM_COL32(0,0,0,(int)(150*a)),w);
  dl->AddText(fBig,sz,p,C(TINT[type]|0x606060,a),w);
  float lw=d.x*.7f*ease(t/.3f);dl->AddRectFilled(V2(cam.ox+cam.w/2-lw/2,p.y+d.y+3),V2(cam.ox+cam.w/2+lw/2,p.y+d.y+6*S),C(TINT[type],a));
}
static void drawWeapon(float t);
static void drawGame(float W,float H){
  dl=ImGui::GetBackgroundDrawList();cam={(const float*)0xB6FA2C,0,0,W,H};px=H/768;
  int top=-1;float tt=0,ta=0;DWORD now=GetTickCount();gDimUsed=false;gCine=cfg.cine!=0;
  for(auto&f:inst){if(!f.on)continue;float t=(now-f.t0)/1000.f*cfg.speed,T=life(f.type);if(t>=T){f.on=false;continue;}
    float a=clamp01((T-t)/.6f)*cfg.alpha;
    if(me()){P d=f.p-pos(me());if(d.x*d.x+d.y*d.y+d.z*d.z>cfg.maxDist*cfg.maxDist)continue;}
    if(cfg.flash&&!f.live&&t<.2f)dl->AddRectFilled(V2(0,0),V2(W,H),C(TINT[f.type],.35f*(1-t*5)));
    curGhost=f.g;org=shifted(f.p-P{0,0,1},f.rx,f.ry);scl=cfg.size;hueT=t;
    FX[f.type](org,t,a);addOff();if(!f.live&&(top<0||t<tt)){top=f.type;tt=t;ta=a;}}
  drawWeapon(now%100000/1000.f);
  scl=1;if(top>=0&&cfg.text){hueT=tt;banner(tt,ta,top);}
}
// ---- efek di senjata sendiri
static float weaponLen(int w){return w>=22&&w<=24?.3f:(w>=25&&w<=27)||w==30||w==31?.7f:w==28||w==29||w==32?.42f:(w>=33&&w<=38)?.85f:w>=2&&w<=8?.7f:0;}
static int curWeapon(){BYTE*m=me();if(!m||*(BYTE*)0xBA67A4)return 0;int slot=*(BYTE*)(m+0x718);return slot<13?*(int*)(m+0x5A0+slot*0x1C):0;}
static bool camPt(P a,V2&o,float&z){
  const float*v=cam.m;z=a.x*v[2]+a.y*v[6]+a.z*v[10]+v[14];if(z<.3f)return false;
  o=V2((a.x*v[0]+a.y*v[4]+a.z*v[8]+v[12])/z*cam.w,(a.x*v[1]+a.y*v[5]+a.z*v[9]+v[13])/z*cam.h);return true;
}
static void bodyOcc(BYTE*m){
  typedef void(__thiscall*BoneT)(void*,P*,unsigned,bool);BoneT bone=(BoneT)0x5E4280;
  // {tulang A, tulang B, radius meter}. Lengan bawah kanan sengaja tidak ikut.
  static const struct{int a,b;float r;}C_[]={{2,4,.17f},{4,5,.16f},{5,6,.11f},{6,6,.14f},{22,32,.11f},{22,23,.065f},
    {32,33,.065f},{33,34,.055f},{51,52,.095f},{52,53,.075f},{41,42,.095f},{42,43,.075f}};
  const float*v=cam.m;float focal=cam.w*sqrtf(v[0]*v[0]+v[4]*v[4]+v[8]*v[8]);nocc=0;
  for(auto&c:C_){P A,B;bone(m,&A,c.a,true);bone(m,&B,c.b,true);Occ o;
    if(!camPt(A,o.a,o.za)||!camPt(B,o.b,o.zb))continue;
    o.r=c.r*.75f*focal/((o.za+o.zb)/2);o.za-=c.r*.8f;o.zb-=c.r*.8f;occ[nocc++]=o;}
}
// arah laras = sumbu X matriks tangan kanan (game menempelkan model senjata ke matriks ini)
static bool handMatrix(BYTE*m,P&fwd,P&upv){
  BYTE*cl=*(BYTE**)(m+0x18);if(!ok(cl,0x10))return false;
  BYTE*h=((BYTE*(__cdecl*)(BYTE*))0x734A40)(cl);if(!ok(h,0x18))return false;
  int nb=*(int*)(h+4);const float*mat=*(const float**)(h+8);const int*node=*(const int**)(h+0x10);
  if(nb<1||nb>128||!ok(mat,nb*64)||!ok(node,nb*16))return false;
  for(int i=0;i<nb;i++)if(node[i*4]==24){const float*x=mat+i*16;fwd={x[0],x[1],x[2]};upv={x[8],x[9],x[10]};return true;}
  return false;
}
// tembakan terdeteksi dari peluru yang berkurang
static float sinceShot(BYTE*m,int w){
  static int lastW,lastAmmo;static DWORD at_;int slot=*(BYTE*)(m+0x718);if(slot>=13)return 9;
  int ammo=*(int*)(m+0x5A0+slot*0x1C+0x0C);if(w==lastW&&ammo<lastAmmo)at_=GetTickCount();lastW=w;lastAmmo=ammo;
  return at_?(GetTickCount()-at_)/1000.f:9;
}
// siluet badan persis bentuk & pose karakter. false = model tidak terbaca (pakai kapsul cadangan)
static bool bodyMask(BYTE*m){
  maskW=0;GhostP g=grab(m);if(!g||!g->posed)return false;
  struct S{V2 p[3];float z[3];};static std::vector<S>v;v.clear();
  const P root=g->at-P{0,0,1};float x0=cam.w,y0=cam.h,x1=0,y1=0;
  for(auto&x:g->t){S o;bool vis=true;for(int j=0;j<3&&vis;j++)vis=camPt(root+x.p[j],o.p[j],o.z[j]);if(!vis)continue;
    for(int j=0;j<3;j++){x0=fminf(x0,o.p[j].x);y0=fminf(y0,o.p[j].y);x1=fmaxf(x1,o.p[j].x);y1=fmaxf(y1,o.p[j].y);}
    v.push_back(o);}
  x0=fmaxf(x0,0);y0=fmaxf(y0,0);x1=fminf(x1,cam.w);y1=fminf(y1,cam.h);
  if(v.empty()||x1<=x0||y1<=y0)return false;
  maskX=(int)x0;maskY=(int)y0;maskW=(int)((x1-maskX)/CELL)+1;maskH=(int)((y1-maskY)/CELL)+1;
  mask.assign((size_t)maskW*maskH,1e9f);
  for(auto&o:v)maskTri(o.p[0],o.p[1],o.p[2],o.z[0],o.z[1],o.z[2]);
  maskBuild();
  return true;
}
struct Gun{P a,b;int w;float shot;bool firing,held;};
// model objek senjata -> nomor senjata
static int modelWeapon(int id){
  static const int T_[][2]={{346,22},{347,23},{348,24},{349,25},{350,26},{351,27},{352,28},{353,29},{355,30},{356,31},{357,33},{358,34},{372,32}};
  for(auto&x:T_)if(x[0]==id)return x[1];return 0;
}
static float barrel(int w){return w<=24?.3f:w==26?.45f:w==25||w==27?.68f:w==30||w==31?.62f:w==33||w==34?.85f:.4f;}
static int nearIds[12],nNear;static char onBody[96]="-"; // untuk info di menu
// garis senjata dihitung dari bentuk modelnya (sumbu terpanjang mesh), jadi pas di posisi & putaran apa pun
static void meshAtomic(BYTE*at_,std::vector<P>&v,P&xAxis){
  if(!ok(at_,0x50)||!(at_[2]&4))return;BYTE*frame=*(BYTE**)(at_+4),*ge=*(BYTE**)(at_+0x18);if(!ok(frame,0x90)||!ok(ge,0x60))return;
  int nt=*(int*)(ge+0x10),nv=*(int*)(ge+0x14);WORD*tr=*(WORD**)(ge+0x2C);BYTE*mt=*(BYTE**)(ge+0x5C);
  if(nt<1||nt>20000||nv<3||nv>20000||!ok(tr,nt*8)||!ok(mt,0x18))return;const P*vs=*(const P**)(mt+0x14);if(!ok(vs,nv*12))return;
  const float*l=(const float*)(frame+0x50);if(v.empty())xAxis={l[0],l[1],l[2]};
  for(int i=0;i<nt;i++){WORD*w=tr+i*4;if(w[0]<nv&&w[1]<nv&&w[2]<nv)for(int j=0;j<3;j++)v.push_back(xf(l,vs[w[j]]));}
}
static bool meshLine(BYTE*rw,int w,P&A,P&B){
  if(!ok(rw,0x10))return false;static std::vector<P>v;v.clear();P x={1,0,0};
  if(rw[0]==1)meshAtomic(rw,v,x);
  else if(rw[0]==2){BYTE*head=rw+8,*ln=*(BYTE**)head;for(int k=0;k<8&&ln!=head&&ok(ln,4);k++,ln=*(BYTE**)ln)meshAtomic(ln-0x40,v,x);}
  if(v.size()<6)return false;x=unit(x,P{1,0,0});
  P c={0,0,0};float area=0;
  for(size_t i=0;i+2<v.size();i+=3){P n=cross(v[i+1]-v[i],v[i+2]-v[i]);float a=sqrtf(n.x*n.x+n.y*n.y+n.z*n.z);c=c+(v[i]+v[i+1]+v[i+2])*(a/3);area+=a;}
  if(area<=0)return false;c=c*(1/area);
  P f=x;
  if(!(w<=24||w==28||w==32)){ // pistol: pakai sumbu model, gagangnya membuat sumbu terpanjang miring
    for(int it=0;it<12;it++){P s={0,0,0};
      for(size_t i=0;i+2<v.size();i+=3){P n=cross(v[i+1]-v[i],v[i+2]-v[i]);float a=sqrtf(n.x*n.x+n.y*n.y+n.z*n.z);
        for(int j=0;j<3;j++){P d=v[i+j]-c;s=s+d*((d.x*f.x+d.y*f.y+d.z*f.z)*a);}}
      f=unit(s,x);}
    float dt=f.x*x.x+f.y*x.y+f.z*x.z;if(dt<0){f=f*-1;dt=-dt;}if(dt<.6f)f=x;}
  float lo=1e9f,hi=-1e9f;for(const P&p:v){P d=p-c;float t=d.x*f.x+d.y*f.y+d.z*f.z;lo=fminf(lo,t);hi=fmaxf(hi,t);}
  if(!(hi-lo>.08f&&hi-lo<3))return false;
  A=c+f*lo;B=c+f*hi;return true;
}
// senjata yang ditaruh di badan = objek game (attached object SA-MP) bermodel senjata di dekat pemain
static int findAttached(BYTE*m,Gun*out,int max){
  nNear=0;onBody[0]=0;BYTE*pool=*(BYTE**)0xB7449C;if(!ok(pool,12))return 0;
  BYTE*obj=*(BYTE**)pool,*fl=*(BYTE**)(pool+4);int n=*(int*)(pool+8),found=0;if(n<1||n>20000||!ok(obj,4)||!ok(fl,n))return 0;
  P me_=pos(m);
  auto close_=[&](const float*x){float dx=x[12]-me_.x,dy=x[13]-me_.y,dz=x[14]-me_.z;return dx*dx+dy*dy+dz*dz<1.4f*1.4f;};
  for(int i=0;i<n;i++){if(fl[i]&0x80)continue;BYTE*e=obj+i*0x19C;if(!ok(e,0x24))continue;
    const float*mat=0;BYTE*rw=*(BYTE**)(e+0x18);
    if(ok(rw,8)){BYTE*frame=*(BYTE**)(rw+4);if(ok(frame,0x90)){const float*l=(const float*)(frame+0x50);if(close_(l))mat=l;}} // matriks yang dipakai untuk menggambar
    if(!mat){const float*p=*(const float**)(e+0x14);if(ok(p,64)&&close_(p))mat=p;}
    if(!mat)continue;
    int id=*(short*)(e+0x22),w=modelWeapon(id);
    if(!w){if(nNear<12)nearIds[nNear++]=id;continue;}
    if(found>=max)continue;
    P ma,mb;
    if(meshLine(rw,w,ma,mb)){out[found++]={ma,mb,w,9,false,false};
      if(strlen(onBody)<70){strcat(onBody,CATS[catOf(w)]);strcat(onBody,"  ");}continue;}
    P f={mat[0],mat[1],mat[2]},up={mat[8],mat[9],mat[10]},o={mat[12],mat[13],mat[14]};
    float sc=sqrtf(f.x*f.x+f.y*f.y+f.z*f.z);if(sc<.05f||sc>5)continue;
    float len=barrel(w)*sc,back=(w<=24?.04f:.2f)*sc;f=f*(1/sc);up=unit(up,P{0,0,1});o=o+up*(.05f*sc);
    out[found++]={o-f*back,o+f*len,w,9,false,false};
    if(strlen(onBody)<70){strcat(onBody,CATS[catOf(w)]);strcat(onBody,"  ");}
  }
  return found;
}
static void drawWeapon(float t){
  BYTE*m=me();if(!cfg.active||!m||*(BYTE*)0xBA67A4||dead(m))return;
  int w=curWeapon();
  if(w==34&&(GetAsyncKeyState(VK_RBUTTON)&0x8000))return; // sedang meneropong
  Gun guns[8];int n=0;float len=weaponLen(w);
  if(len>0){ // senjata di tangan
    typedef void(__thiscall*BoneT)(void*,P*,unsigned,bool);BoneT bone=(BoneT)0x5E4280;
    P elbow,hand;bone(m,&elbow,23,true);bone(m,&hand,24,true);
    P d=hand-elbow;float l=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);
    if(l>=.05f&&l<=1){d=d*(1/l);P a=hand,b=hand+d*(len+.08f);
      if(w>=22){P fwd,upv;if(handMatrix(m,fwd,upv)&&fwd.x*d.x+fwd.y*d.y+fwd.z*d.z>.3f){a=hand+upv*.06f;b=a+fwd*barrel(w);}}
      if(w>=22){P ma,mb; // model senjata di tangan (CPed::m_pWeaponObject)
        if(meshLine(*(BYTE**)(m+0x4F4),w,ma,mb)){P e=(ma+mb)*.5f-hand;if(e.x*e.x+e.y*e.y+e.z*e.z<.9f*.9f){a=ma;b=mb;}}}
      guns[n++]={a,b,w,sinceShot(m,w),(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0&&!menu,true};}
  }
  n+=findAttached(m,guns+n,8-n);
  bool any=false;for(int i=0;i<n;i++)any|=cfg.wfxW[catOf(guns[i].w)]!=0;
  if(!any)return;
  scl=1;org=pos(m);hueT=t;
  if(!bodyMask(m)){gunA=gunB=V2(0,0);gunZa=gunZb=0;bodyOcc(m);}
  for(int i=0;i<n;i++){Gun&g=guns[i];int id=cfg.wfxW[catOf(g.w)];
    if(!id||!camPt(g.a,gunA,gunZa)||!camPt(g.b,gunB,gunZb))continue;
    org=g.a;weaponFx(id,g.a,g.b,t+i*1.7f,g.firing,g.shot);}
  nocc=0;maskW=0;
}
// ---- menu
static int tab;static int skyPick=SK_SUN;
static const ImVec4 THEME[6]={{.55f,.36f,1,1},{.10f,.75f,.85f,1},{.95f,.30f,.55f,1},{1,.55f,.12f,1},{.20f,.78f,.40f,1},{.90f,.22f,.25f,1}};
static int cat=1;
static void weaponPreview(V2 p,V2 sz){
  static float mm[16]={0};float F=.92f,asp=sz.x/sz.y;
  memset(mm,0,sizeof mm);mm[0]=F;mm[4]=.5f;mm[5]=.5f;mm[6]=1;mm[9]=-F*asp;
  mm[12]=.5f*1.9f;mm[13]=.5f*1.9f;mm[14]=1.9f;
  dl=ImGui::GetWindowDrawList();V2 q(p.x+sz.x,p.y+sz.y);dl->AddRectFilled(p,q,IM_COL32(12,13,26,255),8*S);
  dl->PushClipRect(p,q,true);cam={mm,p.x,p.y,sz.x,sz.y};px=sz.y/240;scl=1;org={0,0,0};
  static const float back[6]={-.2f,-.55f,-.5f,-.5f,-.65f,-.35f},front[6]={.22f,.6f,.55f,.55f,.72f,.35f};
  float a=back[cat],b=front[cat];ImU32 k=IM_COL32(120,124,140,255),k2=IM_COL32(80,82,96,255);
  quad({a,0,.1f},{b,0,.1f},{b,0,0},{a,0,0},k);                                   // laras + badan
  quad({a,0,0},{a+.18f,0,0},{a+.08f,0,-.24f},{a-.02f,0,-.24f},k2);                // gagang
  if(cat==2||cat==3)quad({.05f,0,0},{.18f,0,0},{.24f,0,-.26f},{.12f,0,-.26f},k2); // magasin
  if(cat==4)quad({-.2f,0,.19f},{.2f,0,.19f},{.2f,0,.12f},{-.2f,0,.12f},k2);        // teropong
  float t=GetTickCount()%100000/1000.f;hueT=t;weaponFx(cfg.wfxW[cat],{a,0,.05f},{b+.04f,0,.05f},t,fmodf(t,1.6f)<.4f,fmodf(t,1.6f));
  addOff();dl->PopClipRect();
}
static void weaponPage(float w){
  ImGui::BeginGroup();float full=w-32*S;
  for(int i=0;i<6;i++){if(i%3)ImGui::SameLine(0,6*S);ImGui::PushID(300+i);
    bool on=cat==i;if(on)ImGui::PushStyleColor(ImGuiCol_Button,THEME[cfg.theme]);
    if(ImGui::Button(CATS[i],V2((full-12*S)/3,30*S)))cat=i;if(on)ImGui::PopStyleColor();ImGui::PopID();}
  ImGui::Spacing();ImGui::Text("Efek untuk %s",CATS[cat]);
  for(int i=0;i<NWFX;i++){if(i%3)ImGui::SameLine(0,6*S);ImGui::PushID(200+i);
    bool on=cfg.wfxW[cat]==i;if(on)ImGui::PushStyleColor(ImGuiCol_Button,THEME[cfg.theme]);
    if(ImGui::Button(WNAMES[i],V2((full-12*S)/3,28*S)))cfg.wfxW[cat]=i;if(on)ImGui::PopStyleColor();ImGui::PopID();}
  V2 p=ImGui::GetCursorScreenPos(),sz(full,140*S);weaponPreview(p,sz);ImGui::Dummy(sz);
  const char*kills_[NFX+1]={"Ikut pengaturan umum"};for(int i=0;i<NFX;i++)kills_[i+1]=NAMES[i];
  int sel=cfg.killW[cat]+1;ImGui::PushItemWidth(300*S);if(ImGui::Combo("Kill effect",&sel,kills_,NFX+1))cfg.killW[cat]=sel-1;
  ImGui::SliderFloat("Tebal efek",&cfg.thick,1,4,"%.1fx");ImGui::SliderInt("Kepadatan",&cfg.dense,1,4);wThick=cfg.thick;wDense=cfg.dense;ImGui::PopItemWidth();
  ImGui::RadioButton("Asli",&cfg.colorMode,0);ImGui::SameLine();ImGui::RadioButton("Warna saya",&cfg.colorMode,1);ImGui::SameLine();ImGui::RadioButton("Pelangi",&cfg.colorMode,2);
  ImGui::Text("Senjata di badan terdeteksi: %s",onBody[0]?onBody:"-");
  char ids[128]="";for(int i=0;i<nNear;i++){char b[12];sprintf(b,"%d ",nearIds[i]);strcat(ids,b);}
  ImGui::TextDisabled("Objek lain di badan (ID model): %s",ids[0]?ids:"-");
  ImGui::EndGroup();
}
static void preview(V2 p,V2 sz){
  static float m[16];float eye[3]={0,-9.5f,4.4f},f[3]={0,9.5f,-3.1f};float l=sqrtf(f[1]*f[1]+f[2]*f[2]);f[1]/=l;f[2]/=l;
  float r[3]={1,0,0},u[3]={0,-f[2],f[1]},F=.92f,asp=sz.x/sz.y;
  for(int i=0;i<3;i++){m[i*4]=F*r[i]+.5f*f[i];m[i*4+1]=-F*asp*u[i]+.5f*f[i];m[i*4+2]=f[i];}
  for(int k=0;k<3;k++)m[12+k]=-(eye[0]*m[k]+eye[1]*m[4+k]+eye[2]*m[8+k]);
  dl=ImGui::GetWindowDrawList();V2 q(p.x+sz.x,p.y+sz.y);
  dl->AddRectFilledMultiColor(p,q,IM_COL32(8,10,22,255),IM_COL32(8,10,22,255),IM_COL32(26,24,44,255),IM_COL32(26,24,44,255));
  dl->PushClipRect(p,q,true);cam={m,p.x,p.y,sz.x,sz.y};px=sz.y/520;scl=1;org={0,0,0};
  for(int i=-6;i<=6;i++){line({(float)i,-5,0},{(float)i,8,0},.8f,IM_COL32(120,120,170,60));line({-6,(float)i+1,0},{6,(float)i+1,0},.8f,IM_COL32(120,120,170,60));}
  line({-.35f,0,0},{.35f,0,0},2,IM_COL32(255,255,255,200));line({0,-.35f,0},{0,.35f,0},2,IM_COL32(255,255,255,200)); // tanda titik korban
  org=shifted({0,0,0},1,0);scl=cfg.size;
  static GhostP own;static DWORD ownT;if(cfg.ghost&&me()&&GetTickCount()-ownT>2000){own=grab(me());ownT=GetTickCount();}if(!cfg.ghost)own=GhostP();curGhost=own;
  if(!own){
  ImU32 k=IM_COL32(190,190,205,255);cap({0,0,.9f},{0,0,1.45f},.17f,k);spot({0,0,1.72f},.3f,k);spot({0,0,1.72f},.22f,k);
  for(int s=-1;s<=1;s+=2){cap({s*.14f,0,.9f},{s*.2f,0,0},.08f,k);cap({s*.22f,0,1.4f},{s*.45f,0,.9f},.07f,k);}
  }
  float T=life(cfg.sel),t=fmodf(GetTickCount()/1000.f*cfg.speed,T);hueT=t;
  gDimUsed=false;gCine=cfg.cine!=0;FX[cfg.sel](org,t,clamp01((T-t)/.6f)*cfg.alpha);addOff();scl=1;dl->PopClipRect();
  dl->AddRect(p,q,ImGui::GetColorU32(THEME[cfg.theme]),8*S);
}
static void toggle(const char*label,bool*v){
  V2 p=ImGui::GetCursorScreenPos();float h=20*S,w=38*S;
  if(ImGui::InvisibleButton(label,V2(245*S,h)))*v=!*v;
  ImDrawList*d=ImGui::GetWindowDrawList();d->AddRectFilled(p,V2(p.x+w,p.y+h),*v?ImGui::GetColorU32(THEME[cfg.theme]):IM_COL32(60,62,80,255),h/2);
  d->AddCircleFilled(V2(p.x+(*v?w-h/2:h/2),p.y+h/2),h/2-3*S,IM_COL32_WHITE);
  d->AddText(V2(p.x+w+10*S,p.y+(h-ImGui::GetFontSize())/2),IM_COL32(225,227,240,255),label);
}
static void optPage(float ws){
  const float full=ws-32*S;
  ImGui::PushItemWidth(full-150*S);
  ImGui::TextDisabled("ANIMASI");
  ImGui::SliderFloat("Kecepatan",&cfg.speed,.3f,2.5f,"%.2fx");
  ImGui::SliderFloat("Ketebalan warna",&cfg.alpha,.2f,1,"%.2f");
  ImGui::Checkbox("Tampilkan karakter korban",&cfg.ghost);
  ImGui::Checkbox("Sosok jiwa (kalau karakter tak ada)",&cfg.fig);
  ImGui::Checkbox("Lingkaran di tanah",&cfg.ground);
  ImGui::Checkbox("Partikel melayang",&cfg.part);
  ImGui::Checkbox("Kilat layar saat kill",&cfg.flash);
  {bool c=cfg.cine!=0;if(ImGui::Checkbox("Layar meredup saat finisher",&c))cfg.cine=c;}
  ImGui::Separator();ImGui::TextDisabled("PERFORMA");
  ImGui::SliderInt("Maks efek sekaligus",&cfg.maxFx,1,8);
  ImGui::SliderFloat("Jarak tampil",&cfg.maxDist,20,300,"%.0f m");
  ImGui::Separator();ImGui::TextDisabled("TULISAN");
  ImGui::Combo("Kata",&cfg.word,WORDS,NWORD);
  ImGui::SliderFloat("Besar tulisan",&cfg.txtSize,.5f,2,"%.2fx");
  ImGui::SliderFloat("Tinggi tulisan",&cfg.txtY,.05f,.85f,"%.2f");
  ImGui::Checkbox("Hitung beruntun (x2, x3)",&cfg.streak);
  ImGui::Separator();ImGui::TextDisabled("ACAK / GILIR");
  ImGui::Checkbox("Acak tiap kill",&cfg.random);ImGui::SameLine();ImGui::Checkbox("Gilir berurutan",&cfg.cycle);
  if(ImGui::BeginCombo("Pilih efek","daftar efek")){
    for(int i=0;i<NFX;i++){bool in=inPool(i);if(ImGui::Checkbox(NAMES[i],&in))(i<32?cfg.pool:cfg.pool2)^=1u<<(i&31);}
    ImGui::EndCombo();}
  if(ImGui::Button("Semua",V2(full/2-4*S,26*S)))cfg.pool=cfg.pool2=0xFFFFFFFFu;ImGui::SameLine();
  if(ImGui::Button("Kosongkan",V2(full/2-4*S,26*S)))cfg.pool=cfg.pool2=0;
  ImGui::PopItemWidth();
}
static bool liveOn=true;
static void posPage(float ws){
  const float full=ws-32*S;
  ImGui::TextDisabled("Geser slider, efek langsung berubah.");
  ImGui::PushItemWidth(full-120*S);
  ImGui::SliderFloat("Kiri / Kanan",&cfg.posX,-5,5,"%.2f m");
  ImGui::SliderFloat("Bawah / Atas",&cfg.posZ,-3,5,"%.2f m");
  ImGui::SliderFloat("Dekat / Jauh",&cfg.posY,-5,5,"%.2f m");
  ImGui::SliderFloat("Kecil / Gede",&cfg.size,.2f,3,"%.2fx");
  ImGui::PopItemWidth();
  if(ImGui::Button("Reset posisi & ukuran",V2(full,30*S))){cfg.posX=cfg.posY=cfg.posZ=0;cfg.size=1;}
  ImGui::Checkbox("Tampilkan terus di game (tanpa suara)",&liveOn);
  ImGui::Text("Efek: %s",NAMES[cfg.sel]);ImGui::SameLine(full-150*S);
  if(ImGui::ArrowButton("prev",ImGuiDir_Left))cfg.sel=(cfg.sel+NFX-1)%NFX;ImGui::SameLine();
  if(ImGui::ArrowButton("next",ImGuiDir_Right))cfg.sel=(cfg.sel+1)%NFX;
  V2 p=ImGui::GetCursorScreenPos(),sz(full,260*S);preview(p,sz);ImGui::Dummy(sz);
  if(ImGui::Button("TES DI GAME",V2(full,40*S))){menu=false;saveCfg();testKill();}
}
// efek contoh di depan pemain selama tab posisi terbuka
static void liveTick(){
  static DWORD until;static int sel=-1;
  bool want=menu&&tab==2&&liveOn&&me();
  if(!want){for(auto&f:inst)if(f.live)f.on=false;until=0;return;}
  DWORD now=GetTickCount();
  if(now<until&&sel==cfg.sel)return;
  for(auto&f:inst)if(f.live)f.on=false;
  BYTE*m=me();P p=pos(m);BYTE*mt=*(BYTE**)(m+0x14);
  if(mt){float*fw=(float*)(mt+0x10);p.x+=fw[0]*6;p.y+=fw[1]*6;}
  sel=cfg.sel;until=now+(DWORD)(life(sel)*1000/cfg.speed);spawn(p,sel,m,GhostP(),true);
}
static void skyPreset(int p){
  static const int P_[3][9]={{SK_SUN,SK_CLOUDS,SK_BIRDS,SK_BALLOON,SK_KITES,SK_JET,-1},
    {SK_MOON,SK_STARS,SK_SHOOT,SK_AURORA,SK_GALAXY,SK_SATURN,SK_LANTERN,-1},
    {SK_MOON,SK_SATURN,SK_ISLAND,SK_DRAGON,SK_WHALE,SK_BLIMP,SK_STARS,SK_AURORA,-1}};
  for(auto&s:sky.it)s.on=0;for(int i=0;i<9&&P_[p][i]>=0;i++)sky.it[P_[p][i]].on=1;sky.master=1;
}
static void skyPage(float ws){
  const float full=ws-32*S;
  bool master=sky.master!=0;if(ImGui::Checkbox("Aktifkan tambahan langit",&master))sky.master=master;
  ImGui::TextDisabled("Langit asli game tetap dipakai, aset ditambahkan di atasnya.");
  if(!skyHooked)ImGui::TextColored(ImVec4(1,.4f,.3f,1),"Hook langit gagal (butuh GTA SA 1.0 US / dipakai mod lain).");
  if(ImGui::Button("Siang Cerah",V2(full/3-5*S,27*S)))skyPreset(0);ImGui::SameLine();
  if(ImGui::Button("Malam Galaksi",V2(full/3-5*S,27*S)))skyPreset(1);ImGui::SameLine();
  if(ImGui::Button("Dunia Fantasi",V2(full/3-5*S,27*S)))skyPreset(2);
  ImGui::BeginChild("##skylist",V2(full,225*S),true);
  for(int i=0;i<NSKY;i++){ImGui::PushID(500+i);bool on=sky.it[i].on!=0;
    if(ImGui::Checkbox("##on",&on)){sky.it[i].on=on;if(on)skyPick=i;}
    ImGui::SameLine();if(ImGui::Selectable(SKY_NAMES[i],skyPick==i))skyPick=i;ImGui::PopID();}
  ImGui::EndChild();
  SkyItem&s=sky.it[skyPick];ImGui::TextColored(THEME[cfg.theme],"ATUR: %s",SKY_NAMES[skyPick]);
  bool clocked=(skyPick==SK_SUN&&sky.sunClock)||(skyPick==SK_MOON&&sky.moonClock);
  ImGui::PushItemWidth(full-130*S);
  if(skyPick==SK_SUN){bool v=sky.sunClock!=0;if(ImGui::Checkbox("Ikut jam game (terbit - tenggelam)",&v))sky.sunClock=v;}
  if(skyPick==SK_MOON){bool v=sky.moonClock!=0;if(ImGui::Checkbox("Ikut jam game (muncul malam)",&v))sky.moonClock=v;
    ImGui::SliderFloat("Fase bulan",&s.extra,0,1,"%.2f");}
  if(!clocked){
    if(skyPick!=SK_STARS){
      if(skyPick!=SK_SHOOT)ImGui::SliderFloat("Arah",&s.az,0,360,"%.0f derajat");
      ImGui::SliderFloat("Tinggi",&s.el,-5,85,"%.0f derajat");}
  }
  ImGui::SliderFloat("Ukuran##sky",&s.size,.2f,4,"%.2fx");
  ImGui::SliderFloat("Kecepatan##sky",&s.speed,0,4,"%.2fx");
  ImGui::SliderFloat("Terang",&s.alpha,.05f,1,"%.2f");
  int lo=1,hi=0;switch(skyPick){case SK_STARS:lo=50;hi=800;break;case SK_SHOOT:hi=15;break;case SK_AURORA:hi=6;break;case SK_CLOUDS:hi=30;break;
    case SK_BIRDS:hi=40;break;case SK_BALLOON:hi=8;break;case SK_UFO:hi=5;break;case SK_WHALE:hi=3;break;case SK_KITES:hi=10;break;
    case SK_LANTERN:hi=60;break;case SK_FIREWORK:hi=8;break;case SK_ISLAND:hi=6;break;}
  if(hi)ImGui::SliderInt("Jumlah",&s.count,lo,hi);
  ImGui::PopItemWidth();
  if(!clocked&&skyPick!=SK_STARS&&ImGui::Button("Taruh di arah kamera",V2(full,30*S))){float az,el;
    if(skyCameraDir(az,el)){skyPh[skyPick]=0;s.az=az;s.el=el<-5?-5:el>85?85:el;s.on=1;
      if(skyPick==SK_RAINBOW&&s.el<5)s.el=5;}}
  if(ImGui::Button("Reset aset ini",V2(full/2-4*S,27*S))){int on=s.on;s=SKYDEF.it[skyPick];s.on=on;skyPh[skyPick]=0;}ImGui::SameLine();
  if(ImGui::Button("Matikan semua",V2(full/2-4*S,27*S)))for(auto&x:sky.it)x.on=0;
}
static void drawMenu(float W,float H){
  ImGuiStyle&st=ImGui::GetStyle();ImVec4 ac=THEME[cfg.theme],dim=ac;dim.w=.45f;
  st.Colors[ImGuiCol_Button]=dim;st.Colors[ImGuiCol_ButtonHovered]=ac;st.Colors[ImGuiCol_ButtonActive]=ac;st.Colors[ImGuiCol_SliderGrab]=ac;st.Colors[ImGuiCol_SliderGrabActive]=ac;
  st.Colors[ImGuiCol_CheckMark]=ac;st.Colors[ImGuiCol_Border]=dim;st.Colors[ImGuiCol_HeaderHovered]=dim;st.Colors[ImGuiCol_Header]=dim;st.Colors[ImGuiCol_FrameBgHovered]=dim;
  static int lastTab=-1;V2 ws((tab?500:800)*S,tab==4?(740*S<H?740*S:H):710*S);ImGui::SetNextWindowSize(ws);ImGui::SetNextWindowPos(V2((W-ws.x)/2,(H-ws.y)/2),ImGuiCond_Once);
  ImGui::SetNextWindowBgAlpha(cfg.opa);
  ImGui::Begin("##kfx",0,ImGuiWindowFlags_NoDecoration|ImGuiWindowFlags_NoSavedSettings);
  {V2 wp=ImGui::GetWindowPos();if(lastTab!=tab){wp.x=tab?W-ws.x-10:(W-ws.x)/2;lastTab=tab;}
   wp.x=fmaxf(0,fminf(wp.x,W-ws.x));wp.y=fmaxf(0,fminf(wp.y,H-ws.y));ImGui::SetWindowPos(wp);} // jangan sampai terpotong
  ImGui::PushFont(fHead);ImGui::TextColored(ac,"KILLFX");ImGui::PopFont();ImGui::SameLine(0,14*S);ImGui::TextDisabled("by Tristan (Nocturnall)  |  Ctrl+L buka/tutup");
  ImGui::SameLine(ws.x-52*S);if(ImGui::Button("X",V2(36*S,28*S)))menu=false;
  ImGui::Separator();ImGui::Spacing();
  if(ImGui::Button("Efek Kill",V2(82*S,28*S)))tab=0;ImGui::SameLine();if(ImGui::Button("Efek Senjata",V2(108*S,28*S)))tab=1;
  ImGui::SameLine();if(ImGui::Button("Posisi & Ukuran",V2(128*S,28*S)))tab=2;ImGui::SameLine();if(ImGui::Button("Opsi",V2(56*S,28*S)))tab=3;
  ImGui::SameLine();if(ImGui::Button("Langit",V2(62*S,28*S)))tab=4;
  ImGui::Spacing();if(tab==1){weaponPage(ws.x);ImGui::End();return;}
  if(tab==2){posPage(ws.x);ImGui::End();return;}
  if(tab==3){optPage(ws.x);ImGui::End();return;}
  if(tab==4){skyPage(ws.x);ImGui::End();return;}
  ImGui::BeginGroup();
  ImGui::TextColored(ac,"PILIH EFEK");
  static int pg=-1;if(pg<0)pg=cfg.sel>=NFUTUR?2:cfg.sel>=NKLASIK;
  ImGui::RadioButton("Klasik",&pg,0);ImGui::SameLine();ImGui::RadioButton("Finisher",&pg,1);ImGui::SameLine();ImGui::RadioButton("Futuristik",&pg,2);
  const int first=pg==2?NFUTUR:pg?NKLASIK:0,last=pg==2?NFX:pg?NFUTUR:NKLASIK,kol=pg?2:3;
  for(int i=first;i<last;i++){if((i-first)%kol)ImGui::SameLine(0,6*S);ImGui::PushID(i);bool on=cfg.sel==i;
    if(on)ImGui::PushStyleColor(ImGuiCol_Button,ac);
    if(ImGui::Button(NAMES[i],V2((kol==2?213:140)*S,(pg?36:21)*S)))cfg.sel=i;
    if(on)ImGui::PopStyleColor();ImGui::PopID();}
  ImGui::Spacing();ImGui::TextColored(ac,"KAPAN MUNCUL");
  toggle("Plugin aktif",&cfg.active);toggle("Acak efek tiap kill",&cfg.random);toggle("Hanya kill saya",&cfg.mine);toggle("Saat saya mati",&cfg.self);toggle("Tulisan di layar",&cfg.text);
  ImGui::Spacing();ImGui::PushItemWidth(285*S);
  ImGui::SliderFloat("Ukuran",&cfg.size,.2f,3,"%.2fx");ImGui::SliderFloat("Durasi",&cfg.dur,.5f,2,"%.2fx");
  ImGui::SliderFloat("Volume",&cfg.vol,0,1,"%.2f");ImGui::SliderFloat("Latar menu",&cfg.opa,.4f,1,"%.2f");
  ImGui::PopItemWidth();ImGui::EndGroup();
  ImGui::SameLine(0,20*S);ImGui::BeginGroup();
  ImGui::TextColored(ac,"PRATINJAU  -  %s",NAMES[cfg.sel]);
  V2 p=ImGui::GetCursorScreenPos(),sz(328*S,250*S);preview(p,sz);ImGui::Dummy(sz);
  ImGui::RadioButton("Asli",&cfg.colorMode,0);ImGui::SameLine();ImGui::RadioButton("Warna saya",&cfg.colorMode,1);ImGui::SameLine();ImGui::RadioButton("Pelangi",&cfg.colorMode,2);
  ImGui::PushItemWidth(328*S);
  float h,s,v;ImGui::ColorConvertRGBtoHSV(cfg.custom[0],cfg.custom[1],cfg.custom[2],h,s,v);
  if(ImGui::SliderFloat("##hue",&h,0,.999f,"geser untuk warna")){cfg.colorMode=1;ImGui::ColorConvertHSVtoRGB(h,.85f,1,cfg.custom[0],cfg.custom[1],cfg.custom[2]);}
  ImGui::Combo("##word",&cfg.word,WORDS,NWORD);ImGui::PopItemWidth();
  if(ImGui::Button("TES DI GAME",V2(328*S,44*S))){menu=false;testKill();}
  if(ImGui::Button("Dengar suara",V2(160*S,28*S)))playFx(sndOf(cfg.sel),cfg.vol);ImGui::SameLine(0,8*S);
  if(ImGui::Button("Reset bawaan",V2(160*S,28*S)))cfg=DEF;
  ImGui::Text("Warna menu");
  for(int i=0;i<6;i++){ImGui::SameLine();ImGui::PushID(100+i);if(ImGui::ColorButton("c",THEME[i],ImGuiColorEditFlags_NoTooltip,V2(22*S,22*S)))cfg.theme=i;ImGui::PopID();}
  ImGui::Text("Kill sesi ini: %d  |  Mati terdeteksi: %d",kills,deaths);
  ImGui::Text("SA-MP: %s  |  Nama: %s",sampOn?"terbaca":"tidak terbaca",myName);
  ImGui::Text("Killer terakhir: %s",lastKiller);
  if(lastKiller[0]){ImGui::SameLine();if(ImGui::SmallButton("Itu saya"))strcpy(myName,lastKiller);}
  ImGui::EndGroup();ImGui::End();
}
// ---- hooks
typedef HRESULT(WINAPI*PresentT)(IDirect3DDevice9*,const RECT*,const RECT*,HWND,const RGNDATA*);
typedef HRESULT(WINAPI*ResetT)(IDirect3DDevice9*,D3DPRESENT_PARAMETERS*);
typedef HRESULT(WINAPI*GdsT)(IDirectInputDevice8A*,DWORD,LPVOID);
static PresentT oPresent;static ResetT oReset;static GdsT oGds;

static LRESULT CALLBACK wnd(HWND h,UINT m,WPARAM w,LPARAM l){
  if(menu&&m==WM_MOUSEWHEEL)ImGui::GetIO().AddMouseWheelEvent(0,(short)HIWORD(w)/120.f);
  if(menu){if(m==WM_KEYDOWN&&w==VK_ESCAPE){menu=false;saveCfg();return 0;}
    if(m==WM_KEYDOWN||m==WM_CHAR||m==WM_LBUTTONDOWN||m==WM_RBUTTONDOWN||m==WM_MOUSEWHEEL)return 0;}
  return CallWindowProcA(oWnd,h,m,w,l);
}
static void setup(IDirect3DDevice9*d){
  gDev=d;D3DDEVICE_CREATION_PARAMETERS cp;d->GetCreationParameters(&cp);hwnd=cp.hFocusWindow;if(!hwnd)hwnd=GetForegroundWindow();
  IDirect3DSurface9*bb;D3DSURFACE_DESC ds={};if(SUCCEEDED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb))){bb->GetDesc(&ds);bb->Release();}
  S=ds.Height/768.f;if(S<.75f)S=.75f;if(S>2)S=2;
  ImGui::CreateContext();ImGuiIO&io=ImGui::GetIO();io.IniFilename=0;
  auto font=[&](const char*f,float sz){char path[MAX_PATH];GetWindowsDirectoryA(path,MAX_PATH);strcat(path,"\\Fonts\\");strcat(path,f);
    ImFont*r=GetFileAttributesA(path)!=INVALID_FILE_ATTRIBUTES?io.Fonts->AddFontFromFileTTF(path,sz):0;
    if(!r){ImFontConfig c;c.SizePixels=(float)(int)(sz*.85f);r=io.Fonts->AddFontDefault(&c);}return r;};
  fUi=font("segoeui.ttf",17*S);fHead=font("segoeuib.ttf",28*S);fBig=font("impact.ttf",64*S);
  ImGuiStyle&st=ImGui::GetStyle();ImGui::StyleColorsDark();st.WindowRounding=14;st.FrameRounding=7;st.GrabRounding=7;st.WindowBorderSize=1.5f;st.WindowPadding=V2(16,14);st.ScaleAllSizes(S);
  st.Colors[ImGuiCol_WindowBg]=ImVec4(.055f,.06f,.10f,1);st.Colors[ImGuiCol_FrameBg]=ImVec4(.13f,.14f,.21f,1);
  ImGui_ImplDX9_Init(d);oWnd=(WNDPROC)SetWindowLongPtrA(hwnd,GWLP_WNDPROC,(LONG_PTR)wnd);
}
static void frame(IDirect3DDevice9*d){
  static bool ready,prevKey;if(!ready){setup(d);hookSky(d);ready=true;}
  bool key=GetForegroundWindow()==hwnd&&(GetAsyncKeyState(VK_CONTROL)&0x8000)&&(GetAsyncKeyState('L')&0x8000);
  IDirect3DSurface9*bb;if(FAILED(d->GetBackBuffer(0,0,D3DBACKBUFFER_TYPE_MONO,&bb)))return;
  D3DSURFACE_DESC ds;bb->GetDesc(&ds);float W=ds.Width,H=ds.Height;
  detectSamp();if(sampOn&&!menu)trackAim(W,H);detect();
  if(key&&!prevKey){menu=!menu;if(menu){mx=W/2;my=H/2;}else saveCfg();}prevKey=key;
  bool any=false;for(auto&f:inst)any|=f.on;
  if(!menu&&!any&&!(cfg.active&&me())){bb->Release();return;}
  orient=cfg.orient>=0&&cfg.orient<6?cfg.orient:4;
  colorMode=cfg.colorMode;memcpy(custom,cfg.custom,sizeof custom);
  wThick=cfg.thick;wDense=cfg.dense;
  gFig=cfg.fig;gGround=cfg.ground;gPart=cfg.part;
  ImGui_ImplDX9_NewFrame();ImGuiIO&io=ImGui::GetIO();io.DisplaySize=V2(W,H);
  static DWORD last;DWORD now=GetTickCount();float dt=(now-last)/1000.f;last=now;io.DeltaTime=dt>0&&dt<.2f?dt:1/60.f;
  io.MouseDrawCursor=menu;
  if(menu){
    if(now-lastDI>500){POINT p;RECT r;GetCursorPos(&p);ScreenToClient(hwnd,&p);GetClientRect(hwnd,&r);
      if(r.right>0&&r.bottom>0){mx=p.x*W/r.right;my=p.y*H/r.bottom;}mdown=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;}
    mx=mx<0?0:mx>W?W:mx;my=my<0?0:my>H?H:my;io.AddMousePosEvent(mx,my);io.AddMouseButtonEvent(0,mdown!=0);
  }
  ImGui::NewFrame();
  liveTick();
  drawGame(W,H);
  if(menu){ImGui::PushFont(fUi);colorMode=cfg.colorMode;drawMenu(W,H);ImGui::PopFont();if(!menu)saveCfg();}
  ImGui::Render();
  IDirect3DSurface9*old=0;d->GetRenderTarget(0,&old);d->SetRenderTarget(0,bb);
  if(SUCCEEDED(d->BeginScene())){ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());d->EndScene();}
  if(old){d->SetRenderTarget(0,old);old->Release();}bb->Release();
}
static HRESULT WINAPI hPresent(IDirect3DDevice9*d,const RECT*a,const RECT*b,HWND c,const RGNDATA*e){
  if(d->TestCooperativeLevel()==D3D_OK)frame(d);return oPresent(d,a,b,c,e);
}
static HRESULT WINAPI hReset(IDirect3DDevice9*d,D3DPRESENT_PARAMETERS*pp){
  if(ImGui::GetCurrentContext())ImGui_ImplDX9_InvalidateDeviceObjects();return oReset(d,pp);
}
static HRESULT WINAPI hGds(IDirectInputDevice8A*dev,DWORD cb,LPVOID data){
  HRESULT hr=oGds(dev,cb,data);
  if(SUCCEEDED(hr)&&menu&&data&&(cb==sizeof(DIMOUSESTATE)||cb==sizeof(DIMOUSESTATE2))){
    DIMOUSESTATE*m=(DIMOUSESTATE*)data;mx+=m->lX;my+=m->lY;mdown=m->rgbButtons[0]&0x80;lastDI=GetTickCount();memset(data,0,cb);}
  return hr;
}
static void*patch(void**vt,int i,void*fn){DWORD o;void*prev=vt[i];VirtualProtect(vt+i,4,PAGE_EXECUTE_READWRITE,&o);vt[i]=fn;VirtualProtect(vt+i,4,o,&o);return prev;}
static void hookInput(){
  IDirectInput8A*di=0;IDirectInputDevice8A*dev=0;
  if(FAILED(DirectInput8Create(GetModuleHandleA(0),DIRECTINPUT_VERSION,IID_IDirectInput8A,(void**)&di,0)))return;
  if(SUCCEEDED(di->CreateDevice(GUID_SysMouse,&dev,0))){void**vt=*(void***)dev;oGds=(GdsT)vt[9];patch(vt,9,(void*)hGds);dev->Release();}
  di->Release();
}
static DWORD WINAPI init(LPVOID){
  IDirect3DDevice9**pd=(IDirect3DDevice9**)0xC97C28;
  while(!*pd)Sleep(200);Sleep(3000);
  loadCfg();skyLoad();readName();hookInput();
  void**vt=*(void***)*pd;oReset=(ResetT)vt[16];oPresent=(PresentT)vt[17];patch(vt,16,(void*)hReset);patch(vt,17,(void*)hPresent);return 0;
}
BOOL WINAPI DllMain(HINSTANCE h,DWORD r,LPVOID){
  if(r==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(h);CreateThread(0,0,init,0,0,0);}return TRUE;
}
#ifdef KFXTEST
extern "C" __declspec(dllexport) void KfxTest(int sel,int m){cfg.sel=sel;menu=m!=0;mx=my=10;}
#endif
