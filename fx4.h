// ===== Malaikat (karakter penuh) + 6 efek futuristik orisinal =====
// Pembuat: Tristan (Nocturnall)
// perbesar sementara di sekitar titik tumpu c (posisi c di layar tidak bergeser)
struct Besar{P o;float k;Besar(P c,float f):o(org),k(scl){
    P w=org+(c-org)*scl;float n=scl*f;if(fabsf(n-1)<.001f)n=1.001f;org=(w-c*n)*(1/(1-n));scl=n;}
  ~Besar(){org=o;scl=k;}};
static void msphere(Mesh&m,P c,P x,P y,P z,U k,float al){ // x,y,z = jari-jari per sumbu
  for(int j=0;j<8;j++){float e0=-1.5708f+j*.3927f,e1=e0+.3927f;
    for(int i=0;i<14;i++){float a=i*TAU/14,b=(i+1)*TAU/14;auto p=[&](float u,float v){return c+x*(cosf(u)*cosf(v))+y*(sinf(u)*cosf(v))+z*sinf(v);};
      mquad(m,p(a,e0),p(b,e0),p(b,e1),p(a,e1),k,al);}}
}
static void mcyl(Mesh&m,P a,P b,float r0,float r1,U k,U k2,float al,int n=10){ // tabung arah bebas
  P d=unit(b-a,ATAS),u=unit(cross(d,P{.31f,.95f,.05f}),P{1,0,0}),v=cross(d,u);mtube(m,a,b,u,v,r0,r0,r1,r1,n,k,k2,al);
}

