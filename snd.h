// Pembuat script: Tristan (Nocturnall)
// suara disintesis sendiri (tanpa file aset)
#define SR 22050
static float fase(float t,float a,float b);
static float nz(){static unsigned s=22222;s=s*196314165u+907633515u;return (int)s/2147483648.f;}
static float env(float t,float at,float dec){return t<0?0:(t<at?t/at:expf(-(t-at)/dec));}
static float sn(float f,float t){return sinf(6.2831853f*f*t);}
static float metal(float f,float t,float d){return t<0?0:(sn(f,t)+.6f*sn(f*2.76f,t)+.4f*sn(f*5.4f,t)+.25f*sn(f*8.9f,t))*env(t,.002f,d)*.45f;}
static float sample(int fx,float t,float&lp){
  float n=nz(),v=0;lp+=(n-lp)*.08f;
  float thump=sn(95-40*t,t)*env(t,.004f,.16f)*.9f;
  switch(fx){
    case 0:{float f=2200*expf(-t*3.2f)+160;float ph=fmodf(f*t,1);v=(ph*2-1)*env(t,.01f,.35f)*.3f+sn(f*1.5f,t)*env(t,.01f,.5f)*.3f+(sn(523,t)+sn(659,t)+sn(784,t))*env(t-.25f,.2f,.6f)*.12f;}break;
    case 1:v=metal(310,t,.18f)+metal(420,t-.12f,.14f)+metal(265,t-.22f,.16f)+metal(505,t-.34f,.2f)+lp*env(t,.15f,.9f)*1.6f+(n>.93f?n*.35f*env(t,.2f,1):0);break;
    case 2:v=(sn(164.8f,t)+.7f*sn(247,t)+.5f*sn(329.6f,t)+.35f*sn(440.5f,t))*env(t,.02f,.9f)*.33f+metal(1318,t-1,.45f)*.5f;break;
    case 3:{if(t<1.7f){int k=(int)(t*14);static const float a[4]={392,523,659,784};v=(sn(a[k%4],t)>0?.16f:-.16f)*env(fmodf(t,1/14.f),.003f,.04f);}
      float u=t-1.7f;if(u>0)v+=(n-lp)*env(u,.002f,.18f)*.7f+metal(1900,u,.25f)*.4f+metal(2600,u-.07f,.2f)*.3f;}break;
    case 4:{float vib=1+.006f*sn(5,t);v=(sn(440*vib,t)+sn(554.4f*vib,t)+sn(659.3f*vib,t)+.5f*sn(880*vib,t))*env(t,.5f,1.1f)*.2f+lp*env(t,.4f,.9f)*.5f;}break;
    case 5:v=(sn(55,t)+.6f*sn(82.7f,t)+.4f*sn(110.6f,t))*env(t,.35f,1.3f)*.45f+lp*(t<1?t*t:env(t-1,.01f,.3f))*1.4f+sn(70-20*t,t)*env(t-1,.005f,.5f)*.7f;break;
    case 6:v=metal(1046,t,.3f)*.55f+metal(1318,t-.11f,.3f)*.5f+metal(1568,t-.22f,.35f)*.45f+metal(2093,t-.33f,.7f)*.45f;break;
    case 8:v=(sn(62+18*sn(7,t),t)+.6f*sn(93,t))*env(t-.15f,.25f,.9f)*.45f+lp*env(t-.2f,.5f,.8f)*1.5f+(n-lp)*env(t-2.05f,.004f,.35f)*.8f+metal(520,t-2.05f,.5f)*.45f+sn(55,t)*env(t-2.05f,.004f,.4f)*.7f;break;
    case 9:v=(n-lp)*env(t-.3f,.5f,.8f)*.3f+lp*env(t,.3f,1.2f)*1.5f+(sn(587+220*t,t)+.5f*sn(880+330*t,t))*env(t-.35f,.15f,.5f)*.2f+metal(1175,t-2,.5f)*.4f;break;
    case 10:v=lp*env(t,.2f,1.2f)*1.3f+(n>.8f?n*.5f*env(t-.4f,.05f,1.2f):0)+(n-lp)*env(t-1.9f,.002f,.25f)*1.1f+sn(48,t)*env(t-1.9f,.004f,.55f)*.9f;break;
    case 11:v=metal(784,t-.15f,.5f)*.35f+metal(988,t-.45f,.5f)*.33f+metal(1175,t-.75f,.55f)*.3f+metal(1568,t-1.8f,.7f)*.4f+lp*env(t,.6f,1.1f)*.6f;break;
    // finisher: 12 paus, 13 palu, 14 jam pasir, 15 dalang, 16 kereta, 17 orbit, 18 teratai, 19 bangau
    case 12:v=sn(120+50*sn(.7f,t)+30*t,t)*env(t-.3f,.5f,1)*.4f+lp*env(t-1.7f,.05f,.5f)*2.4f+(n-lp)*env(t-1.75f,.01f,.25f)*.6f+lp*env(t-3.45f,.01f,.6f)*2.6f+sn(48,t)*env(t-3.45f,.005f,.5f)*.8f;break;
    case 13:{static const float h[3]={1.3f,2.1f,3.2f};v=lp*env(t,.6f,2)*.5f;for(int i=0;i<3;i++){float u=t-h[i],g=i==2?1.4f:1;v+=(metal(230-i*30,u,.35f)+sn(52,u)*env(u,.003f,.3f)+(n-lp)*env(u,.001f,.07f)*.6f)*.7f*g;}}break;
    case 14:{float tk=t<1.2f?fmodf(t,.3f):t>1.9f&&t<3.4f?fmodf(t,.11f):1;v=metal(2100,tk,.015f)*.6f+metal(520,t-1.2f,.6f)*.6f+(n-lp)*env(t-2,.8f,.6f)*.25f+(n-lp)*env(t-3.4f,.005f,.5f)*.8f+metal(1400,t-3.4f,.4f)*.5f;}break;
    case 15:{static const float m[8]={659,622,659,494,587,523,440,415};int k=(int)(t/.33f);if(k<8)v=metal(m[k],fmodf(t,.33f),.16f)*.45f;
      for(int i=0;i<5;i++)v+=sn(900+i*130-600*(t-3-i*.07f),t)*env(t-3-i*.07f,.002f,.07f)*.3f;v+=(n-lp)*env(t-3.55f,.003f,.3f)*.7f;}break;
    case 16:{float w=(sn(311,t)+sn(370,t)+.7f*sn(466,t))*.2f;v=w*(env(t-.8f,.08f,.25f)+env(t-1.6f,.1f,.45f))+lp*(t>1.5f&&t<3.6f?(1.2f+1.8f*sn(9,t))*.9f:0)+metal(1568,fmodf(t,.28f),.04f)*(t>.9f&&t<2.4f?.35f:0)+(n-lp)*env(t-2.45f,.002f,.35f)+sn(50,t)*env(t-2.45f,.003f,.5f);}break;
    case 17:{float u=t-2.4f;v=(sn(880,t)>0?.14f:-.14f)*(t<1.4f&&fmodf(t,.22f)<.08f?1:0)+sn(200+260*t*t,t)*(t>1.3f&&u<0?(t-1.3f)*.3f:0)+(u>0?(sn(70,u)+.6f*sn(140+30*sn(33,u),u)+(n-lp)*.8f+lp*2)*env(u,.01f,.7f)*.55f:0);}break;
    case 18:v=metal(523,t-.2f,.7f)*.3f+metal(784,t-.6f,.7f)*.3f+metal(1047,t-1.1f,.8f)*.3f+sn(330+120*t,t)*env(t-1.6f,.9f,.4f)*.25f+(n-lp)*env(t-3.1f,.002f,.35f)*.8f+metal(1760,t-3.1f,.6f)*.5f+metal(2637,t-3.18f,.5f)*.35f;break;
    case 19:{static const float m[6]={587,698,880,1047,880,1175};for(int i=0;i<6;i++)v+=metal(m[i],t-.25f-i*.3f,.3f)*.25f;
      v+=(n-lp)*env(t-1.55f,.5f,.3f)*.3f*(.6f+.4f*sn(23,t))+(n-lp)*env(t-3,.003f,.25f)*.7f+lp*env(t-3.1f,.4f,.7f)*(1+sn(13,t))*.9f+metal(1568,t-3,.8f)*.4f;}break;
    // 20 mecha, 21 singularitas, 22 dekompilasi, 23 drone, 24 tebasan, 25 warp, 26 malaikat
    case 20:{float u=t-2.75f;v=lp*(t<1?t*2:0)*1.6f+(sn(45,t-1)*env(t-1,.003f,.45f)+(n-lp)*env(t-1,.001f,.12f))*.9f+metal(190,t-1.45f,.2f)*.4f+sn(150+380*t*t,t)*(t>2&&u<0?(t-2)*.45f:0)+(u>0?(sn(60,u)+(sn(220+20*sn(41,u),u)>0?.4f:-.4f)+(n-lp)*.6f)*env(u,.01f,.45f)*.55f:0);}break;
    case 21:{float u=t-3.35f;v=(sn(38+6*sn(.5f,t),t)+.5f*sn(57,t))*env(t,.9f,3)*.45f+lp*(t<3?t*.6f:0)+sn(90+900*powf(fase(t,1.3f,3.3f),3),t)*(t>1.3f&&u<0?.18f:0)+(u>0?(sn(44-8*u,u)*1.1f+lp*3+(n-lp)*.5f)*env(u,.004f,.7f):0);}break;
    case 22:{int k=(int)(t*22);float f=400+((k*2654435761u>>22)&1023)*2.f;v=(t<2.9f&&t>.4f?(sn(f,t)>0?.13f:-.13f)*(k%3?1:0):0)+metal(1760,t-.6f,.12f)*.3f+(sn(196,t)>0?.3f:-.3f)*env(t-2.9f,.002f,.25f)+(n-lp)*env(t-2.9f,.002f,.3f)*.8f+sn(1200-1500*(t-3.8f),t)*env(t-3.8f,.01f,.2f)*.3f;}break;
    case 23:{float u=t-2.6f;v=(sn(170+8*sn(31,t),t)+.6f*sn(255+10*sn(23,t),t))*env(t,.6f,2)*.2f+metal(1400,fmodf(t,.3f),.03f)*(t>1.6f&&u<0?.5f:0)+(u>0&&u<.7f?(n-lp)*(sn(60,t)>0?.8f:.15f):0)+(sn(55,t)*env(t-3.15f,.003f,.4f)+(n-lp)*env(t-3.15f,.002f,.3f))*.8f;}break;
    case 24:{for(int i=0;i<5;i++){float u=t-1-i*.24f;v+=((n-lp)*env(u,.03f,.05f)*.8f+metal(2200+i*190,u-.04f,.16f)*.25f);}v+=metal(3100,t-2.92f,.05f)*.7f+(sn(48,t)*env(t-3.02f,.003f,.55f)+(n-lp)*env(t-3.02f,.002f,.3f))*.9f+metal(880,t-3.05f,.6f)*.35f;}break;
    case 25:{float u=t-3.2f;for(int i=0;i<12;i++)v+=metal(300+i*14,t-.75f-i*.055f,.05f)*.3f;v+=sn(110+140*fase(t,1.2f,3.2f),t)*(t>1.2f&&u<0?.25f:0)*(1+.5f*sn(14,t))+lp*(t>1.3f&&u<0?(t-1.3f)*1.1f:0)+(u>0?(sn(900*expf(-u*5)+40,u)+(n-lp)*.5f)*env(u,.003f,.4f)*.8f:0);}break;
    case 26:{float v1=1+.005f*sn(5.5f,t);v=(sn(261.6f*v1,t)+sn(329.6f*v1,t)+sn(392*v1,t)+.6f*sn(523.2f*v1,t)+.35f*sn(784*v1,t))*env(t,.9f,2.6f)*.17f+metal(1568,t-1.4f,.8f)*.25f+metal(2093,t-2.85f,.9f)*.45f+(n-lp)*env(t-2.65f,.18f,.1f)*.4f+sn(65,t)*env(t-2.85f,.004f,.5f)*.7f;}break;
    default:v=(n-lp)*env(t,.3f,.2f)*.25f+metal(880,t-.6f,.35f)*.35f+(n-lp)*env(t-1.55f,.2f,.05f)*.5f+metal(640,t-1.78f,.4f)*.8f+sn(70,t)*env(t-1.78f,.004f,.25f);
  }
  return v+thump;
}
static void playFx(int fx,float vol){
  static BYTE wav[44+SR*5*2];if(vol<=0)return;
  const float dur=fx>=12?5.f:3.f; // suara finisher lebih panjang
  PlaySoundA(0,0,0);int n=(int)(SR*dur),bytes=n*2;
  DWORD hdr[11]={0x46464952,(DWORD)(36+bytes),0x45564157,0x20746d66,16,0x00010001,SR,SR*2,0x00100002,0x61746164,(DWORD)bytes};
  memcpy(wav,hdr,44);short*o=(short*)(wav+44);float lp=0;
  for(int i=0;i<n;i++){float t=i/(float)SR,v=sample(fx,t,lp)*vol*(t>dur-.4f?(dur-t)/.4f:1);v=v/(1+fabsf(v)*.6f);o[i]=(short)(v*30000);}
  PlaySoundA((LPCSTR)wav,0,SND_MEMORY|SND_ASYNC|SND_NODEFAULT);
}
