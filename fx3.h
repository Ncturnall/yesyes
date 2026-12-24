// Pembuat script: Tristan (Nocturnall)
// ===== 8 finisher sinematik orisinal. Tiap finisher: pembuka -> eksekusi -> klimaks -> sisa (+-5 detik) =====
static bool gCine=true,gDimUsed=false; // layar meredup; cukup satu kali per frame
static void gelap(float k,U rgb=0x04020C){
  if(!gCine||gDimUsed||k<=.01f)return;gDimUsed=true;addOff();
  dl->AddRectFilled(V2(cam.ox,cam.oy),V2(cam.ox+cam.w,cam.oy+cam.h),C(rgb,.6f*clamp01(k)));
}
static float fase(float t,float a,float b){return clamp01((t-a)/(b-a));}
static float halus(float v){v=clamp01(v);return v*v*(3-2*v);}
static const P ATAS={0,0,1};
// korban asli; kalau model tak terbaca pakai sosok pengganti
static void korban(P g,float t,float a,const Look&L){
  if(curGhost){victim(g,t,a,L);return;}
  if(L.brk>=0&&t>=L.brk)return;
  soul(g+L.move,a*L.alpha,mixU(0xC8C8D8,L.tint,.6f),L.flail);
}
// ---- benda padat (diurutkan jauh-dekat)
static void mquad(Mesh&m,P a,P b,P c,P d,U k,float al){face(m,a,b,c,k,al);face(m,a,c,d,k,al);}
static void mbox(Mesh&m,P c,P x,P y,P z,U k,float al){ // x,y,z = setengah sisi
  P v[8];for(int i=0;i<8;i++)v[i]=c+x*(i&1?1.f:-1.f)+y*(i&2?1.f:-1.f)+z*(i&4?1.f:-1.f);
  static const int f[6][4]={{0,1,3,2},{4,5,7,6},{0,1,5,4},{2,3,7,6},{0,2,6,4},{1,3,7,5}};
  for(auto&q:f)mquad(m,v[q[0]],v[q[1]],v[q[2]],v[q[3]],k,al);
}
// tabung bersegmen: titik awal/akhir, sumbu penampang u,v, radius berbeda
static void mtube(Mesh&m,P a,P b,P u,P v,float ru0,float rv0,float ru1,float rv1,int n,U k,U k2,float al){
  for(int i=0;i<n;i++){float x=i*TAU/n,y=(i+1)*TAU/n;
    mquad(m,a+u*(cosf(x)*ru0)+v*(sinf(x)*rv0),a+u*(cosf(y)*ru0)+v*(sinf(y)*rv0),
            b+u*(cosf(y)*ru1)+v*(sinf(y)*rv1),b+u*(cosf(x)*ru1)+v*(sinf(x)*rv1),i&1?k:k2,al);}
}
// ---- hiasan
static void retak(P g,int n,float len,float grow,U rgb,float al,int seed){ // retakan tanah bercabang
  if(!gGround||grow<=0)return;
  for(int i=0;i<n;i++){float an=i*TAU/n+rnd(seed+i)*.5f;P p=at(g,an,.25f,.05f);
    for(int j=1;j<=6;j++){if(j/6.f>grow)break;P q=at(g,an+(rnd(seed+i*7+j)-.5f)*.55f,.25f+len*j/6.f*(.6f+.4f*rnd(seed+i)),.05f);
      float w=2.6f*(1-j/8.f);line(p,q,w*2.2f,C(rgb,al*.35f));line(p,q,w,C(rgb|0x606060,al));
      if(j==3)line(q,at(g,an+(i&1?.5f:-.5f),.25f+len*.75f,.05f),w*.6f,C(rgb,al*.8f));p=q;}}
}
static void rune(P g,float r,float rot,int n,U rgb,float al){ // lingkaran berhuruf rune
  if(!gGround||al<=.01f)return;
  ring(g,r,.035f,rgb,al);ring(g,r*.82f,.018f,rgb,al*.8f);
  for(int i=0;i<n;i++){float an=i*TAU/n+rot,w=TAU/n*.28f;P p[4]={at(g,an-w,r*.85f,.07f),at(g,an+w,r*.87f,.07f),at(g,an-w*.6f,r*.97f,.07f),at(g,an+w*.8f,r*.96f,.07f)};
    int k=(int)(rnd(i*3+n)*4);ImU32 c=C(rgb|0x505050,al);
    line(p[0],p[2],1.3f,c);line(p[k],p[(k+1)&3],1.3f,c);line(p[(k+2)&3],p[(k+1)&3],1.1f,c);}
}
static void gelombang(P c,float r,U rgb,float al){ // kubah kejut 3D
  if(al<=.01f)return;addOn();
  for(int j=0;j<6;j++){float e0=j*.262f,e1=(j+1)*.262f;
    for(int i=0;i<32;i++){float x=i*TAU/32,y=(i+1)*TAU/32;
      P a=at(c,x,r*cosf(e0),r*sinf(e0)),b=at(c,y,r*cosf(e0),r*sinf(e0)),d=at(c,x,r*cosf(e1),r*sinf(e1)),e=at(c,y,r*cosf(e1),r*sinf(e1));
      ImU32 k0=C(rgb,al*.22f*(1-j/7.f)),k1=C(rgb,al*.22f*(1-(j+1)/7.f));tri(a,b,e,k0,k0,k1);tri(a,e,d,k0,k1,k1);}}
  addOff();
}
static void percik(P o,float u,int n,float speed,float grav,U c0,U c1,float al,int seed){ // percikan berekor
  if(u<0||u>1.4f)return;float fade=al*(1-clamp01(u/1.4f));addOn();
  for(int i=0;i<n;i++){float an=rnd(seed+i)*TAU,sp=speed*(.3f+rnd(seed+i+200)),vz=speed*(rnd(seed+i+400)*1.1f);
    P d={cosf(an),sinf(an),0};auto at_=[&](float s){return o+d*(sp*s)+P{0,0,vz*s-grav*s*s};};
    P p=at_(u),q=at_(u>.07f?u-.07f:0);if(p.z<o.z-1.2f)continue;line(q,p,1.8f,C(i&1?c0:c1,fade));}
  addOff();
}
static void puing(P g,float u,int n,float speed,U rgb,float al,int seed){ // bongkahan batu terlempar
  if(u<0||al<=.01f)return;Mesh m;
  for(int i=0;i<n;i++){float an=rnd(seed+i)*TAU,sp=speed*(.4f+rnd(seed+i+50)),z=(2.5f+rnd(seed+i+90)*3)*u-5*u*u,s=.05f+rnd(seed+i+30)*.11f;
    float uu=z<0?(2.5f+rnd(seed+i+90)*3)/5:u;if(z<0)z=0;
    P c=at(g,an,.4f+sp*uu,z+s),x=spinAt(P{s,0,0},P{0,0,0},unit(P{rnd(i),rnd(i+1),rnd(i+2)},ATAS),uu*9),y=unit(cross(x,ATAS),P{0,1,0})*(s*.8f);
    mbox(m,c,x,y,unit(cross(x,y),ATAS)*(s*.6f),rgb,al);}
  flush(m);
}
static void pilar(P g,float r,float h,U rgb,float al){ // tiang cahaya berlapis
  if(al<=.01f||h<=0)return;addOn();P s=camSide();
  for(int i=0;i<3;i++){float w=r*(1+i*.9f);ImU32 c=C(rgb,al*(.55f-i*.16f)),e=C(rgb,0);
    for(int sd=-1;sd<=1;sd+=2){P o=s*(w*sd);tri(g,g+o,g+o+P{0,0,h},c,e,e);tri(g,g+o+P{0,0,h},g+P{0,0,h},c,e,c);}}
  glow(g,g+P{0,0,h},3*al,rgb,al);addOff();
}