// ================= MALAIKAT: enam sayap berbulu, jubah berlipat, zirah emas, pedang cahaya
static void bulu(P root,P tip,P wide,float al,U base,U ujung){
  P mid=lerp(root,tip,.55f),q=lerp(root,tip,.86f);
  tri(root,mid+wide,mid,C(base,al),C(base,al),C(mixU(base,0xFFFFFF,.6f),al));tri(mid+wide,q+wide*.6f,mid,C(base,al),C(ujung,al),C(mixU(base,0xFFFFFF,.6f),al));
  tri(q+wide*.6f,tip,mid,C(ujung,al),C(ujung,al*.9f),C(0xFFFFFF,al));
  tri(root,mid,mid-wide*.7f,C(base,al),C(0xFFFFFF,al),C(0xD8D0F0,al));tri(mid,tip,mid-wide*.7f,C(0xFFFFFF,al),C(ujung,al*.9f),C(0xD8D0F0,al));
  line(root,lerp(root,tip,.92f),.7f,C(0xC8A860,al*.85f));
}
static void sayap(P root,P s,P back,float side,float span,float lift,float flap,float open,float al){
  if(open<=0)return;P u=ATAS;
  P sh=root+back*.05f,el=sh+s*(side*span*.34f*open)+u*(span*(lift+flap*.35f)*open),
    wr=el+s*(side*span*.34f*open)+u*(span*(lift*.45f+flap*.7f)*open),tp=wr+s*(side*span*.3f*open)+u*(span*(-.12f+flap)*open);
  auto bone=[&](float q){return q<.34f?lerp(sh,el,q/.34f):q<.68f?lerp(el,wr,(q-.34f)/.34f):lerp(wr,tp,(q-.68f)/.32f);};
  // tiga lapis: bulu terbang panjang, sekunder, penutup pendek
  static const float LEN[3]={.62f,.4f,.2f},WID[3]={.055f,.06f,.055f};static const int N[3]={20,18,16};
  for(int ly=0;ly<3;ly++)for(int i=0;i<N[ly];i++){float q=(i+.5f)/N[ly];P r=bone(q)+back*(.03f*(2-ly));
    float fan=halus((q-.45f)/.55f);P d=unit(u*(-1+fan*.75f)+s*(side*(.1f+fan*1.05f)),u*-1);
    float len=span*LEN[ly]*(.55f+.55f*sinf(q*2.5f+.35f))*open*(1+.04f*sinf(flap*9+i));
    P wd=unit(cross(d,back),s)*(span*WID[ly]*side);
    bulu(r,r+d*len,wd,al*.94f,ly==2?0xE8E0F8:ly==1?0xB8B4E0:0x9098D0,ly==0?0xFFC850:ly==1?0xFFE8A8:0xFFF8E8);}
  for(int i=0;i<12;i++)line(bone(i/12.f),bone((i+1)/12.f),3.4f*(1-i/16.f),C(0xFFF6DC,al));
}
static void fxAngel(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0}),fr=f*-1; // fr = arah hadap (ke kamera)
  float down=ease(t/1.4f),take=ease(fase(t,3.1f,4.6f)),end=fase(t,4.4f,5),fa=a*(1-end),app=ease(t/.6f);
  gelap(app*(1-end)*a,0x0A0820);
  addOn();disc(g,3*app,C(0xFFE890,fa*.45f),C(0xFFC040,0));
  for(int i=0;i<12;i++){float an=i*TAU/12+t*.25f;tri(g+P{0,0,7},at(g,an,1.1f,.05f),at(g,an+.2f,1.1f,.05f),C(0xFFF6C8,fa*.2f*app),C(0xFFF0B0,0),C(0xFFF0B0,0));}
  addOff();rune(g,2.3f*app,t*.3f,16,0xFFD860,fa);rune(g,1.35f*app,-t*.5f,9,0xFFF0B0,fa);
  P o=g+f*1.15f+P{0,0,1.05f+3.4f*(1-down)+.07f*sinf(t*2.4f)+2.6f*take}; // kaki malaikat
  {Besar besar(o,1.3f);
  float al=fa*fase(t,.1f,.8f),open=ease(fase(t,.35f,1.5f)),flap=sinf(t*3.1f)*.09f*open;
  P chest=o+ATAS*1.72f,head=o+ATAS*2.28f;
  // lingkaran suci di belakang kepala
  addOn();spot(head+f*.2f,.75f,C(0xFFE080,al*.45f));
  for(int i=0;i<28;i++){float an=i*TAU/28+t*.2f,r1=i&1?.62f:.85f;P d=s*cosf(an)+ATAS*sinf(an);line(head+f*.2f+d*.44f,head+f*.2f+d*r1,i&1?1.f:1.8f,C(0xFFE890,al*.8f));}
  addOff();
  // enam sayap
  sayap(chest+ATAS*.12f,s,f,-1,2.7f,.42f,flap,open,al);sayap(chest+ATAS*.12f,s,f,1,2.7f,.42f,flap,open,al);
  sayap(chest-ATAS*.1f,s,f,-1,2.1f,.05f,flap*.7f,open,al);sayap(chest-ATAS*.1f,s,f,1,2.1f,.05f,flap*.7f,open,al);
  sayap(chest-ATAS*.35f,s,f,-1,1.45f,-.3f,flap*.4f,open,al);sayap(chest-ATAS*.35f,s,f,1,1.45f,-.3f,flap*.4f,open,al);
  // badan: jubah berlipat, torso, zirah, leher, kepala, rambut
  Mesh m;
  static const float Z[7]={0,.3f,.62f,.95f,1.2f,1.32f,1.4f},R[7]={.55f,.46f,.36f,.27f,.19f,.185f,.2f};
  for(int j=0;j<6;j++)for(int i=0;i<24;i++){auto p=[&](int lv,int k){float an=k*TAU/24,pl=1+(lv<4?.16f*(1-lv/4.f)*(k&1?1:-1):0);
      float wave=lv<3?sinf(t*4+k*.9f)*.05f*(3-lv):0;return o+s*(cosf(an)*(R[lv]*pl+wave))+f*(sinf(an)*R[lv]*.7f*pl)+ATAS*(Z[lv]+(lv?0:.08f*sinf(k*1.7f+t*3)));};
    mquad(m,p(j,i),p(j,i+1),p(j+1,i+1),p(j+1,i),j==0?(i&1?0xE8C060:0xFFE090):(i&1?0xD8D4EC:0xFFFFFF),al);}
  mtube(m,o+ATAS*1.34f,o+ATAS*1.45f,s,f,.215f,.16f,.215f,.16f,16,0xE8B830,0xFFD860,al);          // sabuk
  mtube(m,o+ATAS*1.45f,o+ATAS*1.92f,s,f,.2f,.14f,.3f,.17f,16,0xF4F0FF,0xE0DCF4,al);              // torso
  mtube(m,o+ATAS*1.6f+fr*.015f,o+ATAS*1.9f+fr*.02f,s,f,.21f,.15f,.3f,.18f,16,0xE8B830,0xC89420,al); // zirah dada
  mtube(m,o+ATAS*1.92f,o+ATAS*1.99f,s,f,.3f,.17f,.1f,.09f,16,0xFFD860,0xE8B830,al);
  msphere(m,chest+fr*.19f,s*.065f,f*.05f,ATAS*.085f,0x60E0FF,al);
  mcyl(m,o+ATAS*1.96f,o+ATAS*2.12f,.075f,.07f,0xFFD8B8,0xF4C8A8,al);
  msphere(m,head+f*.045f+ATAS*.035f,s*.2f,f*.19f,ATAS*.22f,0xE8B850,al);                        // rambut belakang
  msphere(m,head+fr*.025f,s*.15f,f*.15f,ATAS*.18f,0xFFDCC0,al);                                 // wajah
  for(int k=-1;k<=1;k+=2){P sh=chest+s*(k*.34f)+ATAS*.12f;msphere(m,sh,s*.16f,f*.14f,ATAS*.12f,0xFFD048,al);
    face(m,sh+s*(k*.14f),sh+s*(k*.34f)+ATAS*.16f,sh-ATAS*.08f,0xE8B830,al);
    for(int i=0;i<4;i++){P p0=head+s*(k*(.13f+i*.02f))+f*(.03f*i)+ATAS*(.08f-i*.02f),p1=head+s*(k*(.24f+i*.035f+.02f*sinf(t*3+i)))+f*(.05f*i)-ATAS*(.42f+i*.06f);
      face(m,p0,p0+s*(k*.07f),p1,i&1?0xFFD870:0xE0A840,al);}}
  flush(m);
  // wajah: alis, mata bercahaya, hidung, bibir, mahkota
  P muka=head+fr*.185f;
  for(int k=-1;k<=1;k+=2){P e=muka+s*(k*.058f)+ATAS*.015f;line(e-s*.03f,e+s*.03f,1.6f,C(0x2868A0,al));addOn();spot(e,.026f,C(0x80F0FF,al));addOff();
    line(e-s*.036f+ATAS*.04f,e+s*.034f+ATAS*(.048f+.006f*k),1.1f,C(0xB07830,al));
    line(muka+s*(k*.02f)+ATAS*.13f,head+s*(k*.16f)+fr*.12f+ATAS*.04f,3,C(0xF0C860,al));}
  line(muka+ATAS*.005f,muka-ATAS*.045f+fr*.01f,.9f,C(0xD09878,al));line(muka-s*.032f-ATAS*.085f,muka+s*.032f-ATAS*.085f,1.7f,C(0xD86870,al));
  for(int i=-2;i<=2;i++){P b=head+s*(i*.062f)+fr*(.15f-.012f*i*i)+ATAS*.145f;tri(b-s*.026f,b+s*.026f,b+ATAS*(i?.09f:.17f),C(0xE8B830,al),C(0xE8B830,al),C(0xFFF8C0,al));}
  addOn();spot(head+fr*.17f+ATAS*.16f,.032f,C(0x80E0FF,al));
  for(int k=0;k<2;k++){P c=head+ATAS*(.42f+.025f*sinf(t*3+k));P pr={0,0,0};for(int i=0;i<=30;i++){float an=i*TAU/30;P p=c+s*(cosf(an)*(.27f+k*.08f))+f*(sinf(an)*(.13f+k*.04f));if(i)line(pr,p,k?1.4f:3,C(k?0xFFF8D0:0xFFC830,al));pr=p;}}
  addOff();
  // lipatan jubah dan garis emas
  for(int i=-2;i<=2;i++)line(o+s*(i*.06f)+fr*.14f+ATAS*1.3f,o+s*(i*.2f)+fr*(.38f)+ATAS*.06f,.8f,C(0xB0A8D8,al*.8f));
  line(o+fr*.16f+ATAS*1.34f,o+fr*.4f+ATAS*.12f,3,C(0xE8B830,al));
  // lengan: tangan kanan memegang pedang, tangan kiri terulur ke korban
  float raise=ease(fase(t,1.7f,2.3f)),swing=ease(fase(t,2.65f,2.85f)),reach=ease(fase(t,3.0f,3.5f));
  Mesh arm;auto lengan=[&](P sh,P el,P hd){mcyl(arm,sh,el,.1f,.075f,0xF4F0FF,0xE0DCF4,al);mcyl(arm,el,lerp(el,hd,.72f),.085f,.05f,0xFFD048,0xD8A020,al);
    mcyl(arm,lerp(el,hd,.72f),hd,.042f,.04f,0xFFDCC0,0xF4C8A8,al);msphere(arm,hd,s*.055f,f*.045f,ATAS*.065f,0xFFDCC0,al);};
  P shR=chest+s*-.36f+ATAS*.1f,shL=chest+s*.36f+ATAS*.1f;
  P hR=lerp(lerp(o+s*-.48f+fr*.4f+ATAS*1.45f,o+s*-.55f+fr*.3f+ATAS*2.75f,raise),o+s*-.15f+fr*.75f+ATAS*1.2f,swing);
  P hL=lerp(o+s*.62f+fr*.35f+ATAS*1.4f,o+s*.25f+fr*1.0f+ATAS*1.15f,reach);
  lengan(shR,lerp(shR,hR,.5f)+s*-.18f-ATAS*.12f,hR);lengan(shL,lerp(shL,hL,.5f)+s*.18f-ATAS*.14f,hL);flush(arm);
  for(int k=0;k<4;k++){P b=hL+s*(-.045f+k*.03f);line(b,b+fr*.1f-ATAS*(.05f+.01f*k),2,C(0xF4C8A8,al));}
  // pedang cahaya
  P bd=unit(lerp(lerp(ATAS*-1+fr*.15f,ATAS+s*-.2f,raise),fr*.8f+ATAS*-.5f+s*.3f,swing),ATAS),bs=unit(cross(bd,fr),s);
  P gd=hR+bd*.14f,tipS=gd+bd*1.75f;
  tri(gd+bs*.09f,gd-bs*.09f,tipS,C(0xFFF0B0,al),C(0xFFF0B0,al),C(0xFFFFFF,al));tri(gd+bs*.09f,tipS,gd+bd*1.45f+bs*.11f,C(0xFFD860,al),C(0xFFFFFF,al),C(0xFFE890,al));
  line(gd,tipS,1.4f,C(0xC89420,al));line(gd-bs*.3f,gd+bs*.3f,5,C(0xE8B830,al));line(gd,hR-bd*.2f,4,C(0x6048A0,al));
  addOn();spot(gd,.09f,C(0x80E0FF,al));spot(hR-bd*.23f,.06f,C(0xFFD050,al));glow(gd+bd*.1f,tipS,1.8f,0xFFD850,al*.8f);
  if(t>2.65f&&t<3.1f){float k=1-fase(t,2.85f,3.1f);P pr={0,0,0};for(int i=0;i<=16;i++){float q=i/16.f*swing,an=2.0f-q*3.0f;P p=hR+s*(cosf(an)*-.6f)+fr*(q*1.3f)+ATAS*(sinf(an)*1.8f);
      if(i)line(pr,p,14*(i/16.f),C(0xFFE890,al*k*.7f));pr=p;}}
  addOff();}
  P hL=lerp(o+s*.62f+fr*.35f+ATAS*1.4f,o+s*.25f+fr*1.0f+ATAS*1.15f,ease(fase(t,3.0f,3.5f)));hL=o+(hL-o)*1.3f;
  // korban: terangkat, tertebas cahaya, jiwanya disambut
  {Look L;L.move={0,0,.5f*ease(fase(t,1.2f,2.4f))};L.flail=.2f*fase(t,1,1.6f);L.tint=mixU(0xFFFFFF,0xFFE8B0,fase(t,1.4f,2.7f));
   L.glow=.8f*fase(t,2.2f,2.85f);L.glowRgb=0xFFE080;L.brk=2.95f;L.wave=.7f;L.mode=2;korban(g,t,a,L);}
  if(t>2.82f){float u=t-2.82f;gelombang(g+P{0,0,1.1f},.3f+u*5,0xFFE080,a*(1-clamp01(u/.7f)));pilar(g,.4f*(1-fase(u,.3f,1.4f)),7*ease(u/.3f),0xFFD860,a*(1-fase(u,.5f,1.7f)));
    percik(g+P{0,0,1.1f},u,90,2.6f,2,0xFFF0A0,0xFFFFFF,a,61);if(u<.18f){addOn();spot(g+P{0,0,1.2f},3,C(0xFFFBE8,a*(1-u/.18f)));addOff();}}
  if(t>3.2f){P soulAt=lerp(g+P{0,0,.5f},hL-ATAS*.9f,take*.9f);addOn();spot(soulAt+ATAS*.9f,.3f+.05f*sinf(t*9),C(0xFFF0B0,fa*.8f));spot(soulAt+ATAS*.9f,.1f,C(0xFFFFFF,fa));
    for(int i=0;i<3;i++){P pr={0,0,0};for(int k=0;k<=16;k++){P p=at(soulAt+ATAS*.9f,t*5+i*2.1f+k*.22f,.42f,.14f*sinf(k*.5f+i));if(k)line(pr,p,2.4f*k/16.f,C(0xFFE890,fa*k/16.f));pr=p;}}addOff();}
  // bulu berguguran
  for(int i=0;i<46;i++){float u=fmodf(rnd(i)+t*(.1f+rnd(i+1)*.09f),1);P q=at(g,rnd(i+2)*TAU+sinf(t+i)*.3f,.5f+rnd(i+3)*2.6f,(1-u)*4.6f);
    P d=s*(cosf(t*2+i)*.14f)+ATAS*(sinf(t*2+i)*.07f);bulu(q-d,q+d,ATAS*.04f,fa*app*sinf(u*3.14159f),0xFFFFFF,0xFFE090);}
  motes(g,60,2.8f,5,t,0xFFF0A0,fa,.035f);
}

