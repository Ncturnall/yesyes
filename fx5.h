// Pembuat script: Tristan (Nocturnall)
// ===== REGU EKSEKUSI: korban terlempar ke belakang di tengah, 6 penembak mod mengiringi:
// jas putih+dasi merah+topi putih, wanita merah-hitam, pria jas hitam+topi tinggi+syal merah, +3 penembak tambahan.
// Lilin-lilin kecil menyala di aspal dan percikan api oranye surrounds aksi. +-5 detik.
static void fxFiringSquad(P g,float t,float a){
  P s=camSide(),f=unit(cross(ATAS,s),P{0,1,0});float app=ease(t/.4f),end=fase(t,4.4f,5),fa=a*(1-end);
  gelap(app*(1-end)*a*.8f,0x0A0503);
  const float HIT=1.7f; // momen peluru pertama mengenai korban
  addOn();disc(g,2.7f*app,C(0xFF7020,fa*.22f),C(0x301000,0));addOff();
  ring(g,2.35f*app,.045f,0xFF9030,fa);ring(g,1.55f*app,.025f,0xFFC060,fa*.8f);
  if(app>.05f)for(int i=0;i<10;i++){float an=i*TAU/10+t*.15f;line(at(g,an,1.55f*app,.05f),at(g,an,2.35f*app,.05f),1.2f,C(0xFF9040,fa*.5f));}

  // ---- lilin kecil di aspal: 8 titik melingkar, menyala satu per satu sejak awal
  {addOn();for(int i=0;i<8;i++){float lit=fase(t,.15f+i*.09f,.4f+i*.09f)*(1-end*.7f);if(lit<=.01f)continue;
    float an=i*TAU/8+.4f,r=1.95f+rnd(i+7)*.3f;P q=at(g,an,r,.02f);
    line(q,q+ATAS*.07f,2.6f,C(0xF0E0B0,a*lit));spot(q+ATAS*.09f,.028f+.008f*sinf(t*9+i*2.3f),C(0xFFC040,a*lit));
    spot(q+ATAS*.11f,.012f,C(0xFFF8D0,a*lit));
    for(int k=0;k<3;k++){float u=fmodf(rnd(i*3+k)+t*(.7f+rnd(i+k)*.4f),1);spot(q+ATAS*(.1f+u*.3f),.016f*(1-u),C(u<.4f?0xFFB030:0x604030,a*lit*(1-u)));}}
  addOff();}

  // ---- sosok penembak (boneka low-poly bergaya mod GTA SA)
  struct Shooter{P pos;U suit,tie,hat;int top;float fire,delay;};
  auto orang=[&](const Shooter&S,float al){
    P d=unit(S.pos-g,P{0,1,0}),n=cross(ATAS,d);Mesh m;
    float bob=sinf(t*7+S.delay*10)*.015f,recoil=S.fire<.3f?(1-S.fire/.3f):0;
    P hip=S.pos+ATAS*(.88f+bob),chest=hip+ATAS*.5f;
    for(int k=-1;k<=1;k+=2){P foot=S.pos+n*(k*.16f)-d*(recoil*.06f);
      mcyl(m,hip+n*(k*.14f),foot+ATAS*.42f,.11f,.085f,S.suit,mixU(S.suit,0x000000,.35f),al,7);
      mcyl(m,foot+ATAS*.42f,foot,.085f,.06f,S.suit,mixU(S.suit,0x000000,.35f),al,7);
      mbox(m,foot-d*.07f,d*.14f,n*.07f,ATAS*.05f,0x181418,al);}
    mbox(m,chest-ATAS*.08f,d*.17f,n*.27f,ATAS*.3f,S.suit,al);                        // badan (jas)
    mbox(m,chest+ATAS*.02f+d*.175f,n*.07f,d*.02f,ATAS*.24f,S.tie,al);                // dasi
    if(S.top==2)for(int i=0;i<3;i++)mbox(m,chest+ATAS*(.12f-i*.14f)-d*.18f,n*.3f,d*.02f,ATAS*.045f,S.tie,al); // syal
    for(int k=-1;k<=1;k+=2){P sh=chest+ATAS*.34f+n*(k*.3f),el=sh+unit(d*.5f-ATAS*.5f,d)*.34f;
      P hand=lerp(el,el+unit(d+ATAS*(.1f-recoil*1.1f),d)*.38f,1-recoil*.25f)-d*(recoil*.08f);
      mcyl(m,sh,el,.075f,.06f,S.suit,mixU(S.suit,0x000000,.3f),al,6);
      mcyl(m,el,hand,.06f,.05f,S.suit,mixU(S.suit,0x000000,.3f),al,6);
      if(k<0)mbox(m,hand+d*.02f,d*.03f,n*.05f,ATAS*.06f,0xE0B090,al);}               // tangan depang
    msphere(m,chest+ATAS*.56f,ATAS*.11f,n*.1f,d*.1f,0xE0B090,al);                    // kepala
    if(S.top==0){mcyl(m,chest+ATAS*.63f-d*.01f,chest+ATAS*.79f-d*.01f,.125f,.115f,S.hat,mixU(S.hat,0x000000,.25f),al,9);
      mcyl(m,chest+ATAS*.62f+d*.05f,chest+ATAS*.62f+d*.17f,.012f,.012f,S.hat,al,4);mbox(m,chest+ATAS*.615f+d*.1f,d*.09f,n*.13f,ATAS*.014f,S.hat,al);} // topi fedor
    else if(S.top==2){P hb=chest+ATAS*.66f;mbox(m,hb+ATAS*.19f,d*.085f,n*.085f,ATAS*.19f,S.hat,al);
      mbox(m,hb,d*.15f,n*.15f,ATAS*.02f,mixU(S.hat,0x000000,.3f),al);}         // topi tinggi
    else sparkle(chest+ATAS*.62f,.05f,S.hat,al);                                     // hiasan rambut/aksesori
    P muzzle=lerp(chest+ATAS*.3f+n*.28f,chest+ATAS*.3f-n*.28f,.5f)-d*(recoil*.1f);
    mcyl(m,muzzle-d*(.05f+recoil*.12f),muzzle+d*(.55f-recoil*.12f),.035f,.03f,0x2A2A30,0x1A1A20,al,6); // pistol
    flush(m);
    if(S.fire<.3f){float x=S.fire/.3f,k=1-x;P mz=muzzle+d*(.58f-recoil*.12f);addOn();
      spot(mz,.16f*k+.03f,C(0xFFD060,k*a));spot(mz,.07f*k,C(0xFFFFFF,k*a));
      for(int i=0;i<10;i++){float an=rnd(i+(int)(S.delay*37))*TAU,go=(.25f+rnd(i+9)*.9f)*ease(x);
        P dir=unit(d+n*(cosf(an)*.4f)+ATAS*(sinf(an)*.4f),d);line(mz+dir*(go*.5f),mz+dir*go,1.8f*k,C(i&1?0xFFC050:0xFF7020,k*a));}
      addOff();percik(mz,x,8,1.6f,4,0xFFA030,0xFF5010,a*.9f,(int)(S.delay*53));}
  };

  // 6 penembak mengelilingi korban: tiga ikonik di depan, tiga tambahan di belakang
  static const float ANG[6]={1.15f,0.f,-1.15f,2.6f,3.1416f,3.65f},DIST[6]={2.15f,2.4f,2.15f,2.5f,2.6f,2.5f};
  Shooter list[6];
  {U suitT[6]={0xF0F0EC,0xC01830,0x201E26,0x4A4A54,0x6A3020,0x30404A},tieT[6]={0xD02020,0x181018,0xD83030,0xB08040,0xD0D0D8,0x206040},
   hatT[6]={0xF5F5F0,0x201018,0x141218,0x28282E,0x8A2818,0x182028};int topT[6]={0,1,2,1,1,1};
   for(int i=0;i<6;i++){list[i].pos=at(g,ANG[i],DIST[i],0);list[i].suit=suitT[i];list[i].tie=tieT[i];list[i].hat=hatT[i];list[i].top=topT[i];
     list[i].delay=.7f+i*.16f+rnd(i+3)*.12f;list[i].fire=t-(list[i].delay+fmodf(t-list[i].delay,1.05f));}}
  for(int i=0;i<6;i++)orang(list[i],fa);

  // asap mesiu mengepul dari tiap laras
  addOn();for(int i=0;i<6;i++){float ph=fmodf(t-list[i].delay,1.05f);if(ph<0||ph>.9f)continue;
    P d=unit(list[i].pos-g,P{0,1,0}),q=list[i].pos-d*.4f+ATAS*1.35f;
    for(int k=0;k<3;k++){float u=fmodf(ph*.9f+rnd(i*3+k)*.5f+.1f,1);spot(q+ATAS*(u*.55f)+d*(u*.3f)+cross(ATAS,d)*((rnd(i+k)-.5f)*.2f),.05f+.14f*u,C(0x908880,a*.35f*(1-u)));}}
  addOff();

  // ---- korban: tersentak lalu terlempar ke belakang saat kena tembakan
  {Look L;L.flail=.55f*fase(t,HIT,HIT+.25f);L.move=f*(-1.7f*ease(fase(t,HIT,HIT+.9f)));L.spin=-1.1f*ease(fase(t,HIT,HIT+1.1f));
   L.tint=mixU(0xFFFFFF,0xFF8050,fase(t,HIT-.1f,HIT+.15f));L.glow=fase(t,HIT,HIT+.12f)*(1-fase(t,HIT+.12f,HIT+.5f));L.glowRgb=0xFFA040;
   L.brk=HIT+1.5f;L.wave=.45f;L.mode=1;korban(g,t,a,L);}

  // kilatan layar saat tembakan pertama + retakan aspal bekas hentakan
  if(t>HIT-.05f&&t<HIT+.12f){float w=1-fabsf((t-HIT)/.12f);addOn();spot(g-f*.3f+ATAS*1.1f,2.2f*w,C(0xFFE8C0,a*w));addOff();}
  if(t>HIT){float u=t-HIT;retak(g,8,2.2f,fase(u,0,.2f),0xFF7020,fa,211);
    gelombang(g-f*.2f,.25f+u*3.2f,0xFF8030,a*(1-clamp01(u/.5f)));}

  // hujan percikan api oranye turun dari atas sepanjang adegan
  addOn();for(int i=0;i<46;i++){float u=fmodf(rnd(i)+t*(.5f+rnd(i+1)*.6f),1),an=rnd(i+2)*TAU,r=.5f+rnd(i+3)*2.6f;
    P q=at(g,an,r,3.6f-u*3.4f),v={0,0,-(.6f+rnd(i+4)*1.1f)};line(q-v*.16f,q,1.5f,C(i%3?0xFF9030:0xFFD060,a*(1-u)*fa));}
  addOff();
  percik(g+P{.5f,.5f,0},HIT>=t?-1:fmodf(t-HIT,1.05f),26,2.2f,4,0xFFA030,0xFF6010,a,301);
  motes(g,30,2.6f,3,t,0xFF9050,fa,.03f);
}