// ================= 1. PAUS LANGIT: laut muncul di tanah, paus raksasa melompat dan menelan korban
static void paus(Mesh&m,P c,P f,P s,float sz,float mouth,float tail,float al){
  P u=unit(cross(f,s),ATAS);if(u.z<0&&fabsf(f.z)<.7f)u=u*-1;
  const int N=16;P prev[14],cur[14];
  for(int i=0;i<=N;i++){float q=i/(float)N; // 0 = moncong
    float r=sz*(q<.3f?.35f+.65f*sinf(q/.3f*1.5708f):1-.92f*halus((q-.3f)/.7f));
    P o=c+f*(sz*(2.2f-4.4f*q))+u*(sinf(q*4-tail)*.28f*sz*q*q);
    for(int k=0;k<14;k++){float an=k*TAU/14,sn_=sinf(an);
      float open=(i<6&&sn_<-.1f)?mouth*sz*.85f*(1-i/6.f):0;
      cur[k]=o+s*(cosf(an)*r*.85f)+u*(sn_*r*.8f-open);}
    if(i)for(int k=0;k<14;k++){int j=(k+1)%14;float sn_=sinf((k+.5f)*TAU/14);
      U col=sn_<-.35f?((k+i)&1?0xF0FFFF:0x98D0F8):(k==0||k==6)?((i&1)?0x60FFF0:0x40C0FF):sn_>.6f?((i+k)&1?0x2850B0:0x203C90):((i+k)&1?0x3878E0:0x2C64C8);
      mquad(m,prev[k],prev[j],cur[j],cur[k],col,al);}
    for(int k=0;k<14;k++)prev[k]=cur[k];
  }
  for(int i=-1;i<=1;i+=2){float x=(float)i; // sirip, mata
    P a=c+f*(sz*.8f)+s*(x*sz*.8f)-u*(sz*.35f),b=a-f*(sz*.6f),tip=a+s*(x*sz*1.3f)-f*(sz*.9f)+u*(sinf(tail*1.3f)*.4f*sz-.3f*sz);
    face(m,a,b,tip,0x50A0F0,al);face(m,a,tip,a-f*(sz*.9f),0x3070D0,al);
    P e=c+f*(sz*1.35f)+s*(x*sz*.78f)+u*(sz*.12f);mbox(m,e,f*(.07f*sz),s*(.03f*sz),u*(.06f*sz),0xF0FFFF,al);
    P t0=c-f*(sz*2.15f)+u*(sinf(4-tail)*.28f*sz),t1=t0-f*(sz*.75f)+s*(x*sz*1.05f);face(m,t0,t1,t0-f*(sz*.3f),0x50A0F0,al);
    for(int k=0;k<5;k++){float q=k/5.f;P d=c+f*(sz*(2.0f-q*1.2f))+s*(x*sz*(.4f+q*.3f))-u*(sz*(.12f+mouth*.1f)); // gigi balin
      face(m,d,d-f*(.1f*sz),d-u*(.28f*sz*mouth),0xF4FFFF,al);}}
}
static void fxWhale(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float sea=ease(t/.8f)*(1-fase(t,4.2f,5));
  gelap(sea*a,0x000A20);
  addOn();disc(g,4.2f*sea,C(0x0080FF,a*.45f),C(0x001860,a*.1f));addOff();
  for(int i=0;i<5;i++){float u=fmodf(t*.55f+i*.2f,1);ring(g,4.2f*u*sea,.035f,0x50D0FF,a*(1-u));}
  if(gGround)for(int k=0;k<14;k++){float r=.5f+k*.27f;P prev={0,0,0};for(int i=0;i<=48;i++){float an=i*TAU/48;
      P p=at(g,an,r*sea,.07f+.09f*sinf(an*6+t*3+k*1.7f)*sea);if(i&&(i+k)%7>2)line(prev,p,1.2f,C(k&1?0x60E0FF:0x2070E0,a*.5f*sea));prev=p;}}
  // bayangan paus berputar di bawah permukaan
  if(t>.4f&&t<1.7f){float k=halus(fase(t,.4f,1.7f));addOff();P o=at(g,k*7,2.6f*(1-k),.06f);
    for(int i=0;i<20;i++){float x=i*TAU/20,y=(i+1)*TAU/20;P d=unit(P{-sinf(k*7),cosf(k*7),0},f),n={d.y,-d.x,0};
      tri(o,o+d*(cosf(x)*1.9f)+n*(sinf(x)*.7f),o+d*(cosf(y)*1.9f)+n*(sinf(y)*.7f),C(0x000818,a*.75f*k),C(0x000818,0),C(0x000818,0));}}
  float j=fase(t,1.7f,3.7f);Mesh m;bool hidup=t>1.7f&&t<3.7f;
  if(hidup){ // lompatan: naik tegak dari bawah korban, melengkung, menyelam
    float an=halus(j)*3.6f;P c=g+P{0,0,-3.2f+8.0f*sinf(j*3.14159f)}+s*(2.6f*halus(fase(j,.4f,1)));
    P dir=unit(ATAS*cosf(an*.87f)+s*sinf(an*.87f),ATAS),side=unit(cross(dir,f),s);
    paus(m,c,dir,side,1.5f,1-halus(fase(j,.2f,.34f)),t*7,a);}
  float mid=depth(g+P{0,0,1});flush(m,mid);
  {Look L;L.flail=.45f*fase(t,1.0f,1.5f);L.move={0,0,.35f*ease(fase(t,1.2f,1.8f))+3.2f*ease(fase(t,1.75f,2.2f))};
   L.tint=mixU(0xFFFFFF,0x60C0FF,fase(t,.6f,1.6f));L.alpha=1-fase(t,2.15f,2.35f);if(L.alpha>0)korban(g,t,a,L);}
  flush(m,-1e9f,mid);
  if(hidup&&j<.5f)for(int i=0;i<40;i++){float u=fmodf(rnd(i)+t*1.4f,1);line(at(g,rnd(i+1)*TAU,.9f+rnd(i+2)*.5f,u*3),at(g,rnd(i+1)*TAU,.9f+rnd(i+2)*.5f,u*3+.35f),2,C(0xB0E8FF,a*(1-u)));}
  // cipratan saat keluar dan saat masuk
  percik(g+P{0,0,.1f},t-1.75f,130,2.6f,4.5f,0x60D0FF,0xF0FFFF,a,11);
  P in=g+s*2.6f;percik(in+P{0,0,.1f},t-3.45f,150,3,4.5f,0x3090FF,0xD0F8FF,a,77);
  if(t>1.75f&&t<2.6f){float u=t-1.75f;gelombang(g,.6f+u*4,0x40B0FF,a*(1-u/.85f));}
  if(t>3.45f){float u=t-3.45f;gelombang(in,.5f+u*3.5f,0x60D0FF,a*(1-clamp01(u)));ring(in,u*3.6f,.12f,0x90E8FF,a*(1-clamp01(u/1.2f)));}
  addOn();for(int i=0;i<60;i++){float u=fmodf(rnd(i)+t*(.2f+rnd(i+1)*.3f),1);spot(at(g,rnd(i+2)*TAU,rnd(i+3)*3.5f*sea,u*3),.02f+.03f*rnd(i+4),C(0x90E0FF,a*sea*(1-u)));}addOff();
}