// ================= 1. MECHA ALGOJO: robot tempur mendarat, menembak meriam dada
static void fxMecha(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.5f),end=fase(t,4.4f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x08040A);
  P d=unit(s*-1-f*.45f,s*-1),n=cross(ATAS,d); // d = arah hadap robot
  const float LAND=1.0f,FIRE=2.75f;
  float fall=fase(t,.15f,LAND),fly=fase(t,3.9f,4.9f),crouch=t<LAND?0:(1-ease(fase(t,1.35f,2.0f)))*ease(fase(t,LAND,LAND+.08f));
  P base=g+s*2.9f+P{0,0,9*(1-fall*fall)+11*fly*fly};
  if(t<LAND){ring(g+s*2.9f,1.6f-fall,.06f,0xFF4030,a);for(int i=0;i<4;i++)line(at(g+s*2.9f,i*TAU/4+t*3,.4f,.07f),at(g+s*2.9f,i*TAU/4+t*3,1.8f-fall,.07f),2,C(0xFF4030,a));}
  float z=1.55f-.55f*crouch;{Besar besar(base,1.3f);P hip=base+P{0,0,z};Mesh m;
  for(int k=-1;k<=1;k+=2){P h=hip+n*(k*.42f),knee=base+n*(k*.62f)+d*(.45f+.35f*crouch)+P{0,0,.85f-.3f*crouch},ank=base+n*(k*.66f)-d*.1f+P{0,0,.22f};
    msphere(m,h,d*.17f,n*.17f,ATAS*.17f,0x30343E,fa);mcyl(m,h,knee,.19f,.14f,0x9098A8,0x70788A,fa,8);msphere(m,knee,d*.17f,n*.17f,ATAS*.17f,0xE06028,fa);
    mcyl(m,knee,ank,.16f,.22f,0x606878,0x484E5E,fa,8);mcyl(m,knee-d*.18f,ank-d*.18f+ATAS*.15f,.05f,.05f,0xC8D0E0,0xA0A8B8,fa,6);
    mbox(m,ank+d*.16f-ATAS*.11f,d*.42f,n*.22f,ATAS*.11f,0x30343E,fa);mbox(m,ank+d*.55f-ATAS*.14f,d*.08f,n*.16f,ATAS*.07f,0xE06028,fa);}
  P chest=hip+ATAS*.85f+d*(.1f+.2f*crouch);
  mbox(m,hip+ATAS*.05f,d*.25f,n*.38f,ATAS*.18f,0x484E5E,fa);mcyl(m,hip+ATAS*.15f,chest-ATAS*.35f,.22f,.3f,0x30343E,0x24262E,fa);
  mbox(m,chest,d*.45f,n*.68f,ATAS*.42f,0x8088A0,fa);mbox(m,chest+d*.47f+ATAS*.2f,d*.04f,n*.52f,ATAS*.14f,0xE06028,fa);
  mbox(m,chest-d*.55f+ATAS*.05f,d*.18f,n*.4f,ATAS*.38f,0x30343E,fa);
  mcyl(m,chest+d*.44f-ATAS*.1f,chest+d*.62f-ATAS*.1f,.24f,.2f,0x30343E,0x50566A,fa,12);
  P hd=chest+ATAS*.66f+d*.12f;mbox(m,hd,d*.24f,n*.22f,ATAS*.18f,0x9098A8,fa);mbox(m,hd+d*.25f+ATAS*.02f,d*.02f,n*.18f,ATAS*.05f,0xFF3028,fa);
  mcyl(m,hd+n*.2f+ATAS*.1f,hd+n*.3f+ATAS*.55f,.025f,.012f,0xC8D0E0,0xA0A8B8,fa,5);
  float aim=ease(fase(t,1.9f,2.4f));
  for(int k=-1;k<=1;k+=2){P sh=chest+n*(k*.92f)+ATAS*.18f;mbox(m,sh+ATAS*.1f,d*.36f,n*.27f,ATAS*.26f,0x9098A8,fa);mbox(m,sh+ATAS*.39f,d*.3f,n*.22f,ATAS*.04f,0xE06028,fa);
    for(int i=0;i<4;i++)mcyl(m,sh+ATAS*(.02f+(i/2)*.17f)+n*(k*.1f*(i&1?1:-1))+d*.3f,sh+ATAS*(.02f+(i/2)*.17f)+n*(k*.1f*(i&1?1:-1))+d*.44f,.055f,.055f,0x24262E,0xFF5030,fa,8);
    P el=sh-ATAS*.6f+d*(.1f+.25f*aim)+n*(k*.08f),hand=el+unit(d*(.3f+aim)-ATAS*(1-aim),d)*.75f;
    mcyl(m,sh,el,.15f,.12f,0x606878,0x484E5E,fa,8);msphere(m,el,d*.13f,n*.13f,ATAS*.13f,0x30343E,fa);mcyl(m,el,hand,.19f,.15f,0x8088A0,0x60687C,fa,8);
    for(int i=0;i<3;i++){P o=n*(cosf(i*2.09f+t*14*aim)*.08f)+ATAS*(sinf(i*2.09f+t*14*aim)*.08f);mcyl(m,hand+o,hand+o+unit(hand-el,d)*.42f,.04f,.04f,0x30343E,0x24262E,fa,6);}}
  if(t>.15f)flush(m);
  addOn();spot(hd+d*.28f,.1f,C(0xFF3020,fa*fase(t,1.6f,1.8f)));P core=chest+d*.66f-ATAS*.1f;spot(core,.13f,C(0x40E0FF,fa*fase(t,.3f,1)));addOff();
  float jet=(t<LAND?fase(t,.15f,.4f):fase(t,3.85f,4));
  if(jet>0){addOn();for(int k=-1;k<=1;k+=2){P b=chest-d*.7f+n*(k*.3f)-ATAS*.25f;for(int i=0;i<14;i++){float u=fmodf(rnd(i)+t*4,1);spot(b-ATAS*(u*1.5f)-d*(u*.3f),.2f*(1-u),C(u<.3f?0xC0F0FF:0x2880FF,fa*jet*(1-u)));}}addOff();}
  }
  P hip=base+P{0,0,z},chest=hip+ATAS*.85f+d*(.1f+.2f*crouch),core=base+(chest+d*.66f-ATAS*.1f-base)*1.3f;
  if(t>LAND){float u=t-LAND;retak(g+s*2.9f,9,1.7f,fase(u,0,.15f),0xFF7030,fa*(1-fase(t,3,4)),7);
    ring(g+s*2.9f,.4f+u*4,.12f,0xFFA040,a*(1-clamp01(u/.6f)));puing(g+s*2.9f,u,24,1.8f,0x585050,fa,71);percik(g+s*2.9f,u,45,2,4,0xFFD060,0xFF6020,a,81);}
  if(t>2.0f&&t<FIRE){float ch=fase(t,2.0f,FIRE);addOn();spot(core+d*.1f,.15f+.4f*ch,C(0x40D0FF,a*ch));spot(core+d*.1f,.18f*ch,C(0xFFFFFF,a*ch));
    for(int i=0;i<30;i++){float u=fmodf(rnd(i)+t*2.4f,1),an=rnd(i+1)*TAU;P q=core+(n*cosf(an)+ATAS*sinf(an))*((1-u)*1.1f)+d*((1-u)*.5f);line(q,lerp(q,core,.3f),1.5f,C(0x80E8FF,a*u*ch));}
    line(core,g+P{0,0,1.2f},1,C(0xFF3030,a*.8f));addOff();}
  {Look L;L.flail=.3f*fase(t,LAND,1.4f);L.move=d*(1.6f*ease(fase(t,FIRE,FIRE+.6f)));L.tint=mixU(0xFFFFFF,0x80E0FF,fase(t,FIRE-.2f,FIRE));
   L.glow=fase(t,FIRE,FIRE+.2f);L.glowRgb=0x80E0FF;L.brk=FIRE+.25f;L.wave=.3f;L.mode=1;korban(g,t,a,L);}
  if(t>FIRE){float u=t-FIRE,w=ease(u/.1f)*(1-ease(fase(u,.55f,1)));P endP=core+unit(g+P{0,0,1.2f}-core,d)*8.f;
    if(w>0){addOn();glow(core,endP,11*w,0x2080FF,a*w);glow(core,endP,4*w,0xC0F8FF,a*w);
      for(int k=0;k<3;k++){P pr={0,0,0};for(int i=0;i<=50;i++){float q=i/50.f,an=q*26-t*22+k*2.09f;P p=lerp(core,endP,q)+(n*cosf(an)+ATAS*sinf(an))*(.42f*w);if(i)line(pr,p,2.2f,C(0x60E0FF,a*w));pr=p;}}
      spot(core,.7f*w,C(0xE0FFFF,a*w));addOff();}
    P hit=g+P{0,0,1.2f};gelombang(hit,.3f+u*4,0x40C0FF,a*(1-clamp01(u/.6f)));percik(hit,u,100,3,3.5f,0x60E0FF,0xFFFFFF,a,91);}
  motes(g,35,3,3,t,0xFF9050,fa,.03f);
}

