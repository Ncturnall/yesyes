// Pembuat script: Tristan (Nocturnall)
// ===== 12 efek tambahan (ringan: tanpa salinan model korban) =====
static P camSide(){const float*v=cam.m;return unit(P{v[0]-.5f*v[2],v[4]-.5f*v[6],0},P{1,0,0});}
// sosok jiwa sederhana. b = titik kaki, arms: 0 lengan turun, 1 terangkat
static void soul(P b,float al,U rgb,float arms){
  if(al<=.01f)return;
  if(curGhost){Look L;L.tint=mixU(0xFFFFFF,rgb,.45f);L.flail=.25f*arms;drawGhost(b,hueT,al,L);return;} // karakter korban asli
  if(!gFig)return;P s=camSide(),u={0,0,1};addOn();
  for(int pass=0;pass<2;pass++){float r=pass?.06f:.14f;ImU32 k=C(pass?0xFFFFFF:rgb,al*(pass?.6f:.35f));
    cap(b+u*.85f,b+u*1.45f,r*1.6f,k);spot(b+u*1.72f,r*1.9f,k);
    for(int i=-1;i<=1;i+=2){float x=(float)i;cap(b+u*1.38f+s*(x*.18f),b+u*(.9f+arms)+s*(x*(.48f-.15f*arms)),r*.8f,k);
      cap(b+u*.85f+s*(x*.1f),b+s*(x*.2f),r,k);}}
  addOff();
}
static void rope(P a,P b,float sag,float t,U rgb,float al){
  P prev=a;for(int i=1;i<=18;i++){float q=i/18.f;P p=lerp(a,b,q)+P{0,0,-sag*sinf(q*3.14159f)+.02f*sinf(t*14+i)};
    line(prev,p,3.4f,C(0x3A2408,al));line(prev,p,2,C(i&1?rgb:mixU(rgb,0x000000,.3f),al));prev=p;}
}
// sosok berjubah tanpa kaki (hantu / maut / malaikat)
static void robe(P o,float h,float t,U rgb,float al){
  if(al<=.01f)return;P s=camSide(),top=o+P{0,0,h};
  for(int i=0;i<6;i++){float q=i/6.f-.5f,q2=(i+1)/6.f-.5f;
    P a=o+s*(q*h*.65f)+P{0,0,.12f*sinf(t*6+i)},b=o+s*(q2*h*.65f)+P{0,0,.12f*sinf(t*6+i+1)};
    tri(top,a,b,C(rgb,al),C(rgb,al*.12f),C(rgb,al*.12f));}
  spot(top,h*.14f,C(rgb,al));spot(top+s*(h*.045f),h*.025f,C(0x000000,al));spot(top-s*(h*.045f),h*.025f,C(0x000000,al));
}
static void fxGhostPull(P g,float t,float a){
  float k=clamp01((t-1.1f)/1.9f);P b=g+P{0,0,.3f*ease(t/.8f)-2.2f*k*k};
  addOn();disc(g,2.4f*ease(t/.4f),C(0x50FFD0,a*.35f),C(0x004030,0));addOff();ring(g,2*ease(t/.4f),.06f,0x60FFD0,a);
  soul(b,a*(1-k),0xA0E0FF,.8f);
  for(int i=0;i<5;i++){float an=i*TAU/5+t*.9f,r=2.8f-2.3f*ease((t-i*.08f)/1.0f);
    P o=at(g,an,r,.5f+.25f*sinf(t*3+i)-2*k*k);robe(o,1.3f,t+i,0xD8FFF0,a*.6f*clamp01(t*2)*(1-k*k));
    if(t>.8f)glow(o+P{0,0,.9f},b+P{0,0,1.1f},.7f,0x80FFD0,a*(1-k));}
  motes(g,35,2,2.5f,t,0x80FFD0,a,.05f);
}
static void fxAngel(P g,float t,float a); // ada di fx4.h
static void fxRope(P g,float t,float a){
  float wrap=ease((t-.45f)/.6f),pull=ease((t-1.6f)/1.3f);P b=g+P{0,0,2.6f*pull};
  ring(g,1.7f*ease(t/.3f),.05f,0xE0B060,a);soul(b,a*(1-pull*pull),0xFFE0B0,.1f);
  for(int i=0;i<4;i++){float an=i*TAU/4+.5f,reach=ease((t-i*.07f)/.4f);P s=at(g,an,3.4f,.05f),hook=b+P{0,0,1.15f};
    rope(s,lerp(s,hook,reach),.5f*(1-wrap),t+i,0xC89048,a);spot(s,.12f,C(0x806030,a));}
  P prev={0,0,0};for(int i=0;i<=int(90*wrap);i++){float q=i/90.f,an=q*TAU*6+t;P p=at(b,an,.34f,.35f+1.25f*q);
    if(i)line(prev,p,2.4f,C(0xC89048,a));prev=p;}
  motes(g,25,1.5f,3,t,0xFFD890,a,.04f);
}
static void fxReaper(P g,float t,float a){
  float come=ease(t/.8f),cut=ease((t-1.2f)/.22f),take=ease((t-1.45f)/1.3f);P s=camSide(),o=g+s*(2.3f-1.3f*come)+P{0,0,.25f+.1f*sinf(t*3)};
  addOn();disc(g,2.5f*come,C(0x8000A0,a*.45f),C(0x200030,0));addOff();
  robe(o,2.3f,t,0x241830,a*come);spot(o+P{0,0,2.3f}-s*.1f,.05f,C(0xFF2020,a*come));
  float an=2.2f-2.9f*cut;P hand=o+P{0,0,1.4f}-s*.4f,tip=hand-s*(cosf(an)*1.5f)+P{0,0,sinf(an)*1.5f};
  line(hand-(tip-hand)*.35f,tip,3.5f,C(0x503828,a*come));
  P e=tip-s*.75f-P{0,0,.55f};tri(tip+P{0,0,.14f},e,tip-P{0,0,.14f},C(0xE8F0FF,a*come),C(0xFFFFFF,a*come),C(0x8090A0,a*come));
  if(t>1.2f&&t<1.7f)glow(g+s*1.1f+P{0,0,1.9f},g-s*1.1f+P{0,0,.8f},3,0xC060FF,a*(1.7f-t)*2);
  soul(lerp(g,o+P{0,0,1.2f},take*take),a*clamp01((t-1.2f)*4)*(1-take),0xD090FF,.7f);
  motes(g,45,2.2f,2.8f,t,0xB050FF,a,.05f);
}
static void fxHands(P g,float t,float a){
  float up=ease(t/.6f),sink=ease((t-1.3f)/1.6f);
  addOn();disc(g,2.3f*up,C(0xFF2000,a*.6f),C(0x300000,0));addOff();ring(g,2*up,.08f,0xFF4010,a);
  soul(g-P{0,0,1.9f*sink},a*(1-sink),0xFFB0A0,.9f);P s=camSide();
  for(int i=0;i<9;i++){float an=i*TAU/9,h=(.7f+.6f*rnd(i))*ease((t-i*.05f)/.5f)*(1-.8f*sink);
    P base=at(g,an,1.1f,0),wr=at(g,an+.12f*sinf(t*5+i),1.1f-.7f*ease((t-.7f)/.6f),h);
    line(base,wr,7,C(0x300808,a));line(base,wr,3.5f,C(0x90301C,a));
    for(int f=-2;f<=2;f++){P tipf=wr+s*(f*.07f)+P{0,0,.24f-.03f*abs(f)};line(wr,tipf,2,C(0xB04028,a));}}
  for(int i=0;i<28;i++)flame(at(g,rnd(i)*TAU,rnd(i+1)*1.7f*up,.03f),(.3f+.4f*fabsf(sinf(t*9+i)))*up,.11f,a*.8f,0xFF3000,0xFFB020,0x801000);
}
static void fxPortal(P g,float t,float a){
  float open=ease(t/.5f)*(1-ease((t-2.9f)/.6f)),in=ease((t-.9f)/1.6f);P s=camSide(),c=g+P{0,0,3.1f};
  for(int k=0;k<5;k++){P prev={0,0,0};float r=(1.2f-.2f*k)*open;for(int i=0;i<=30;i++){float an=i*TAU/30+t*(2+k);
      P p=c+s*(cosf(an)*r)+P{0,0,sinf(an)*r};if(i&&(i+k)%5)line(prev,p,3,C(k&1?0x40E0FF:0xB040FF,a));prev=p;}}
  spot(c,.65f*open,C(0x08000C,a));addOn();spot(c,1.8f*open,C(0x8020FF,a*.4f));
  for(int i=0;i<60;i++){float u=fmodf(rnd(i)+t*(.6f+rnd(i+1)*.6f),1);P q=at(g,rnd(i+2)*TAU,2.5f,rnd(i+3)*2);
    line(lerp(q,c,u),lerp(q,c,u+.07f<1?u+.07f:1),1.6f,C(0xC080FF,a*u*open));}addOff();
  soul(lerp(g,c-P{0,0,.6f},in*in),a*(1-in*in),0xC0A0FF,in);ring(g,1.5f*open,.05f,0x9040FF,a);
}
static void fxUfo(P g,float t,float a){
  float come=ease(t/.8f),lift=ease((t-1.0f)/1.6f),go=ease((t-2.8f)/.7f);P s=camSide(),o=g+s*(6*(1-come)-9*go)+P{0,0,4.4f+3*go};
  if(t>.8f&&t<2.8f){addOn();for(int i=0;i<20;i++)tri(o,at(g,i*TAU/20,1.3f,.05f),at(g,(i+1)*TAU/20,1.3f,.05f),C(0xA0FFE0,a*.3f),C(0x40FF90,a*.04f),C(0x40FF90,a*.04f));addOff();
    for(int i=0;i<4;i++){float u=fmodf(t*.8f+i*.25f,1);ring(g+P{0,0,u*4},1.3f*(1-u*.7f),.025f,0x80FFC0,a*(1-u));}}
  for(int i=0;i<20;i++){float x=i*TAU/20,y=(i+1)*TAU/20;tri(o+P{0,0,.35f},at(o,x,1.5f,0),at(o,y,1.5f,0),C(0xE0E8F0,a),C(0x8090A8,a),C(0x8090A8,a));
    tri(o-P{0,0,.3f},at(o,x,1.5f,0),at(o,y,1.5f,0),C(0x506078,a),C(0x8090A8,a),C(0x8090A8,a));}
  spot(o+P{0,0,.45f},.45f,C(0x70F0FF,a*.8f));
  for(int i=0;i<8;i++)spot(at(o,i*TAU/8+t*3,1.45f,0),.11f,C(((i+int(t*8))&1)?0xFF4060:0xFFF060,a));
  soul(g+P{0,0,3.2f*lift},a*(1-lift*lift),0x90FFC0,lift);
}
static void fxGrave(P g,float t,float a){
  float rise=ease((t-.2f)/.8f);P s=camSide(),back=g;float h=1.7f*rise,w=.6f;
  addOn();disc(g,2.2f*ease(t/.4f),C(0x60A0C0,a*.3f),C(0x102030,0));addOff();
  if(rise>0){quad(back-s*w,back+s*w,back+s*w+P{0,0,h},back-s*w+P{0,0,h},C(0x787C88,a));
    P c=back+P{0,0,h};for(int i=0;i<12;i++){float x=i*3.14159f/12,y=(i+1)*3.14159f/12;
      tri(c,c+s*(cosf(x)*w)+P{0,0,sinf(x)*w*rise},c+s*(cosf(y)*w)+P{0,0,sinf(y)*w*rise},C(0x8C909C,a),C(0x6C707C,a),C(0x6C707C,a));}
    line(back+P{0,0,h*.45f},back+P{0,0,h*1.05f},5,C(0x303440,a));line(back-s*.28f+P{0,0,h*.85f},back+s*.28f+P{0,0,h*.85f},5,C(0x303440,a));}
  float up=ease((t-1.2f)/1.8f);soul(g+P{0,0,.8f+2.4f*up},a*.7f*clamp01((t-1.2f)*2)*(1-up),0xC0E0FF,up);
  for(int i=0;i<6;i++){P q=at(g,i*TAU/6+.3f,1.5f,0);line(q,q+P{0,0,.22f*rise},3,C(0xF0E8D0,a));flame(q+P{0,0,.22f*rise},.22f*rise,.06f,a,0xFFA020,0xFFF080,0x803000);}
}
static void fxMeteor(P g,float t,float a){
  P s=camSide(),from=g+s*7+P{0,0,13};float fall=clamp01((t-.3f)/1.0f);fall*=fall;
  ring(g,1.6f*ease(t/.3f),.05f,0xFF5020,a*(t<1.3f?1:0));
  if(t<1.3f){soul(g,a,0xFFD0A0,.3f);P m=lerp(from,g+P{0,0,.6f},fall);
    if(t>.3f){glow(lerp(from,g,fall*.6f),m,7,0xFF6010,a*.8f);addOn();spot(m,.9f,C(0xFF8020,a));spot(m,.4f,C(0xFFF0C0,a));addOff();}}
  else{float u=t-1.3f,k=1-clamp01(u/1.6f);
    {Look L;L.brk=1.3f;L.wave=.1f;L.mode=1;L.tint=0xFF9050;victim(g,t,a,L);}
    addOn();disc(g,3.2f*ease(u/.3f),C(0xFF6000,a*k*.8f),C(0x801000,0));spot(g+P{0,0,.8f},3.2f*(1-clamp01(u*2.5f)),C(0xFFF0C0,a));addOff();
    ring(g,.5f+5*ease(u/.8f),.18f,0xFF7020,a*k);
    for(int i=0;i<45;i++){float an=rnd(i)*TAU,sp=1+rnd(i+1)*3.5f,z=(3+rnd(i+2)*4)*u-6*u*u;if(z<0)continue;
      P q=at(g,an,sp*u,z);line(q,q-P{cosf(an)*.15f,sinf(an)*.15f,.2f},3,C(i&1?0xFFC040:0xFF4010,a*k));}
    for(int i=0;i<18;i++)flame(at(g,rnd(i+5)*TAU,.3f+rnd(i+6)*1.8f,0),(.5f+rnd(i+7))*k,.16f,a*k,0xFF4000,0xFFC030,0x801000);}
}
static void fxTornado(P g,float t,float a){
  float gr=ease(t/.6f),lift=ease((t-.7f)/2.2f);
  soul(at(g+P{0,0,3.6f*lift},t*7,.5f*sinf(lift*3.14159f),0),a*(1-lift*lift),0xC0F0FF,1);
  for(int i=0;i<34;i++){float q=i/34.f,r=(.3f+1.5f*q*q)*gr,an=t*(9-4*q)+i*1.9f;P prev={0,0,0};
    for(int k=0;k<9;k++){P p=at(g,an+k*.38f,r,q*4.6f*gr+.03f*k);if(k)line(prev,p,2.2f,C(i%3?0xB0D8E8:0xF0FFFF,a*.55f));prev=p;}}
  for(int i=0;i<40;i++){float u=fmodf(rnd(i)+t*.6f,1);petal(at(g,t*6+i,(.4f+u*1.6f)*gr,u*4.5f),.08f,t*8+i,0x908070,a*(1-u));}
  ring(g,1.4f*gr,.06f,0xA0E0FF,a);
}
static void fxIce(P g,float t,float a){
  float fr=ease((t-.2f)/.9f);U k=0x80D8FF;
  addOn();disc(g,2.6f*ease(t/.5f),C(k,a*.5f),C(0x2040A0,0));addOff();ring(g,2.1f*ease(t/.5f),.06f,k,a);
  if(t<2.2f){soul(g,a,0xB0E8FF,.4f);if(fr>0)box(g,.55f,2.1f*fr,.6f,k,a*.9f);
    for(int i=0;i<12;i++){float an=i*TAU/12,h=(.4f+rnd(i)*.8f)*fr;P tip=at(g,an,1.35f+rnd(i+1)*.3f,h),l=at(g,an-.12f,1.1f,0),r=at(g,an+.12f,1.1f,0);
      tri(l,r,tip,C(0x3080D0,a*.8f),C(0x60B0F0,a*.8f),C(0xF0FFFF,a));line(l,tip,1,C(0xFFFFFF,a));line(r,tip,1,C(0xFFFFFF,a*.6f));}}
  else{float u=t-2.2f,fade=1-clamp01(u/1.2f);ring(g,1+u*3.5f,.09f,k,a*fade);
    {Look L;L.brk=2.2f;L.wave=.1f;L.mode=1;L.tint=0xB0E8FF;victim(g,t,a,L);}
    for(int i=0;i<70;i++){float an=rnd(i)*TAU,z=rnd(i+1)*2+(rnd(i+2)*3)*u-4.5f*u*u;if(z<.05f)z=.05f;
      P q=at(g,an,.3f+(1+rnd(i+3)*3)*u,z);float sz=.06f+rnd(i+4)*.1f;
      tri(q+P{0,0,sz},at(q,an+1.6f,sz,0),at(q,an-1.6f,sz,-sz),C(0xFFFFFF,a*fade),C(k,a*fade),C(0x3090E0,a*fade));}
    if(u<.2f){addOn();spot(g+P{0,0,1.1f},2.4f,C(0xF0FFFF,a*(1-u*5)));addOff();}}
}
static void fxFireworks(P g,float t,float a){
  static const U pal[6]={0xFF4060,0xFFD040,0x40FF80,0x40C0FF,0xC060FF,0xFF80E0};
  float up=ease((t-.2f)/2.0f);soul(g+P{0,0,2.2f*up},a*(1-up),0xFFE0FF,up);ring(g,1.6f*ease(t/.3f),.05f,0xFFD040,a);
  for(int n=0;n<5;n++){float start=.15f+n*.42f,u=t-start;if(u<0)continue;P top=at(g,n*2.4f,1.4f,3.2f+rnd(n)*1.8f);
    if(u<.45f){P m=lerp(g,top,ease(u/.45f));glow(m-P{0,0,.6f},m,1.2f,0xFFE090,a);continue;}
    float v=u-.45f,fade=1-clamp01(v/1.3f);if(fade<=0)continue;addOn();
    for(int i=0;i<36;i++){float an=rnd(i)*TAU,z=rnd(i+n+50)*2-1,r=sqrtf(1-z*z);P d={cosf(an)*r,sinf(an)*r,z};
      float e=2*ease(v/.7f);P q=top+d*e-P{0,0,v*v*.8f};line(q-d*(.3f*fade),q,2.2f,C(pal[(n+i%2)%6],a*fade));}
    addOff();}
}