// ================= 2. PALU PENEMPA: tiga hantaman di atas lingkaran tempa
static void fxForge(P g,float t,float a){
  static const float HIT[3]={1.3f,2.1f,3.2f};P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});
  float app=ease(t/.7f),end=fase(t,4.2f,5);gelap(app*(1-end)*a,0x100400);
  float heat=fase(t,.2f,3.2f);
  addOn();disc(g,3*app,C(0xFF6010,a*(.3f+.35f*heat)*(1-end)),C(0x801000,0));addOff();
  rune(g,2.5f*app,t*.5f,18,0xFF8020,a*(1-end));rune(g,1.45f*app,-t*.8f,10,0xFFC040,a*(1-end));
  int hits=0;for(float h:HIT)if(t>=h)hits++;
  for(int i=0;i<hits;i++)retak(g,11,2.2f+i*.9f,fase(t,HIT[i],HIT[i]+.18f),0xFF5008,a*(1-end),i*31);
  // empat rantai pengikat naik dari tanah
  for(int i=0;i<4;i++){float an=i*TAU/4+.785f,r=ease(fase(t,.35f+i*.08f,.9f+i*.08f))*(1-fase(t,3.2f,3.35f));
    P b=at(g,an,1.7f,0),e=lerp(b,g+P{0,0,1.0f},r);
    for(int k=0;k<12&&r>0;k++){float q=(k+.5f)/12;P c=lerp(b,e,q)+P{0,0,-.18f*sinf(q*3.14159f)},d=unit(e-b,ATAS)*.11f,n=(k&1?ATAS:unit(cross(d,ATAS),s))*.06f;
      line(c-d,c+n,2.6f,C(0x584840,a));line(c+n,c+d,2.6f,C(0x584840,a));line(c+d,c-n,2.6f,C(heat>.6f?0xFF7020:0x887060,a));line(c-n,c-d,2.6f,C(0x887060,a));}}
  // ayunan: sudut kepala palu di antara hantaman
  float an=1.9f,prevT=.55f;
  for(int i=0;i<3;i++){if(t<=prevT)break;float h=HIT[i],lift=h-.18f;
    if(t<lift)an=(i?.05f:1.9f)+((i==2?2.35f:1.75f)-(i?.05f:1.9f))*halus(fase(t,prevT,lift));
    else if(t<h){float q=fase(t,lift,h);an=(i==2?2.35f:1.75f)*(1-q*q*q);}
    else an=.05f*(1-fase(t,h,h+.1f));
    prevT=h+.12f;}
  float big=1+.35f*fase(t,2.4f,3.0f),show=app*(1-fase(t,3.7f,4.4f));
  P pivot=g+s*3.1f+P{0,0,1.15f},dir=s*(-cosf(an))+ATAS*sinf(an),head=pivot+dir*3.1f,nrm=unit(cross(dir,f),ATAS);
  Mesh m;if(show>0){
    mtube(m,pivot,head,f,nrm,.11f,.11f,.13f,.13f,8,0x5A3A20,0x46281A,a*show);
    for(int i=1;i<6;i++){P c=lerp(pivot,head,i*.11f);mbox(m,c,dir*.05f,f*.15f,nrm*.15f,0x9A7A40,a*show);}
    mbox(m,head,dir*(.42f*big),f*(.5f*big),nrm*(.8f*big),0x4A4E5A,a*show);
    for(int k=-1;k<=1;k+=2){mbox(m,head+nrm*(k*.83f*big),dir*(.47f*big),f*(.55f*big),nrm*(.09f*big),heat>.5f?0xFF7018:0x808898,a*show);
      mbox(m,head+nrm*(k*.45f*big),dir*(.45f*big),f*(.53f*big),nrm*(.05f*big),0xC89830,a*show);}
    mbox(m,pivot,dir*.18f,f*.18f,nrm*.18f,0xC89830,a*show);}
  float mid=depth(g+P{0,0,1});flush(m,mid);
  {float sq=0;for(int i=0;i<2;i++)if(t>HIT[i])sq+=.28f*ease(fase(t,HIT[i],HIT[i]+.1f));
   Look L;L.move={0,0,-sq};L.floorZ=g.z;L.flail=.2f*fase(t,.5f,1)+(hits&&t-HIT[hits-1]<.35f?.4f:0);
   L.tint=mixU(0xFFFFFF,0xFF7018,heat);L.glow=.8f*fase(t,2.2f,3.2f);L.glowRgb=0xFFA030;L.brk=3.2f;L.wave=.08f;L.mode=1;korban(g,t,a,L);}
  flush(m,-1e9f,mid);
  if(show>0){addOn();
    if(t<3.2f)for(int i=0;i<3;i++){float lift=HIT[i]-.18f;if(t>lift&&t<HIT[i]+.08f){P pr={0,0,0};for(int k=0;k<=14;k++){float q=an+k*.09f;P p=pivot+(s*(-cosf(q))+ATAS*sinf(q))*3.1f;
          if(k)line(pr,p,16*(1-k/15.f),C(0xFFA040,a*.55f*(1-k/15.f)));pr=p;}}}
    for(int i=0;i<24;i++){float u=fmodf(rnd(i)+t*(.7f+rnd(i+1)),1);spot(head+dir*((rnd(i+2)-.5f)*.8f)+f*((rnd(i+3)-.5f)*.9f)+P{0,0,u*.9f},.05f*(1-u),C(0xFF9020,a*show*(1-u)*heat));}
    addOff();}
  for(int i=0;i<hits;i++){float u=t-HIT[i],p=i==2?1.7f:1;
    percik(g+P{0,0,.25f},u,(int)(70*p),2.4f*p,5,0xFFD040,0xFF6010,a,i*97);
    ring(g,.4f+u*5*p,.11f*p,0xFF9020,a*(1-clamp01(u/.7f)));
    if(u<.55f)gelombang(g,.4f+u*4.5f*p,0xFF7010,a*(1-u/.55f));
    if(u<.16f){addOn();spot(g+P{0,0,.8f},2.2f*p,C(0xFFF0C0,a*(1-u/.16f)));addOff();}}
  puing(g,t-3.2f,44,2.6f,0x503830,a*(1-end),5);
  if(t>3.2f){float u=t-3.2f;pilar(g,.45f*(1-fase(u,0,1.4f)),6*ease(u/.25f),0xFF6010,a*(1-fase(u,.3f,1.6f)));
    for(int i=0;i<30;i++)flame(at(g,rnd(i)*TAU,rnd(i+1)*2.4f,.03f),(.3f+.6f*rnd(i+2))*(1-end)*ease(u/.4f)*(.8f+.2f*sinf(t*11+i)),.11f,a*(1-fase(t,3.9f,4.8f)),0xFF5000,0xFFD040,0x801000);}
  motes(g,55,2.6f,3.8f,t,0xFFA030,a*(1-end),.035f);
}