// ================= 2. SINGULARITAS: lubang hitam dengan cakram akresi dan supernova
static void fxSingularity(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.8f),end=fase(t,4.4f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x020006);
  const float BOOM=3.35f;P c=g+P{0,0,2.7f};float grow=ease(fase(t,.2f,1.3f))*(1-ease(fase(t,3.0f,BOOM)));
  addOn();disc(g,3*app,C(0x6020C0,fa*.35f),C(0x100030,0));
  for(int i=0;i<90;i++){P q=c+s*((rnd(i)-.5f)*9)+ATAS*((rnd(i+1)-.5f)*6)+f*1.5f;spot(q,.016f+.02f*rnd(i+2),C(i&3?0xE0E8FF:0xC0A0FF,fa*app*(.5f+.5f*sinf(t*4+i))));}
  addOff();
  P ax=s,ay=unit(f+ATAS*.32f,f); // bidang cakram dimiringkan
  auto cakram=[&](bool back){addOn();for(int r=0;r<16;r++){float rad=(.7f+r*.1f)*grow,spd=5.5f/(1+r*.22f);
      for(int i=0;i<26;i++){float an=i*TAU/26+t*spd+r*1.3f;if((sinf(an)>0)!=back||rnd(r*31+i)<.18f)continue;
        P p0=c+ax*(cosf(an)*rad)+ay*(sinf(an)*rad),p1=c+ax*(cosf(an+.2f)*rad)+ay*(sinf(an+.2f)*rad);
        U k=r<3?0xFFFFFF:r<6?0xFFD080:r<10?0xFF6080:r<13?0xB050FF:0x4060FF;line(p0,p1,3.4f*(1-r/22.f),C(k,a*grow*(.95f-r*.04f)));}}
    addOff();};
  if(grow>.02f){cakram(true);
    // cincin lensa gravitasi dan inti hitam
    V2 sc;if(proj(c,sc)){float u=ppu(c),R=u*.62f*grow;addOn();dot(sc,R*2.6f,C(0x7030FF,a*.6f));
      for(int k=0;k<3;k++){float rr=R*(1.06f+k*.13f);for(int i=0;i<56;i++){float x=i*TAU/56,y=(i+1)*TAU/56;sline(V2(sc.x+cosf(x)*rr,sc.y+sinf(x)*rr),V2(sc.x+cosf(y)*rr,sc.y+sinf(y)*rr),(3-k)*px,C(k?0xFF90E0:0xFFF0D0,a*(1-k*.3f)));}}
      addOff();ImU32 hit=IM_COL32(0,0,0,(int)(255*a));for(int i=0;i<40;i++)T(sc,V2(sc.x+cosf(i*TAU/40)*R,sc.y+sinf(i*TAU/40)*R),V2(sc.x+cosf((i+1)*TAU/40)*R,sc.y+sinf((i+1)*TAU/40)*R),hit,hit,hit);}
    cakram(false);
    addOn();for(int k=-1;k<=1;k+=2){glow(c+ATAS*(k*.65f*grow),c+ATAS*(k*3.4f*grow),1.6f,0x80A0FF,a*grow*.8f);
      for(int i=0;i<24;i++){float u=fmodf(rnd(i)+t*1.7f,1);spot(at(c,i*2.4f+t*8,.12f+u*.25f,k*(.6f+u*2.8f)),.035f*(1-u),C(0xC0D8FF,a*grow*(1-u)));}}addOff();}
  // bongkahan tanah terangkat lalu tertarik
  {Mesh m;for(int i=0;i<30;i++){float start=.6f+rnd(i)*1.6f,u=fase(t,start,start+1.3f);if(u<=0||u>=1)continue;
      P from=at(g,rnd(i+1)*TAU,1+rnd(i+2)*2,.08f),mid=at(g,rnd(i+1)*TAU+u*5,(1+rnd(i+2)*2)*(1-u),.08f+u*u*2.6f),q=lerp(mid,c,u*u*u);
      float sz=(.06f+rnd(i+3)*.13f)*(1-u*u);P x=spinAt(P{sz,0,0},P{0,0,0},unit(P{rnd(i),1,rnd(i+4)},ATAS),u*11),y=unit(cross(x,ATAS),P{0,1,0})*(sz*.8f);
      mbox(m,q,x,y,unit(cross(x,y),ATAS)*(sz*.6f),0x403050,fa);addOn();line(q,lerp(q,from,.12f),1.4f,C(0xB070FF,fa*u));addOff();}
    flush(m);}
  {float k=fase(t,1.3f,3.0f);Look L;L.flail=.5f*fase(t,.7f,1.1f);L.move={0,0,.6f*ease(fase(t,.9f,1.7f))};L.spin=k*k*9;L.tumble=k*k*2;L.suck=k;L.to=c;
   L.tint=mixU(0xFFFFFF,0xB070FF,k*1.6f);if(k<.999f)korban(g,t,a,L);}
  addOn();for(int i=0;i<110;i++){float u=fmodf(rnd(i)+t*(.5f+rnd(i+1)*.6f),1),an=rnd(i+2)*TAU+u*4;P from=c+s*(cosf(an)*3.6f)+ATAS*(sinf(an)*2.4f)+f*((rnd(i+3)-.5f)*2);
    line(lerp(from,c,u*u),lerp(from,c,clamp01(u*u+.09f)),1.3f,C(i&1?0xC090FF:0x80C0FF,a*u*grow));}
  if(t>2.95f&&t<BOOM){float u=fase(t,2.95f,BOOM);spot(c,.6f*u+.05f,C(0xFFFFFF,a*u));for(int i=0;i<4;i++)bolt(c,at(c,i*1.6f+t*20,1.4f*(1-u),(rnd(i)-.5f)),(int)(t*40)+i*17,.3f,1,0xD0B0FF,a*u);}
  addOff();
  if(t>BOOM){float u=t-BOOM,k=1-clamp01(u/1.3f);
    if(u<.25f){addOn();spot(c,5*(.3f+u*3),C(0xFFF4FF,a*(1-u*4)));addOff();}
    for(int i=0;i<3;i++){float v=u-i*.14f;if(v>0)gelombang(c,v*6.5f,i==1?0x60C0FF:0xD060FF,a*(1-clamp01(v/.8f)));}
    addOn();V2 sc;if(proj(c,sc)){float w=ppu(c)*ease(u/.3f)*6*k;sline(V2(sc.x-w,sc.y),V2(sc.x+w,sc.y),6*px*k,C(0xE0C0FF,a*k));sline(V2(sc.x,sc.y-w*.45f),V2(sc.x,sc.y+w*.45f),3*px*k,C(0xE0C0FF,a*k));}
    for(int i=0;i<200;i++){float an=rnd(i)*TAU,z=rnd(i+1)*2-1,r=sqrtf(1-z*z);P dir={cosf(an)*r,sinf(an)*r,z};float e=(2+rnd(i+2)*4)*ease(u/1.1f);
      line(c+dir*(e*(.82f-.1f*k)),c+dir*e,2.2f,C(i%3==0?0x60D0FF:i%3==1?0xFF70D0:0xFFE0A0,a*k));}addOff();
    ring(g,.3f+u*4.5f,.14f,0xB060FF,a*k);retak(g,11,2.6f,fase(u,0,.3f),0x9040FF,fa,131);}
}

// ================= 3. DEKOMPILASI: korban dipindai, diubah jadi data, lalu dihapus
static void heks(P c,float r,float w,ImU32 k){for(int i=0;i<6;i++)line(at(c,i*TAU/6,r,.05f),at(c,(i+1)*TAU/6,r,.05f),w,k);}
static void kubus(P c,float r,U rgb,float al){
  P v[8];for(int i=0;i<8;i++)v[i]=c+P{i&1?r:-r,i&2?r:-r,i&4?r:-r};
  static const int e[12][2]={{0,1},{2,3},{4,5},{6,7},{0,2},{1,3},{4,6},{5,7},{0,4},{1,5},{2,6},{3,7}};
  quad(v[4],v[5],v[7],v[6],C(rgb,al*.55f));quad(v[0],v[1],v[5],v[4],C(rgb,al*.3f));
  for(auto&x:e)line(v[x[0]],v[x[1]],.9f,C(rgb|0x606060,al));
}
static void fxDecompile(P g,float t,float a){
  P s=camSide();float app=ease(t/.6f),end=fase(t,4.3f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x001008);
  const float DEL=2.9f;
  if(gGround)for(int q=-4;q<=4;q++)for(int r=-4;r<=4;r++){float x=(q+r*.5f)*.72f,y=r*.624f,d=sqrtf(x*x+y*y);if(d>3*app)continue;
      float pulse=powf(.5f+.5f*sinf(d*3.2f-t*7),4);heks(g+P{x,y,0},.38f,1+pulse,C(pulse>.5f?0x80FFE0:0x108060,fa*(.35f+.65f*pulse)*(1-d/3.6f)));}
  // sangkar pindai: empat tiang dan bidang pemindai
  float h=2.6f*ease(fase(t,.3f,.8f));
  for(int i=0;i<4;i++){P b=at(g,i*TAU/4+.785f,1.15f,.05f);glow(b,b+P{0,0,h},1,0x20FFC0,fa);
    line(b+P{0,0,h},b+P{0,0,h}+(g-b)*.28f,2,C(0x80FFE0,fa));}
  float scan=t<DEL?fabsf(sinf((t-.6f)*2.4f))*2.3f:0;
  if(t>.6f&&t<DEL){addOn();P q[4];for(int i=0;i<4;i++)q[i]=at(g,i*TAU/4+.785f,1.15f,scan);quad(q[0],q[1],q[2],q[3],C(0x20FFB0,a*.18f));
    for(int i=0;i<4;i++)glow(q[i],q[(i+1)&3],1.3f,0x40FFC0,a);for(int i=1;i<6;i++){line(lerp(q[0],q[1],i/6.f),lerp(q[3],q[2],i/6.f),.6f,C(0x40FFC0,a*.5f));line(lerp(q[1],q[2],i/6.f),lerp(q[0],q[3],i/6.f),.6f,C(0x40FFC0,a*.5f));}addOff();}
  {Look L;L.glitch=fase(t,1.0f,2.4f)*2;L.flail=.2f*fase(t,.8f,1.2f);L.tint=mixU(0xFFFFFF,0x50FFC0,fase(t,.9f,2.0f));
   L.glow=.5f*fase(t,1.6f,2.6f);L.glowRgb=0x30FFB0;L.move={0,0,.4f*ease(fase(t,1.2f,2.2f))};L.brk=2.25f;L.wave=1.1f;L.rise=1;L.mode=2;korban(g,t,a,L);}
  // voksel: tubuh berubah jadi kubus data yang naik
  for(int i=0;i<90;i++){float start=1.5f+rnd(i)*1.2f,u=t-start;if(u<0||u>1.5f)continue;
    float z=.2f+rnd(i+1)*1.8f+u*u*1.1f;P q=at(g,rnd(i+2)*TAU+u,(.15f+rnd(i+3)*.35f)+u*.5f,z);
    float snap=.16f;q.x=g.x+floorf((q.x-g.x)/snap)*snap;q.y=g.y+floorf((q.y-g.y)/snap)*snap;
    kubus(q,.07f*(1-u/1.5f)+.01f,i%5==0?0xFF4080:i%3==0?0x40C0FF:0x30FFA0,fa*(1-u/1.5f));}
  // aliran data di sekeliling
  addOn();for(int k=0;k<26;k++){float an=k*TAU/26+t*.25f,r=1.75f+.25f*(k&1);for(int i=0;i<7;i++){float u=fmodf(rnd(k)+t*(.35f+rnd(k+3)*.45f)-i*.055f+10,1);
      P q=at(g,an,r,u*3.4f);line(q,q+P{0,0,rnd(k*9+i+(int)(t*9))>.5f?.14f:.045f},2.4f,C(i?0x18C878:0xE0FFF0,fa*app*(1-i/8.f)*sinf(u*3.14159f)));}}addOff();
  // bilah kemajuan penghapusan
  if(t>.7f&&t<DEL+.5f){float p=fase(t,.8f,DEL);P c=g+P{0,0,3.15f};
    for(int i=0;i<20;i++){float x=-1.0f+i*.1f;bool on=i<p*20;U k=p>.99f?0xFF3060:0x40FFC0;
      quad(c+s*x,c+s*(x+.075f),c+s*(x+.075f)+ATAS*.2f,c+s*x+ATAS*.2f,C(on?k:0x0C3028,fa*(on?1:.8f)));}
    P q0=c-s*1.08f-ATAS*.07f,q1=c+s*1.06f-ATAS*.07f;line(q0,q1,1.4f,C(0x80FFE0,fa));line(q0+ATAS*.34f,q1+ATAS*.34f,1.4f,C(0x80FFE0,fa));line(q0,q0+ATAS*.34f,1.4f,C(0x80FFE0,fa));line(q1,q1+ATAS*.34f,1.4f,C(0x80FFE0,fa));}
  if(t>DEL){float u=t-DEL,k=1-clamp01(u/1.1f);P c=g+P{0,0,1.3f};
    float x=ease(u/.15f)*1.3f*(1-ease(fase(u,.8f,1.1f)));addOn();glow(c-s*x-ATAS*x,c+s*x+ATAS*x,4,0xFF2060,a);glow(c-s*x+ATAS*x,c+s*x-ATAS*x,4,0xFF2060,a);addOff();
    for(int i=0;i<4;i++){float v=u-i*.1f;if(v>0)heks(g,.2f+v*4,4*k,C(0x60FFD0,a*(1-clamp01(v))));}
    percik(c,u,110,2.6f,1.5f,0x40FFB0,0xFF4080,a,141);
    if(u<.14f){addOn();spot(c,2.8f,C(0xE0FFF0,a*(1-u/.14f)));addOff();}
    float line_=fase(u,.9f,1.5f);if(line_>0&&line_<1){P w=s*(2.5f*(1-line_));glow(c-w,c+w,3*(1-line_),0x80FFE0,a);}}
}