// ================= 3. JAM PASIR: waktu dibekukan, diputar balik, korban jadi pasir
static void fxHourglass(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.8f),end=fase(t,4.3f,5);
  gelap(app*(1-end)*a,0x0A0618);
  float R=2.9f*app,fa=a*(1-end);
  addOn();disc(g,R,C(0xC09040,fa*.3f),C(0x402800,0));addOff();
  ring(g,R,.07f,0xFFD060,fa);ring(g,R*.9f,.02f,0xFFE8A0,fa);
  if(gGround){for(int i=0;i<60;i++){float an=i*TAU/60;line(at(g,an,R*.9f,.06f),at(g,an,R*(i%5?.95f:1),.06f),i%5?1:2.6f,C(0xFFE090,fa));}
    static const char*RM[12]={"I","II","III","IV","V","VI","VII","VIII","IX","X","XI","XII"};
    for(int i=0;i<12;i++){float an=1.5708f-(i+1)*TAU/12;P o=at(g,an,R*.76f,.07f),up={cosf(an),sinf(an),0},rt={sinf(an),-cosf(an),0};
      int n=(int)strlen(RM[i]);float x=-n*.055f;for(const char*c=RM[i];*c;c++,x+=.11f){P b=o+rt*x-up*.13f,e=b+up*.26f;ImU32 k=C(0xFFF0C0,fa);
        if(*c=='I')line(b,e,1.6f,k);else if(*c=='V'){line(e-rt*.04f,b+rt*.02f,1.6f,k);line(b+rt*.02f,e+rt*.08f,1.6f,k);}
        else{line(b-rt*.04f,e+rt*.06f,1.6f,k);line(e-rt*.04f,b+rt*.06f,1.6f,k);}}}
    // jarum: maju pelan, berhenti, lalu berputar balik kencang
    float spin=t<1.2f?-t*1.2f:t<1.9f?-1.44f:-1.44f+(t-1.9f)*(t-1.9f)*7;
    for(int h=0;h<2;h++){float an=1.5708f+(h?spin:spin/12+.9f),len=R*(h?.68f:.45f);P tip=at(g,an,len,.1f),l=at(g,an+1.5708f,.09f,.1f),r=at(g,an-1.5708f,.09f,.1f);
      tri(l,r,tip,C(0x806020,fa),C(0x806020,fa),C(0xFFE080,fa));line(l,tip,1,C(0xFFF8D0,fa));line(r,tip,1,C(0xFFF8D0,fa));}}
  // tabung kaca + bingkai emas
  float H=3.4f,gr=ease(fase(t,.3f,1.1f)),boom=fase(t,3.4f,3.55f),ga=a*(1-boom);
  auto rad=[&](float q){float d=fabsf(q-.5f)*2;return .16f+.82f*powf(sinf(clamp01(d)*1.9f),1.4f);};
  Mesh frame;if(gr>0&&ga>0){
    for(int e=0;e<2;e++){float z=e?H*gr+.05f:.05f;P c=g+P{0,0,z};mtube(frame,c,c+P{0,0,.14f},s,f,1.12f,1.12f,1.0f,1.0f,16,0xC89830,0x9A7020,ga);}
    for(int i=0;i<4;i++){float an=i*TAU/4+t*.35f;P b=at(g,an,1.05f,.1f),e=at(g,an,1.05f,H*gr);mtube(frame,b,e,s,f,.05f,.05f,.05f,.05f,6,0xE0B040,0xA07820,ga);
      for(int k=0;k<3;k++){P c=lerp(b,e,.2f+.3f*k);mbox(frame,c,s*.09f,f*.09f,ATAS*.07f,0xFFD860,ga);}}}
  float mid=depth(g+P{0,0,1});flush(frame,mid);
  float pasir=fase(t,1.2f,3.4f);
  if(gr>0&&pasir>0&&ga>0)for(int i=0;i<300;i++){P q=at(g,rnd(i)*TAU,rnd(i+1)*.8f*(1-rnd(i+2)*.6f),.2f+rnd(i+2)*.6f*pasir);if(rnd(i+3)<pasir)spot(q,.028f,C(i&1?0xF0C060:0xC89038,ga));}
  {float crumble=fase(t,2.0f,3.3f);Look L;L.move={0,0,.55f*ease(fase(t,.6f,1.4f))};L.flail=t<1.2f?.5f*fase(t,.5f,.9f):.5f;
   L.tint=mixU(0xFFFFFF,0xE8B858,crumble*1.6f);L.brk=2.0f;L.wave=1.4f;L.rise=.6f;L.mode=0;
   float waktu=t>1.2f&&t<1.9f?1.2f:t; // korban membeku
   if(curGhost)victim(g,waktu,a,L);else if(t<3)korban(g,waktu,a*(1-crumble),L);}
  if(gr>0&&ga>0){ // aliran pasir dan dinding kaca
    addOn();for(int i=0;i<90;i++){float u=fmodf(rnd(i)+t*(t>1.9f?-1.2f:.9f)+100,1);spot(g+P{(rnd(i+1)-.5f)*.12f,(rnd(i+2)-.5f)*.12f,(1-u)*H*gr},.022f,C(0xFFD060,ga*pasir));}
    for(int j=0;j<14;j++){float q0=j/14.f,q1=(j+1)/14.f;for(int i=0;i<24;i++){float x=i*TAU/24,y=(i+1)*TAU/24,hl=.05f+.14f*powf(fabsf(sinf(x*.5f+t)),8);
        P A=at(g,x,rad(q0),q0*H*gr),B=at(g,y,rad(q0),q0*H*gr),D=at(g,x,rad(q1),q1*H*gr),E=at(g,y,rad(q1),q1*H*gr);
        ImU32 k=C(0x90C8FF,ga*hl);tri(A,B,E,k,k,k);tri(A,E,D,k,k,k);}}
    for(int i=0;i<6;i++){P pr={0,0,0};for(int j=0;j<=20;j++){float q=j/20.f;P p=at(g,i*TAU/6+t*.35f+.5f,rad(q),q*H*gr);if(j)line(pr,p,1,C(0xD0F0FF,ga*.55f));pr=p;}}
    addOff();}
  flush(frame,-1e9f,mid);
  if(t>1.2f&&t<1.95f){float u=t-1.2f;gelombang(g,u*7,0xB0A0FF,a*(1-u/.75f));} // waktu berhenti
  for(int i=0;i<3;i++){float an=t*(t>1.9f?-4.f:1.2f)+i*2.1f;P c=g+P{0,0,.8f+i*.9f},pr={0,0,0};
    for(int k=0;k<=20;k++){P p=at(c,an+k*.1f,1.45f,.12f*sinf(k*.3f+t));if(k)line(pr,p,3*k/20.f,C(0xFFD870,fa*gr*k/20.f));pr=p;}}
  if(t>3.4f){float u=t-3.4f;gelombang(g+P{0,0,1.2f},.4f+u*5,0xFFC850,a*(1-clamp01(u/.7f)));
    percik(g+P{0,0,1.7f},u,90,2.4f,3,0xC8F0FF,0xFFD870,a,13);
    for(int i=0;i<520;i++){float an=rnd(i)*TAU+u*(1+rnd(i+1)*3),r=(.2f+rnd(i+2)*1.2f)*(1+u*1.3f),z=rnd(i+3)*H-u*u*(1.5f+rnd(i+4)*2);
      P q=at(g,an,r,z<.05f?.05f:z);spot(q,.024f,C(i%3?0xF0C060:0xFFF0B0,a*(1-clamp01(u/1.6f))));}
    if(u<.2f){addOn();spot(g+P{0,0,1.5f},2.6f,C(0xFFF8E0,a*(1-u*5)));addOff();}}
}

// ================= 4. DALANG: tirai panggung, palang raksasa dan benang menggerakkan korban
static void fxPuppet(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.7f),end=fase(t,4.2f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x140008);
  // tirai belakang berlipat
  float open=ease(fase(t,.3f,1.3f))*(1-ease(fase(t,4.0f,4.8f)));
  for(int side=-1;side<=1;side+=2)for(int i=0;i<12;i++){float x0=1.1f+1.5f*open+i*.22f*(1-.3f*open),x1=x0+.22f*(1-.3f*open);
    if(open<.02f)x0=i*.25f,x1=x0+.25f;
    P b0=g+s*(side*x0)+f*(1.5f+(i&1)*.16f),b1=g+s*(side*x1)+f*(1.5f+((i+1)&1)*.16f);
    ImU32 top=C(i&1?0x580010:0x980820,fa*app),bot=C(i&1?0x380008:0x700418,fa*app);
    tri(b0,b1,b1+P{0,0,4.6f},bot,bot,top);tri(b0,b1+P{0,0,4.6f},b0+P{0,0,4.6f},bot,top,top);
    line(b0,b1,3,C(0xE0B040,fa*app));}
  addOn();disc(g,1.9f*app,C(0xFFE0A0,fa*.5f),C(0xFF8040,0));
  for(int i=-1;i<=1;i+=2){P src=g+s*(i*3.2f)+P{0,0,5.6f};for(int k=0;k<24;k++)tri(src,at(g,k*TAU/24,1.15f,.04f),at(g,(k+1)*TAU/24,1.15f,.04f),C(0xFFE8C0,fa*app*.16f),C(0xFFE8C0,0),C(0xFFE8C0,0));}
  addOff();ring(g,1.6f*app,.04f,0xFFC060,fa);
  float lift=ease(fase(t,1.0f,1.7f))*1.0f,drop=fase(t,3.2f,3.55f);drop*=drop;
  float dance=fase(t,1.6f,2.1f)*(1-fase(t,3.0f,3.2f));
  P mv=P{0,0,lift*(1-drop)+.25f*fabsf(sinf(t*6))*dance}+s*(sinf(t*4.2f)*.55f*dance);
  // palang kayu di langit
  float tilt=sinf(t*4.2f)*.35f*dance,barZ=7.2f-2.7f*app+1.6f*fase(t,3.4f,4.4f);
  P hub=g+s*(sinf(t*4.2f+.4f)*.35f*dance)+P{0,0,barZ},ax=s*cosf(tilt)+ATAS*sinf(tilt);
  Mesh m;mbox(m,hub,ax*1.25f,f*.09f,cross(ax,f)*.09f,0x8A5A28,a*app);mbox(m,hub+P{0,0,.12f},s*.09f,f*.95f,ATAS*.07f,0x6A4018,a*app);
  // tangan sang dalang
  P palm=hub+P{0,0,.85f};mbox(m,palm,s*.42f,f*.2f,ATAS*.3f,0x282038,a*app);
  for(int i=0;i<4;i++){float x=-.33f+i*.22f,cu=sinf(t*7+i)*.12f*dance;P k0=palm+s*x-ATAS*.28f,k1=k0-ATAS*.3f+f*cu;
    mtube(m,k0,k1,s,f,.075f,.075f,.06f,.06f,6,0x342848,0x241C34,a*app);mtube(m,k1,hub+s*(x*1.6f)+ATAS*.12f,s,f,.06f,.06f,.035f,.035f,6,0x342848,0x241C34,a*app);
    mbox(m,k0,s*.085f,f*.085f,ATAS*.03f,0xD8A830,a*app);}
  mtube(m,palm+ATAS*.25f,palm+ATAS*1.8f,s,f,.34f,.2f,.6f,.3f,10,0x1C1428,0x140E20,a*app*.85f);
  float mid=depth(g+P{0,0,1});flush(m,mid);
  {Look L;L.move=mv;L.flail=.55f*dance+.1f;L.spin=sinf(t*2.1f)*.5f*dance;L.tint=mixU(0xFFFFFF,0xC0A080,fase(t,1.8f,3));
   L.brk=3.55f;L.wave=.1f;L.mode=1;korban(g,t,a,L);}
  flush(m,-1e9f,mid);
  // lima benang: kepala, dua tangan, dua kaki
  static const float ST[5][4]={{0,1.75f,0,0},{-.55f,1.1f,-1.15f,0},{.55f,1.1f,1.15f,0},{-.18f,.45f,-.5f,.8f},{.18f,.45f,.5f,-.8f}};
  for(int i=0;i<5;i++){float cut=3.0f+i*.07f,reach=ease(fase(t,.55f+i*.1f,1.0f+i*.1f));
    P top=hub+ax*ST[i][2]+f*ST[i][3],bot=g+mv+s*ST[i][0]+P{0,0,ST[i][1]+(i&&dance>0?.18f*sinf(t*9+i*2)*dance:0)};
    if(t<cut){P e=lerp(top,bot,reach);line(top,e,2.6f,C(0xFF3050,a*.35f));line(top,e,.9f,C(0xFFF0F0,a));
      if(reach>=1){sparkle(bot,.13f,0xFFB0C0,a*(.6f+.4f*sinf(t*12+i)));float u=fmodf(t*1.5f+i*.2f,1);addOn();spot(lerp(top,bot,u),.05f,C(0xFF6080,a));addOff();}}
    else if(t<cut+.6f){float u=(t-cut)/.6f;sparkle(lerp(top,bot,.45f),.45f*(1-u),0xFFF0C0,a*(1-u));
      line(top,lerp(top,bot,.45f*(1-u))+s*(sinf(u*14+i)*.3f*u),1,C(0xFFF0F0,a*(1-u)));line(bot,lerp(bot,top,.55f*(1-u))-P{0,0,u*1.2f},1,C(0xFFF0F0,a*(1-u)));}}
  if(t>3.55f){float u=t-3.55f;gelombang(g,.3f+u*4,0xFF4060,a*(1-clamp01(u/.7f)));percik(g+P{0,0,.3f},u,80,2,4,0xFFD060,0xFF4060,a,23);puing(g,u,26,1.8f,0x8A5A28,fa,41);}
  for(int i=0;i<60;i++){float u=fmodf(rnd(i)+t*(.12f+rnd(i+1)*.1f),1);petal(at(g,rnd(i+2)*TAU+t*.4f,.6f+rnd(i+3)*2.4f,(1-u)*4.2f),.05f,t*4+i,i&1?0xC01030:0xFFC040,fa*app);}
}

// ================= 5. KERETA ARWAH: rel terbentang, lokomotif hantu menembus korban
static void gerbong(Mesh&m,P c,P d,P n,bool loko,float spin,float al){
  P u=ATAS;mbox(m,c+u*.38f,d*1.05f,n*.62f,u*.1f,0x103830,al);
  if(loko){mtube(m,c+d*(-.15f)+u*.98f,c+d*1.05f+u*.98f,n,u,.5f,.5f,.5f,.5f,14,0x1C6050,0x14483C,al);
    mtube(m,c+d*1.05f+u*.98f,c+d*1.18f+u*.98f,n,u,.54f,.54f,.18f,.18f,14,0x70FFD0,0x30A080,al);
    for(int i=0;i<3;i++){P o=c+d*(.05f+i*.42f)+u*.98f;mtube(m,o-d*.035f,o+d*.035f,n,u,.54f,.54f,.54f,.54f,14,0xC0A050,0xA08030,al);}
    mtube(m,c+d*.75f+u*1.4f,c+d*.75f+u*2.0f,d,n,.13f,.13f,.24f,.24f,10,0x103830,0x0C2C26,al);
    mbox(m,c-d*.62f+u*1.12f,d*.45f,n*.62f,u*.66f,0x18544A,al);mbox(m,c-d*.62f+u*1.86f,d*.55f,n*.72f,u*.08f,0x70FFD0,al);
    for(int k=-1;k<=1;k+=2)mbox(m,c-d*.62f+n*(k*.63f)+u*1.32f,d*.26f,n*.02f,u*.26f,0xE0FFB0,al);
    for(int i=0;i<6;i++){float x=-.6f+i*.24f;face(m,c+d*1.15f+n*x+u*.5f,c+d*1.15f+n*(x+.12f)+u*.5f,c+d*1.75f+n*(x*.3f)+u*.04f,0x60E0B8,al);} // penyapu rel
  }else{mbox(m,c+u*1.05f,d*.98f,n*.58f,u*.57f,0x18544A,al);mbox(m,c+u*1.68f,d*1.04f,n*.66f,u*.07f,0x50C8A0,al);
    for(int k=-1;k<=1;k+=2)for(int i=0;i<4;i++)mbox(m,c+d*(-.69f+i*.46f)+n*(k*.59f)+u*1.18f,d*.15f,n*.015f,u*.22f,0xD0FFC0,al);}
  for(int k=-1;k<=1;k+=2)for(int i=-1;i<=1;i++){P w=c+d*(i*.68f)+n*(k*.66f)+u*.3f;float r=.29f;
    for(int j=0;j<14;j++){float x=j*TAU/14,y=(j+1)*TAU/14;face(m,w,w+d*(cosf(x)*r)+u*(sinf(x)*r),w+d*(cosf(y)*r)+u*(sinf(y)*r),j&1?0x283C38:0x60B098,al);}
    mbox(m,w+n*(k*.03f)+d*(cosf(spin)*.13f)+u*(sinf(spin)*.13f),d*.045f,n*.02f,u*.045f,0xFFE890,al);}
}
static void fxTrain(P g,float t,float a){
  P d=camSide(),n=unit(cross(ATAS,d),P{0,1,0});float app=ease(t/.7f),end=fase(t,4.3f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x001410);
  // rel merambat dari kiri
  float len=ease(fase(t,.2f,1.2f))*14-7;
  for(float x=-7;x<len;x+=.45f){float al=fa*(1-halus((fabsf(x)-4)/3));P c=g+d*x+P{0,0,.04f};
    quad(c-n*.75f-d*.08f,c-n*.75f+d*.08f,c+n*.75f+d*.08f,c+n*.75f-d*.08f,C(0x284840,al));
    for(int k=-1;k<=1;k+=2){P r=c+n*(k*.56f)+P{0,0,.07f};line(r,r+d*.45f,4,C(0x30C090,al*.5f));line(r,r+d*.45f,1.6f,C(0xD0FFF0,al));}}
  // portal di dua ujung
  for(int e=-1;e<=1;e+=2){float op=ease(fase(t,e<0?.6f:1.1f,e<0?1.2f:1.7f))*(1-ease(fase(t,e<0?3.0f:3.8f,e<0?3.6f:4.4f)));if(op<=0)continue;
    P c=g+d*(e*5.6f)+P{0,0,1.2f};addOn();
    for(int k=0;k<5;k++){float r=(1.6f-k*.24f)*op;P pr={0,0,0};for(int i=0;i<=30;i++){float an=i*TAU/30+t*(k&1?-3.f:2.f);P p=c+n*(cosf(an)*r)+ATAS*(sinf(an)*r);
        if(i&&(i+k)%6)line(pr,p,3.2f,C(k&1?0x20FFB0:0x40A0FF,a*op));pr=p;}}
    spot(c,1.9f*op,C(0x20E0A0,a*.45f*op));addOff();}
  // lampu peringatan
  float warn=fase(t,.9f,1.1f)*(1-fase(t,2.5f,2.7f));
  if(warn>0)for(int k=-1;k<=1;k+=2){P b=g+d*(k*1.6f)+n*1.3f;line(b,b+P{0,0,1.8f},4,C(0x304840,fa));
    bool on=((int)(t*7)+(k>0))&1;addOn();spot(b+P{0,0,1.85f},on?.38f:.12f,C(0xFF2030,a*warn*(on?1:.4f)));addOff();
    for(int q=-1;q<=1;q+=2)line(b+P{0,0,1.5f}+d*(q*.3f)+P{0,0,.2f},b+P{0,0,1.5f}-d*(q*.3f)-P{0,0,.2f},3,C(0xE8E8D0,fa*warn));}
  const float HIT=2.45f;float x=-6+(t-1.5f)*6.4f;
  Mesh m;for(int i=0;i<4;i++){float cx=x-i*2.35f;float al=a*(1-halus((fabsf(cx)-4.3f)/1.5f))*.92f;if(t>1.5f&&al>0)gerbong(m,g+d*cx,d,n,!i,-t*19,al);}
  float mid=depth(g+P{0,0,1});flush(m,mid);
  {Look L;float hit=fase(t,HIT-.08f,HIT+.5f);L.flail=.55f*fase(t,1.0f,1.5f);L.move=d*(4.5f*ease(hit))+P{0,0,2.2f*sinf(hit*3.14159f*.7f)};
   L.tumble=hit*6;L.spin=hit*4;L.tint=mixU(0xFFFFFF,0x60FFC0,fase(t,1.2f,HIT));L.brk=HIT+.25f;L.wave=.12f;L.mode=1;korban(g,t,a,L);}
  flush(m,-1e9f,mid);
  if(t>1.5f){addOn();P nose=g+d*(x+1.2f)+P{0,0,1};
    if(fabsf(x)<6){for(int k=0;k<2;k++){ImU32 c=C(0xF0FFC0,a*(k?.3f:.16f));tri(nose,nose+d*(2.8f+k)+n*(.9f-k*.4f),nose+d*(2.8f+k)-n*(.9f-k*.4f),c,C(0xF0FFC0,0),C(0xF0FFC0,0));
          tri(nose,nose+d*(2.8f+k)+ATAS*(.8f-k*.3f),nose+d*(2.8f+k)-ATAS*(.8f-k*.3f),c,C(0xF0FFC0,0),C(0xF0FFC0,0));}spot(nose,.3f,C(0xFFFFE0,a));}
    for(int i=0;i<26;i++){float born=1.5f+i*.085f,u=t-born;float bx=-6+(born-1.5f)*6.4f+.75f;if(u<0||u>1.3f||fabsf(bx)>5)continue;
      P q=g+d*(bx-u*1.4f)+P{(rnd(i)-.5f)*u,(rnd(i+1)-.5f)*u,2.05f+u*1.3f};spot(q,.2f+u*.55f,C(i&1?0x60FFC0:0x90C0FF,a*.4f*(1-u/1.3f)));}
    for(int i=0;i<40;i++){float u=fmodf(rnd(i)+t*3,1);P q=g+d*(x-u*5)+n*((rnd(i+1)-.5f)*1.5f)+P{0,0,.1f+rnd(i+2)*1.8f};if(fabsf(x-u*5)<5.5f)line(q,q-d*(.5f+rnd(i+3)),1.3f,C(0x80FFD0,a*(1-u)));}
    addOff();}
  if(t>HIT){float u=t-HIT;gelombang(g+P{0,0,1},.3f+u*5,0x40FFB0,a*(1-clamp01(u/.65f)));percik(g+P{0,0,1},u,120,3,3.5f,0x60FFC0,0xF0FFE0,a,51);
    if(u<.18f){addOn();spot(g+P{0,0,1.1f},3,C(0xF0FFF0,a*(1-u/.18f)));addOff();}
    for(int i=0;i<7;i++){float v=u-.5f-i*.12f;if(v<0||v>1.8f)continue;robe(at(g,i*.9f+v*2,.3f+v*.7f,v*1.7f),.8f,t+i,0xB0FFE0,a*.55f*(1-v/1.8f));}}
  motes(g,45,3,3,t,0x60FFC0,fa,.035f);
}