// ================= 4. KAWANAN DRONE: delapan drone membentuk jaring laser lalu menyetrum
static void drone(P c,P d,float spin,float al,bool hot){
  Besar besar(c,1.55f);P n=unit(cross(ATAS,d),P{1,0,0});Mesh m;
  msphere(m,c,d*.22f,n*.18f,ATAS*.11f,0x505868,al);mbox(m,c-ATAS*.1f,d*.1f,n*.08f,ATAS*.04f,0xE0A020,al);
  for(int k=0;k<4;k++){P o=(d*(k&1?1.f:-1.f)+n*(k&2?1.f:-1.f))*.27f;mcyl(m,c,c+o,.03f,.022f,0x282C36,0x383E4A,al,5);mcyl(m,c+o,c+o+ATAS*.07f,.035f,.035f,0x9098A8,0x70788A,al,6);}
  mcyl(m,c+d*.18f,c+d*.3f,.055f,.035f,0x181A20,0x282C36,al,8);flush(m);
  for(int k=0;k<4;k++){P h=c+(d*(k&1?1.f:-1.f)+n*(k&2?1.f:-1.f))*.27f+ATAS*.09f;
    for(int j=0;j<2;j++){float an=spin+j*3.14159f+k;line(h,h+d*(cosf(an)*.17f)+n*(sinf(an)*.17f),1.6f,C(0xC8E8FF,al*.8f));}
    P pr={0,0,0};for(int i=0;i<=12;i++){float an=i*TAU/12;P p=h+d*(cosf(an)*.18f)+n*(sinf(an)*.18f);if(i)line(pr,p,.7f,C(0x80C0FF,al*.45f));pr=p;}}
  addOn();spot(c+d*.31f,.06f,C(hot?0xFF2030:0x30E0FF,al));spot(c-ATAS*.13f,.03f,C(0x40FF80,al*(fmodf(spin,3)<1.5f?1.f:.2f)));addOff();
}
static void fxDrones(P g,float t,float a){
  float app=ease(t/.6f),end=fase(t,4.4f,5),fa=a*(1-end);gelap(app*(1-end)*a,0x040A12);
  const float ZAP=2.6f;P core=g+P{0,0,1.2f};
  addOn();disc(g,2.6f*app,C(0x2090FF,fa*.3f),C(0x002060,0));addOff();rune(g,2.2f*app,t*.8f,12,t>ZAP-.6f&&t<ZAP?0xFF4050:0x40C0FF,fa);
  P p[8];float go=ease(fase(t,3.7f,4.7f));
  for(int i=0;i<8;i++){float in=ease(fase(t,.15f+i*.07f,1.1f+i*.07f)),an=i*TAU/8+t*.9f+(1-in)*2.4f+go*3;
    p[i]=at(g,an,2.0f+(1-in)*6+go*5,(i&1?2.3f:1.2f)+(1-in)*4+go*6+.08f*sinf(t*5+i));}
  auto kawanan=[&](bool back){float mid=depth(core);for(int i=0;i<8;i++){if((depth(p[i])>mid)!=back)continue;float al=a*fase(t,.15f+i*.07f,.4f+i*.07f)*(1-fase(t,4.3f,4.7f));
      if(al>0)drone(p[i],unit(P{g.x-p[i].x,g.y-p[i].y,0},P{1,0,0}),t*31+i,al,t>1.6f);}};
  kawanan(true);
  float web=fase(t,1.3f,1.7f)*(1-fase(t,ZAP+.45f,ZAP+.8f));
  if(web>0){addOn();for(int i=0;i<8;i++){P q=lerp(p[i],p[(i+1)&7],ease(fase(t,1.3f+i*.05f,1.6f+i*.05f)));glow(p[i],q,.9f,0x30D0FF,a*web);
      line(p[i],p[(i+3)&7],.8f,C(0xFF3050,a*web*fase(t,1.8f,2.1f)));
      float u=fmodf(t*2+i*.13f,1);spot(lerp(p[i],p[(i+1)&7],u),.06f,C(0xFFFFFF,a*web));}addOff();}
  {Look L;L.flail=.2f*fase(t,1,1.4f)+.8f*fase(t,ZAP,ZAP+.05f);L.move={0,0,.55f*ease(fase(t,1.7f,2.5f))};L.tint=mixU(0xFFFFFF,0x80D0FF,fase(t,1.8f,ZAP));
   L.glow=t>ZAP&&((int)(t*24)&1)?1.f:0;L.glowRgb=0xC0F0FF;L.glitch=t>ZAP?1.5f:0;L.brk=ZAP+.6f;L.wave=.15f;L.mode=1;korban(g,t,a,L);}
  if(t>1.9f&&t<ZAP){addOn();for(int i=0;i<8;i++){line(p[i],core,1,C(0xFF3040,a*fase(t,1.9f,2.2f)));spot(lerp(p[i],core,fmodf(t*3+i*.1f,1)),.05f,C(0xFF8080,a));}spot(core,.2f*fase(t,2,ZAP),C(0x80E0FF,a));addOff();}
  if(t>=ZAP&&t<ZAP+.7f){int step=(int)(t*30);for(int i=0;i<8;i++){bolt(p[i],core+P{0,0,(rnd(step+i)-.5f)*1.2f},step*13+i*97,.5f,1.4f,0x60C0FF,a);}
    for(int i=0;i<4;i++)bolt(core,at(g,rnd(step*3+i)*TAU,1.8f,.05f),step*7+i*41,.45f,.8f,0x80E0FF,a);
    addOn();spot(core,1.1f+.4f*rnd(step),C(0x90D0FF,a*.7f));addOff();}
  kawanan(false);
  if(t>ZAP+.55f){float u=t-ZAP-.55f;gelombang(core,.3f+u*4.5f,0x40C0FF,a*(1-clamp01(u/.7f)));percik(core,u,120,2.8f,3.5f,0x80E0FF,0xFFD060,a,151);
    ring(g,.3f+u*4,.12f,0x60D0FF,a*(1-clamp01(u)));retak(g,8,1.8f,fase(u,0,.2f),0x2060A0,fa,161);
    for(int i=0;i<28;i++){float v=fmodf(rnd(i)+u*.5f,1);spot(at(g,rnd(i+1)*TAU,rnd(i+2)*.8f,v*2.6f),.15f+v*.3f,C(0x283040,fa*.4f*(1-v)*clamp01(u*3)));}}
  motes(g,35,2.4f,3,t,0x80D0FF,fa,.03f);
}