// ================= 6. SERANGAN ORBIT: kunci sasaran, satelit mengisi daya, sinar turun
static void fxOrbital(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.6f),end=fase(t,4.2f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x020818);
  const float FIRE=2.4f;
  // bidik mengunci: cincin mengecil, sudut berputar, garis silang
  if(t<FIRE&&gGround){float lock=ease(fase(t,0,1.4f)),R=4-2.7f*lock;U c=t>1.4f?0xFF2838:0x30E0FF;
    ring(g,R,.035f,c,a);ring(g,R*.55f,.02f,c,a*.8f);
    for(int i=0;i<4;i++){float an=i*TAU/4+(1-lock)*5+.785f;P p=at(g,an,R*1.18f,.08f);line(p,at(g,an+.28f,R*1.1f,.08f),4,C(c,a));line(p,at(g,an-.28f,R*1.1f,.08f),4,C(c,a));
      float b=i*TAU/4;line(at(g,b,R*.3f,.08f),at(g,b,R*1.35f,.08f),1.4f,C(c,a*.8f));}
    for(int i=0;i<72;i++){if(i>fase(t,.3f,FIRE)*72)break;float an=i*TAU/72-t;line(at(g,an,R*.72f,.07f),at(g,an,R*.82f,.07f),2,C(c,a));}}
  if(t<FIRE){P m=g+P{0,0,1};float sq=1.4f-.6f*ease(fase(t,.2f,1.4f));ImU32 c=C(t>1.4f?0xFF3040:0x40F0FF,a*((t>1.4f&&((int)(t*10)&1))?.35f:1));
    for(int x=-1;x<=1;x+=2)for(int z=-1;z<=1;z+=2){P p=m+s*(x*sq*.6f)+ATAS*(z*sq);line(p,p-s*(x*.25f),2.4f,c);line(p,p-ATAS*(z*.3f),2.4f,c);}
    float scan=fmodf(t*1.4f,1)*2.1f;line(g+s*-.6f+P{0,0,scan},g+s*.6f+P{0,0,scan},3,C(0x40F0FF,a*.7f));}
  // satelit
  P sat=g+P{0,0,6.4f-1.0f*ease(fase(t,.4f,1.6f))+4*fase(t,4.0f,5)};float open=ease(fase(t,.7f,1.6f)),ch=fase(t,1.3f,FIRE),rot=t*.8f;
  P x=s*cosf(rot*.3f)+f*sinf(rot*.3f),y=cross(ATAS,x);Mesh m;float sa=a*fase(t,.3f,.8f);
  mtube(m,sat,sat+P{0,0,.8f},s,f,.34f,.34f,.3f,.3f,10,0xC0C8D8,0x8890A8,sa);mtube(m,sat-P{0,0,.35f},sat,s,f,.15f,.15f,.34f,.34f,10,0x505870,0x383E54,sa);
  mbox(m,sat+P{0,0,.95f},s*.18f,f*.18f,ATAS*.15f,0xE0C050,sa);
  for(int k=-1;k<=1;k+=2){mbox(m,sat+x*(k*(.4f+.5f*open))+P{0,0,.45f},x*(.55f*open+.05f),y*.025f,ATAS*.025f,0x9098A8,sa);
    for(int i=0;i<3;i++)mbox(m,sat+x*(k*(.65f+i*.46f*open+.2f*open))+P{0,0,.45f},x*(.2f*open),y*.02f,ATAS*.34f,i&1?0x1848A0:0x2868D0,sa);}
  flush(m);
  for(int i=0;i<6;i++){float an=i*TAU/6+t*2.5f;P b=at(sat,an,.55f-.25f*ch,-.3f-.6f*open);line(at(sat,an,.3f,0),b,3,C(0x9098A8,sa));addOn();spot(b,.05f+.08f*ch,C(0x40E0FF,a*ch));
    if(ch>.3f&&t<FIRE)line(b,sat-P{0,0,1.25f},1.6f,C(0x80F0FF,a*ch));addOff();}
  if(t<FIRE){P core=sat-P{0,0,1.25f};addOn();spot(core,.15f+.55f*ch,C(0x30C0FF,a*ch));spot(core,.25f*ch,C(0xF0FFFF,a*ch));
    for(int i=0;i<40;i++){float u=fmodf(rnd(i)+t*1.8f,1),r=(1-u)*1.4f,an=rnd(i+1)*TAU,z=rnd(i+2)*2-1;P q=core+P{cosf(an)*r,sinf(an)*r,z*r};line(q,lerp(q,core,.25f),1.4f,C(0x90F0FF,a*u*ch));}
    line(core,g,1+3*fase(t,1.8f,FIRE),C(0xFF3040,a*fase(t,1.4f,1.7f)));addOff();}
  {Look L;L.flail=.35f*fase(t,1.4f,2);L.move={0,0,.3f*ease(fase(t,1.8f,FIRE))+1.4f*ease(fase(t,FIRE,FIRE+.7f))};
   L.tint=mixU(0xFFFFFF,0x80E0FF,fase(t,1.8f,FIRE));L.glow=fase(t,FIRE,FIRE+.3f);L.glowRgb=0xC0F8FF;L.brk=FIRE+.35f;L.wave=.6f;L.mode=2;korban(g,t,a,L);}
  if(t>=FIRE){float u=t-FIRE,w=ease(u/.15f)*(1-ease(fase(u,.9f,1.5f)));
    pilar(g,.75f*w*(1+.08f*sinf(t*60)),sat.z-g.z-.3f,0x30B0FF,a*w);pilar(g,.28f*w,sat.z-g.z-.3f,0xF0FFFF,a*w);
    addOn();for(int k=0;k<2;k++){P pr={0,0,0};for(int i=0;i<=60;i++){float q=i/60.f,an=q*14-t*16+k*3.14159f;P p=at(g,an,1.0f*w,q*5);if(i)line(pr,p,2.6f,C(0x60E0FF,a*w));pr=p;}}addOff();
    if(u<1.1f)for(int i=0;i<4;i++)bolt(g+P{0,0,.2f},at(g,rnd((int)(t*14)+i)*TAU,2.6f,.05f),(int)(t*20)+i*19,.5f,.9f,0x60D0FF,a*w);
    for(int i=0;i<3;i++){float v=u-i*.18f;if(v>0&&v<1){gelombang(g,.4f+v*5,0x40C0FF,a*(1-v));ring(g,.4f+v*6,.13f,0xA0F0FF,a*(1-v));}}
    retak(g,13,3.4f,fase(u,0,.25f),0x30B0FF,fa,91);puing(g,u,48,3,0x404858,fa,29);percik(g,u,130,3.2f,4,0x60E0FF,0xFFFFFF,a,19);
    if(u<.3f){addOn();spot(g+P{0,0,.8f},4*(1-u),C(0xE0FFFF,a*(1-u/.3f)));addOff();}
    for(int i=0;i<30;i++){float v=fmodf(rnd(i)+u*.45f,1);spot(at(g,rnd(i+1)*TAU,.3f+rnd(i+2)*1.6f,v*2.8f),.2f+v*.35f,C(0x202838,fa*.4f*(1-v)*fase(u,.6f,1.1f)));}}
}

// ================= 7. TERATAI KRISTAL: bunga mekar, menutup korban, lalu meledak
static void kelopak(P base,float an,float len,float wid,float bend,U c0,U c1,float al){
  P r={cosf(an),sinf(an),0},side={-r.y,r.x,0},prevL=base,prevC=base,prevR=base;
  for(int i=1;i<=9;i++){float q=i/9.f,e=bend*(1-.35f*q)+.9f*q*q*fase(bend,0,.8f)*.4f;
    P c=prevC+r*(cosf(e)*len/9)+ATAS*(sinf(e)*len/9);float w=wid*sinf(q*3.14159f*.93f)*(1-.25f*q);
    P L=c+side*w+ATAS*(w*.35f),R=c-side*w+ATAS*(w*.35f);
    float lit=.5f+.5f*sinf(an*2+q*3);U k=mixU(c0,c1,q),k2=mixU(k,0xFFFFFF,lit*.35f);
    tri(prevL,L,c,C(k,al*.85f),C(k,al*.85f),C(k2,al*.9f));tri(prevL,c,prevC,C(k,al*.85f),C(k2,al*.9f),C(k2,al*.9f));
    tri(prevC,c,R,C(k2,al*.7f),C(k2,al*.7f),C(k,al*.8f));tri(prevC,R,prevR,C(k2,al*.7f),C(k,al*.8f),C(k,al*.8f));
    ImU32 edge=C(0xF0FFFF,al*.9f);line(prevL,L,1.1f,edge);line(prevR,R,1.1f,edge);line(prevC,c,.7f,C(c1,al*.8f));
    prevL=L;prevC=c;prevR=R;}
}
static void fxLotus(P g,float t,float a){
  float app=ease(t/.8f),end=fase(t,4.2f,5),fa=a*(1-end);gelap(app*(1-end)*a,0x08001A);
  const float POP=3.1f;
  addOn();disc(g,3.3f*app,C(0x8040FF,fa*.4f),C(0x200060,0));addOff();
  rune(g,2.9f*app,t*.4f,24,0xB080FF,fa);
  for(int i=0;i<6;i++){float u=fmodf(t*.45f+i/6.f,1);ring(g,u*3,.015f,0xFF90E0,fa*(1-u));}
  // sudut kelopak: mekar (rebah) -> menutup (tegak ke dalam) -> terbuka meledak
  float bud=ease(fase(t,1.6f,2.7f)),burst=ease(fase(t,POP,POP+.35f));
  auto bunga=[&](bool back){float mid=depth(g+P{0,0,1});
    for(int ly=0;ly<3;ly++){int n=ly==0?10:ly==1?8:6;
      for(int i=0;i<n;i++){float an=i*TAU/n+ly*.35f+t*.12f,gr=ease(fase(t,.15f+ly*.25f+i*.02f,.9f+ly*.25f+i*.02f));if(gr<=0)continue;
        float openA=.18f+ly*.32f,closeA=1.62f+ly*.14f,bend=openA+(closeA-openA)*bud;bend+=(.05f-bend)*burst;
        P base=at(g,an,.55f-ly*.12f+burst*(1+ly*.5f),.08f+ly*.04f+burst*.4f*ly);
        if((depth(base)>mid)!=back)continue;
        kelopak(base,an,(2.3f-ly*.28f)*gr*(1+.18f*bud),(.45f-ly*.06f)*gr,bend,ly==0?0x3818A0:ly==1?0x7028C0:0xC040C0,ly==0?0x60E0FF:ly==1?0xFF80E0:0xFFE0F8,fa*(1-fase(t,POP+.3f,POP+1.1f)));}}};
  bunga(true);
  {Look L;L.move={0,0,.65f*ease(fase(t,.8f,1.8f))};L.spin=halus(fase(t,.8f,3))*5;L.flail=.2f*fase(t,.8f,1.4f);
   L.tint=mixU(0xFFFFFF,0xE0A0FF,fase(t,1.4f,2.8f));L.glow=.8f*fase(t,2.4f,POP);L.glowRgb=0xFF90F0;L.brk=POP;L.wave=.1f;L.mode=1;korban(g,t,a,L);}
  bunga(false);
  // benang sari bercahaya
  if(t<POP){float k=ease(fase(t,.7f,1.3f));addOn();for(int i=0;i<12;i++){float an=i*TAU/12-t*.6f;P pr=at(g,an,.3f,.1f);
      for(int j=1;j<=8;j++){float q=j/8.f;P p=at(g,an+q*.5f,.3f+.55f*sinf(q*2.4f),q*1.5f*k);line(pr,p,1.3f,C(0xFFD080,a*.8f*k));pr=p;}spot(pr,.07f,C(0xFFF0A0,a*k));}addOff();}
  // serpihan kristal mengorbit lalu menghujam ke bunga
  for(int i=0;i<16;i++){float in=ease(fase(t,2.55f+i*.02f,POP)),an=i*TAU/16+t*1.8f,app_=ease(fase(t,.8f+i*.05f,1.3f+i*.05f));
    if(t>=POP||app_<=0)continue;P c=lerp(at(g,an,2.5f,2.2f+.4f*sinf(t*3+i)),g+P{0,0,1.5f},in*in),d=unit(g+P{0,0,1.3f}-c,ATAS),x=unit(cross(d,ATAS),camSide())*(.09f*app_),y=cross(d,x);
    Mesh m;P tip=c+d*(.34f*app_),bk=c-d*(.2f*app_);P q[4]={c+x,c+y,c-x,c-y};
    for(int k=0;k<4;k++){face(m,tip,q[k],q[(k+1)&3],0xA0F0FF,fa);face(m,bk,q[(k+1)&3],q[k],0x8060FF,fa);}flush(m);
    line(c-d*(.2f+in*1.2f),c,2,C(0x90E0FF,fa*(.3f+in*.5f)));}
  if(t>POP){float u=t-POP;pilar(g,.3f*(1-fase(u,0,1)),5.5f*ease(u/.2f),0xC070FF,a*(1-fase(u,.2f,1.2f)));
    gelombang(g+P{0,0,.8f},.4f+u*5.5f,0xD080FF,a*(1-clamp01(u/.75f)));
    for(int i=0;i<90;i++){float an=rnd(i)*TAU,z=rnd(i+1)*2-1,r=sqrtf(1-z*z);P d={cosf(an)*r,sinf(an)*r,z};float e=(1.5f+rnd(i+2)*3)*ease(u/.9f);
      P q=g+P{0,0,1.5f}+d*e-P{0,0,u*u*(.6f+rnd(i+3))};if(q.z<g.z+.05f)q.z=g.z+.05f;float sz=(.05f+rnd(i+4)*.11f)*(1-end);
      P x=spinAt(P{sz,0,0},P{0,0,0},unit(P{rnd(i),rnd(i+5),1},ATAS),u*7+i);
      tri(q+d*(sz*2),q+x,q-x,C(0xFFFFFF,fa),C(i&1?0x60E0FF:0xFF80E0,fa),C(i&1?0x3060C0:0x9030A0,fa));}
    if(u<.22f){addOn();spot(g+P{0,0,1.5f},3.2f,C(0xFFF0FF,a*(1-u/.22f)));addOff();}}
  for(int i=0;i<70;i++){float u=fmodf(rnd(i)+t*(.1f+rnd(i+1)*.12f),1);P q=at(g,rnd(i+2)*TAU+t*.3f,.4f+rnd(i+3)*2.8f,u*4);
    addOn();spot(q,.022f+.022f*rnd(i+4),C(i&1?0xFF90E0:0x80E0FF,fa*app*sinf(u*3.14159f)));addOff();}
}