// ================= 5. TEBASAN NEON: lima tebasan kilat, hening, lalu semuanya terbelah
static void katana(P hilt,P d,P w,float len,float al){
  P prevB=hilt+d*.36f,prevS=prevB;
  for(int i=1;i<=14;i++){float q=i/14.f;P c=hilt+d*(.36f+len*q)+w*(len*.09f*q*q),b=c+w*(.075f*(1-q*q*q)),sp=c-w*(.06f*(1-q*q*q*q));
    quad(prevS,sp,b,prevB,C(i&1?0xD8E0F0:0xB8C4DC,al));line(prevB,b,1.8f,C(0xFF3080,al));line(prevS,sp,1,C(0xFFFFFF,al));prevB=b;prevS=sp;}
  line(hilt-d*.32f,hilt+d*.34f,6,C(0x181020,al));for(int i=0;i<6;i++){P c=hilt+d*(-.28f+i*.11f);line(c-w*.05f,c+w*.05f+d*.07f,1.6f,C(0x00E0FF,al));}
  P gd=hilt+d*.36f;line(gd-w*.15f,gd+w*.15f,7,C(0xE0B040,al));
  addOn();glow(hilt+d*.45f,hilt+d*(.36f+len)+w*(len*.09f),1.6f,0xFF2878,al*.7f);addOff();
}
static void fxSlash(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.5f),end=fase(t,4.2f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x14000C);
  const float SNAP=3.0f;P c=g+P{0,0,1.15f};
  addOn();disc(g,2.6f*app,C(0xFF2070,fa*.35f),C(0x300020,0));addOff();ring(g,2.2f*app,.05f,0xFF3080,fa);ring(g,1.9f*app,.02f,0x30E0FF,fa);
  // matahari garis-garis di belakang
  {float k=ease(fase(t,.2f,.9f))*(1-end);P o=g+f*2.4f+P{0,0,2.0f};addOn();for(int i=0;i<22;i++){float z=-1.5f+i*.14f;if(z<0&&(i&1))continue;float w=sqrtf(fmaxf(0,2.4f-z*z))*k;
      quad(o-s*w+ATAS*z,o+s*w+ATAS*z,o+s*w+ATAS*(z+.1f),o-s*w+ATAS*(z+.1f),C(mixU(0xFF1070,0xFFC040,i/21.f),a*.38f*k));}addOff();}
  {Look L;L.flail=t<SNAP-.6f?.45f*fase(t,.9f,1.1f):0;L.move={0,0,.3f*ease(fase(t,1,1.6f))};L.tint=mixU(0xFFFFFF,0xFF70A0,fase(t,1.2f,2.6f));
   L.glow=t>SNAP?1-fase(t,SNAP,SNAP+.3f):0;L.glowRgb=0xFF3080;L.brk=SNAP+.06f;L.wave=.3f;L.mode=1;float tt=t>2.3f&&t<SNAP?2.3f:t;korban(g,curGhost?tt:t,a,L);}
  static const float ANG[5]={.55f,2.5f,-.15f,1.65f,.95f};
  for(int i=0;i<5;i++){float start=1.0f+i*.24f,u=t-start;if(u<0)continue;P d=s*cosf(ANG[i])+ATAS*sinf(ANG[i]),n=s*-sinf(ANG[i])+ATAS*cosf(ANG[i]);
    P a0=c-d*2.4f+n*((i-2)*.16f),b0=c+d*2.4f+n*((i-2)*.16f);
    if(u<.2f){float q=ease(u/.13f);P head=lerp(a0,b0,q);addOn();for(int k=0;k<8;k++){float q0=fmaxf(0,q-.09f*(k+1)),q1=fmaxf(0,q-.09f*k);line(lerp(a0,b0,q0),lerp(a0,b0,q1),20*(1-k/8.f),C(0xFF4090,a*(1-k/8.f)));}
        spot(head,.35f,C(0xFFFFFF,a));addOff();katana(head-d*1.2f,d,n,1.5f,a);}
    float hold=t<SNAP?1:1-fase(t,SNAP,SNAP+.5f);if(u>.1f&&hold>0){float grow=t<SNAP?1:1+2*fase(t,SNAP,SNAP+.2f);glow(a0,b0,.7f*grow+.25f*sinf(t*30+i),t<SNAP?0xFF5090:0xFFFFFF,a*hold);
      percik(c+n*((i-2)*.16f),u,16,1.6f,2,0xFF4090,0x40E0FF,a,171+i*23);}}
  // pedang disarungkan: katana besar turun perlahan
  if(t>2.3f&&t<3.6f){float k=ease(fase(t,2.3f,SNAP)),al=a*(1-fase(t,3.2f,3.6f));P h=g+s*1.9f+f*.2f+P{0,0,2.7f-.5f*k},d=unit(ATAS*-1+s*.25f,ATAS*-1);
    katana(h,d,unit(cross(d,f),s),1.7f,al);glow(h+d*(.4f+1.75f*(1-k)),h+d*2.15f,4.5f,0x301040,al);line(h+d*(.4f+1.75f*(1-k)),h+d*2.15f,7,C(0x201028,al));
    if(t>SNAP-.08f&&t<SNAP+.15f)sparkle(h+d*.4f,.5f,0xFFFFFF,a);}
  if(t>SNAP){float u=t-SNAP,k=1-clamp01(u/1.2f);if(u<.16f){addOn();spot(c,3.2f,C(0xFFE0F0,a*(1-u/.16f)));addOff();}
    gelombang(c,.3f+u*5,0xFF3080,a*(1-clamp01(u/.65f)));retak(g,10,2.6f,fase(u,0,.2f),0xFF2070,fa,181);
    for(int i=0;i<90;i++){float an=rnd(i)*TAU,r=(.3f+rnd(i+1)*2.6f)*ease(u/.7f),z=1.2f+(rnd(i+2)-.4f)*2*ease(u/.4f)-u*u*.7f;P q=at(g,an,r,z<.05f?.05f:z);
      float sz=(.05f+rnd(i+3)*.09f)*k;P x={cosf(u*6+i)*sz,0,sinf(u*6+i)*sz};tri(q+x,q-x,q+ATAS*(sz*1.7f),C(i&1?0xFF4090:0x30E0FF,fa),C(i&1?0xFF4090:0x30E0FF,fa),C(0xFFFFFF,fa));}}
  motes(g,40,2.4f,3.4f,t,0xFF60A0,fa,.03f);
}