// ================= 8. BANGAU KERTAS: lembaran melipat korban, lalu jadi kawanan bangau
static void bangau(P c,P d,float sz,float flap,U rgb,float al){
  d=unit(d,P{1,0,0});P s=unit(cross(d,ATAS),P{0,1,0}),u=cross(s,d);
  P front=c+d*(.45f*sz),back=c-d*(.45f*sz),keel=c-u*(.22f*sz),top=c+u*(.05f*sz);
  U dk=mixU(rgb,0x403050,.35f),md=mixU(rgb,0x808090,.15f);
  tri(front,top,keel,C(rgb,al),C(rgb,al),C(dk,al));tri(back,top,keel,C(md,al),C(md,al),C(dk,al));
  P neck=front+d*(.4f*sz)+u*(.45f*sz),beak=neck+d*(.28f*sz)-u*(.1f*sz),tail=back-d*(.5f*sz)+u*(.45f*sz);
  tri(front,c+d*(.15f*sz),neck,C(rgb,al),C(md,al),C(rgb,al));tri(neck,neck-u*(.12f*sz),beak,C(rgb,al),C(dk,al),C(dk,al));
  tri(back,c-d*(.15f*sz),tail,C(md,al),C(dk,al),C(rgb,al));
  for(int k=-1;k<=1;k+=2){P tip=c+s*(k*cosf(flap)*sz*1.05f)+u*(sinf(flap)*sz*.85f)-d*(.12f*sz);
    tri(front,tip,top,C(rgb,al),C(k>0?rgb:md,al),C(md,al));tri(top,tip,back,C(md,al),C(k>0?rgb:md,al),C(dk,al));
    line(front,tip,.8f,C(0x605070,al*.8f));line(top,tip,.7f,C(0x605070,al*.6f));line(back,tip,.8f,C(0x605070,al*.8f));}
}
static void lembar(P c,P x,P y,U rgb,float al){ // kertas dengan garis lipatan
  P q[4]={c-x-y,c+x-y,c+x+y,c-x+y};
  tri(q[0],q[1],q[2],C(rgb,al),C(mixU(rgb,0xA090A0,.4f),al),C(rgb,al));tri(q[0],q[2],q[3],C(rgb,al*.96f),C(rgb,al*.96f),C(mixU(rgb,0xFFFFFF,.5f),al));
  for(int i=0;i<4;i++)line(q[i],q[(i+1)&3],1,C(0x80607C,al));line(q[0],q[2],.8f,C(0xB090A8,al));line(q[1],q[3],.8f,C(0xB090A8,al));
}
static void fxOrigami(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.7f),end=fase(t,4.3f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x180A14);
  static const U PAP[5]={0xFFF8F0,0xFFB0C0,0xF04058,0xFFD890,0xB8E0FF};
  addOn();disc(g,3*app,C(0xFFB0C0,fa*.3f),C(0x602040,0));addOff();
  if(gGround){ // pola lipatan di tanah
    for(int k=1;k<=3;k++){float r=k*.95f*app,rot=k*.39f+t*(k&1?.25f:-.25f);for(int i=0;i<8;i++){P p=at(g,i*TAU/8+rot,r,.06f),q=at(g,(i+1)*TAU/8+rot,r,.06f);
        line(p,q,2,C(0xFFD0D8,fa));line(p,at(g,(i+.5f)*TAU/8+rot,r*.55f,.06f),1,C(0xFF90A8,fa*.8f));line(q,at(g,(i+.5f)*TAU/8+rot,r*.55f,.06f),1,C(0xFF90A8,fa*.8f));}}}
  const float FOLD=2.0f,LEPAS=3.0f;
  // bangau pendatang berputar lalu menempel
  for(int i=0;i<18;i++){float in=fase(t,1.2f+i*.035f,FOLD+i*.02f);if(t<.25f+i*.04f||in>=1)continue;
    float an=i*TAU/18+t*2.6f,r=(2.9f-.4f*sinf(i*1.3f))*(1-in*in*.85f);P c=at(g,an,r,.6f+rnd(i)*2.2f*(1-in)+in*.8f);
    bangau(c,P{-sinf(an),cosf(an),0},.34f*app,sinf(t*11+i)*.8f,PAP[i%5],a*fase(t,.25f+i*.04f,.5f+i*.04f));}
  float crush=ease(fase(t,2.55f,LEPAS));
  {Look L;L.flail=.3f*fase(t,.6f,1.2f)*(1-fase(t,FOLD,2.4f));L.move={0,0,.6f*ease(fase(t,1.3f,2.2f))};L.spin=halus(fase(t,1.4f,2.5f))*3;
   L.tint=mixU(0xFFFFFF,0xFFD8E0,fase(t,1.2f,2.2f));L.alpha=1-fase(t,2.35f,2.55f);if(L.alpha>0)korban(g,t,a,L);}
  P ctr=g+P{0,0,1.5f};
  if(t>1.55f&&t<LEPAS){ // enam lembar menutup menjadi kubus, lalu diremas
    float cl=ease(fase(t,1.55f,2.4f)),R=(.72f-.5f*crush),rot=t*1.2f+crush*crush*9;
    P X={cosf(rot),sinf(rot),0},Y={-sinf(rot),cosf(rot),0};P N[6]={X,X*-1,Y,Y*-1,ATAS,ATAS*-1},U_[6]={Y,Y,X,X,X,X},V_[6]={ATAS,ATAS,ATAS,ATAS,Y,Y};
    int ord[6]={0,1,2,3,4,5};std::sort(ord,ord+6,[&](int i,int j){return depth(ctr+N[i])>depth(ctr+N[j]);});
    for(int k=0;k<6;k++){int i=ord[k];float h=R*(i<4?1.35f-.35f*crush:1);P o=ctr+N[i]*(R+(1-cl)*2.6f);if(i<4)o=ctr+N[i]*(R+(1-cl)*2.6f);else o=ctr+N[i]*(R*(1.35f-.35f*crush)+(1-cl)*2.6f);
      lembar(o,U_[i]*R,V_[i]*h,PAP[i%3],a*.97f*cl);}
    addOn();for(int i=0;i<6;i++)glow(ctr+N[i]*(R*1.5f),ctr+N[i]*(R*(1.5f+crush*1.5f)),2*crush,0xFFC0D0,a*crush);spot(ctr,.5f+crush,C(0xFFE0E8,a*.5f*crush));addOff();}
  if(t>=LEPAS){float u=t-LEPAS;
    gelombang(ctr,.3f+u*4.5f,0xFF90B0,a*(1-clamp01(u/.7f)));
    if(u<.2f){addOn();spot(ctr,2.8f,C(0xFFF0F0,a*(1-u*5)));addOff();}
    // bangau raksasa memimpin kawanan ke langit
    P big=ctr+s*(u*u*.9f)+P{0,0,u*1.9f};bangau(big,s*(.3f+u)+ATAS*.8f+f*.2f,1.25f*ease(u/.35f),sinf(t*6)*.75f,0xFFF8F0,fa);
    for(int i=0;i<34;i++){float an=rnd(i)*TAU+u*(1+rnd(i+1)),r=ease(u/.8f)*(1+rnd(i+2)*2.2f),z=(rnd(i+3)-.25f)*1.6f*ease(u/.5f)+u*u*(.5f+rnd(i+4));
      P c=at(ctr,an,r,z),d={-sinf(an),cosf(an),.7f};bangau(c,d,.2f+rnd(i+5)*.16f,sinf(t*(10+rnd(i)*5)+i)*.85f,PAP[i%5],fa);
      if(i%3==0){addOn();line(c,c-d*.6f,1.4f,C(0xFFD0E0,fa*.5f));addOff();}}
    for(int i=0;i<150;i++){float v=u*(.35f+rnd(i)*.5f),r=(.3f+rnd(i+1)*3)*ease(u/.7f),z=2+rnd(i+2)*2*ease(u/.4f)-v*v*2-v;
      petal(at(g,rnd(i+3)*TAU+u,r,z<.05f?.05f:z),.04f+rnd(i+4)*.04f,u*8*(z>.05f)+i,PAP[i%5],fa*(1-clamp01((u-1.2f)/.8f)));}}
  motes(g,40,2.6f,3.6f,t,0xFFC8D8,fa*app,.03f);
}