// ================= 6. GERBANG WARP: cincin mesin raksasa merakit diri lalu menyedot korban
static void fxWarp(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.5f),end=fase(t,4.4f,5),fa=a*(1-end);
  gelap(app*(1-end)*a,0x020618);
  const float SHUT=3.3f;P c=g+f*1.7f+P{0,0,2.35f};float R=2.05f;
  addOn();disc(g,2.6f*app,C(0x2060FF,fa*.3f),C(0x001040,0));addOff();ring(g,2.1f*app,.05f,0x40A0FF,fa);
  for(int i=-1;i<=1;i+=2){P q=g+s*(i*.55f);line(q,q+f*(1.6f*ease(fase(t,.6f,1.2f))),3,C(0x40C0FF,fa));}
  float open=ease(fase(t,1.25f,1.7f))*(1-ease(fase(t,3.0f,SHUT)));
  if(open>0){ // pusaran di dalam gerbang
    for(int i=0;i<40;i++){float x=i*TAU/40,y=(i+1)*TAU/40;tri(c+f*.3f,c+(s*cosf(x)+ATAS*sinf(x))*(R*.86f*open),c+(s*cosf(y)+ATAS*sinf(y))*(R*.86f*open),C(0x000008,a),C(0x102878,a*.9f),C(0x102878,a*.9f));}
    addOn();for(int k=0;k<9;k++){P pr={0,0,0};for(int i=0;i<=24;i++){float q=i/24.f,an=k*TAU/9+q*4.2f-t*4.5f;P p=c+(s*cosf(an)+ATAS*sinf(an))*(R*.85f*q*open)+f*(.3f*(1-q));if(i)line(pr,p,3*q,C(k%3==0?0xB060FF:0x40C0FF,a*q*open));pr=p;}}
    for(int i=0;i<70;i++){float u=fmodf(rnd(i)+t*(1+rnd(i+1)),1),an=rnd(i+2)*TAU;P d=s*cosf(an)+ATAS*sinf(an);line(c+d*(R*.8f*u*u*open),c+d*(R*.8f*clamp01(u*u+.12f)*open),1.6f,C(0xE0F0FF,a*u*open));}
    spot(c,.5f*open,C(0xC0E0FF,a*(.6f+.4f*sinf(t*11))));addOff();}
  // 12 segmen mesin terbang masuk dan terkunci satu per satu
  Mesh m;float spin=ease(fase(t,1.2f,3.2f))*2.2f;
  for(int i=0;i<12;i++){float in=ease(fase(t,.1f+i*.055f,.75f+i*.055f)),out=ease(fase(t,SHUT+.15f,SHUT+1));if(in<=0)continue;float an=i*TAU/12+spin+1.5708f;
    P rad=s*cosf(an)+ATAS*sinf(an),tg=s*-sinf(an)+ATAS*cosf(an),p=c+rad*(R+(1-in)*4+out*3.5f)-f*((1-in)*2);float al=a*in*(1-out);
    mbox(m,p,tg*.47f,rad*.2f,f*.17f,i&1?0x3C4658:0x586478,al);mbox(m,p-f*.19f,tg*.34f,rad*.09f,f*.03f,0x283044,al);
    mbox(m,p+rad*.24f,tg*.18f,rad*.07f,f*.12f,0x9098A8,al);mbox(m,p-rad*.23f,tg*.3f,rad*.035f,f*.2f,0xC0A040,al);}
  flush(m);
  addOn();for(int i=0;i<12;i++){float an=i*TAU/12+spin+1.5708f,lit=fase(t,.85f+i*.045f,.9f+i*.045f)*(1-fase(t,SHUT,SHUT+.4f));if(lit<=0)continue;
    P rad=s*cosf(an)+ATAS*sinf(an),tg=s*-sinf(an)+ATAS*cosf(an),p=c+rad*R-f*.24f;
    line(p-tg*.2f+rad*.04f,p-rad*.09f,3.2f,C(0x60E8FF,a*lit));line(p+tg*.2f+rad*.04f,p-rad*.09f,3.2f,C(0x60E8FF,a*lit));spot(p+rad*.3f,.07f,C(0xFF9030,a*lit));
    float an2=an+TAU/12;line(c+rad*(R-.3f)-f*.1f,c+(s*cosf(an2)+ATAS*sinf(an2))*(R-.3f)-f*.1f,1.6f,C(0x40C0FF,a*lit));}
  addOff();
  if(t>1.2f&&t<2.0f){int step=(int)(t*22);for(int i=0;i<5;i++){float an=rnd(step+i)*TAU;bolt(c+(s*cosf(an)+ATAS*sinf(an))*R,c+(s*cosf(an+2)+ATAS*sinf(an+2))*(R*.4f),step*11+i*53,.6f,1,0x80D0FF,a*(1-fase(t,1.6f,2)));}}
  {float k=fase(t,1.6f,3.0f);Look L;L.flail=.6f*fase(t,1.3f,1.6f);L.suck=k;L.to=c;L.tumble=k*k*1.6f;L.tint=mixU(0xFFFFFF,0x70C0FF,k*2);L.glow=.5f*k;L.glowRgb=0x80D0FF;if(k<.999f)korban(g,t,a,L);}
  if(t>1.6f&&t<3.0f){addOn();for(int i=0;i<36;i++){float u=fmodf(rnd(i)+t*1.5f,1);P from=at(g,rnd(i+1)*TAU,2.6f,rnd(i+2)*2.4f);line(lerp(from,c,u*u),lerp(from,c,clamp01(u*u+.14f)),1.4f,C(0x90D8FF,a*u*open));}addOff();}
  if(t>SHUT-.1f){float u=t-(SHUT-.1f);addOn();if(u<.3f){float w=3.4f*(1-u/.3f);glow(c-s*w,c+s*w,6*(1-u/.3f),0x80D0FF,a);spot(c,2.4f*(1-u/.3f),C(0xF0FFFF,a*(1-u/.3f)));}addOff();
    gelombang(c,.2f+u*4.5f,0x40A0FF,a*(1-clamp01(u/.75f)));percik(c,u,110,2.8f,3,0x80E0FF,0xB060FF,a,191);ring(g,.3f+u*4,.12f,0x60B0FF,a*(1-clamp01(u)));}
  motes(g,45,2.8f,4,t,0x80C0FF,fa,.03f);
}
