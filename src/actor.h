#include "core.h"
V profile[]={{0,.164},{.23,.181},{.366,.224},{.467,.319},{.537,.492},{.55,.633},{.535,.788},{.491,.909},{.447,1.007},{.424,1.139},{.411,1.304},{.38,1.462},{.301,1.579},{.184,1.644},{0,1.675}};
V spline(float k){
 k=clamp(k,0.f,13.999999f);int i=(int)k;float t=k-i;
 V a=profile[max(i-1,0)],b=profile[i],c=profile[i+1],d=profile[min(i+2,14)];
 return b+((c-a)+((a*2-b*5+c*4-d)+(b*3-a-c*3+d)*t)*t)*(t*.5f);
}
float radii[1801];uc embroidery[196*96];
void initPerson(){
 torso.open("motion/body.dat",187);hands.open("motion/hands.dat",106);legs.open("motion/feet.dat",135);lips.open("motion/lips.dat",71);
 for(int i=0;i<1801;i++){
   float a=0,b=14;for(int j=0;j<22;j++){float m=(a+b)*.5f;if(spline(m).y>i*.001f)b=m;else a=m;}radii[i]=spline(a).x;
 }
 readRaw(embroidery,"campuses/ncepu/logo.raw");
}
float radius(float y){float t=clamp(y*1000,0.f,1799.f);int i=(int)t;return mix(radii[i],radii[i+1],t-i);}
float surfZ(float x,float y){return .874f*sqrtf(max(.0001f,sqr(radius(y))-x*x));}
V skinClr(float y){return mix(mix(V{251,184,77},V{255,224,123},smooth(.12,.93,y)),V{255,248,148},smooth(.96,1.6,y));}
auto noChange=[](V p){return p;};
struct Actor{
 float f,x,ground,sc,off,lean,bow,yaw,tilt,hbow,hyaw,speech,width,blink;
 array<float,8> feet;
 Buffer &buf;bool jacket;
 V shoe[2],hand[2],elbow[2];
 Actor(float time,Buffer&target,bool coat):f(time),buf(target),jacket(coat){
   auto a=torso(f);
   x=a[0];ground=a[1];sc=a[2];off=.001f*a[3]+.055f*(bump(f,578,4)+bump(f,628,4)+bump(f,656,5));
   lean=D*a[4];bow=D*a[5];yaw=D*a[6];tilt=D*a[7]*.934f;hbow=D*a[8];hyaw=D*a[9];
   auto t=lips(f);speech=t[0]*.01f;width=t[1]*.01f;
   feet=legs(f);auto arm=hands(f);
   blink=0;
   for(float b:{26,46,86,117,142,154,204,239,268,293,320,359,381,415,436,471,503,525,547,586,614,643,677,701,734})blink=max(blink,bump(f,b,1.40f));
   for(int i=0;i<2;i++){
    int k=4*i,s=i*2-1;
    shoe[i]={feet[k]*.001f-x/sc,feet[k+1]*.001f,feet[k+2]*.001f};
    int j=6*i;
    elbow[i]=V{arm[j],arm[j+1],arm[j+2]}*.001f;hand[i]=V{arm[j+3],arm[j+4],arm[j+5]}*.001f;
    float clap=bump(f,20.45f,1.1f)+bump(f,32.7f,1.64f);hand[i].x-=s*clap*.041f;
    if(i==1)shoe[i]+=V{.16f,.023f,.04f}*(smooth(41,48,f)*smooth(151,142,f));
    else shoe[i]+=V{.09f,-.064f,.0f}*bump(f,579,4.7f)+V{-.088f,-.143f,.0f}*bump(f,656,4.8f);
    float dn=smooth(297,303,f)*smooth(684,678,f);
    if(dn>0){
     float hip=.032f*sinf((f-300)*.283f)*dn,el=.024f*cosf((f-300)*.283f)*dn;
     hand[i].y+=s*hip+.18f*(.13f-off);elbow[i].y+=s*el;
     elbow[i].x+=s*.46f*(.14f-off)*dn;hand[i].z+=s*el;
    }
   }
 }
 V root(V p)const{
    V pivot={0,.475,0};
    return (p-pivot).pitch(bow).ry(yaw).roll(lean)+pivot+V{0,off,0};
 }
 V body(V p)const{
    V c={0,1.032f,0};float b=smooth(.806,1.255,p.y);
    V q=(p-c).pitch(hbow*b).ry(hyaw*b).roll(tilt*b)+c+Y*(.058f*smooth(.22f,.68f,abs(tilt))*b);
    if(p.y<.67f){
      float v=smooth(.69f,.15f,p.y),sh=(.13f-off)*.3f;q.x*=1+sh*v;q.z*=1+.5f*sh*v;
    }
    return root(q);
 }
 void skin(){
   buf.surface(116,92,SKIN,[&](float u,float v){
     V q=spline(14*v);float r=q.x,y=q.y,a=u*2*pi,x=r*sinf(a),z=.874f*r*cosf(a);
     float ao=1-.046f*bump(y,1.01,.087)*smooth(.06,.36,z);
     if(jacket){
      ao-=.11f*bump(y,.996,.069)*smooth(.115,.38,abs(x));
      ao-=.10f*bump(abs(a>pi?2*pi-a:a),.728,.14)*smooth(.34,.59,y)*smooth(1.05,.84,y);
     }
     V p={x,y,z};
     for(auto &h:hand)ao-=.19f*expf(-(p-h).sq()*33);
     return Point{body(p),skinClr(y)*ao};
   });
 }
 void face(){
  for(int side:{-1,1}){
   float s=side,close=smooth(.31,.98,blink);V c={s*.231f,1.363f,.279f};
   auto eye=[&](V p){p.y*=1-.97f*close;p.z*=1-.52f*close;return body(c+p.pitch(-.11f).ry(s*.549f));};
   if(close>.89){
     buf.tube([&](float t){
       float x=s*.238f+.087f*(t*2-1),y=1.363f-.014f*sinf(pi*t);
       return make_pair(body({x,y,surfZ(x,y)+.004f}),.008f*powf(max(.001f,sinf(pi*t)),.37f));},22,8,OUTLINE,{54,32,18});
   }else{
    buf.sphere({0,0,.003},{.114,.123,.041},OUTLINE,{60,38,16},eye,60);
    buf.sphere({0,0,.007},{.110,.118,.042},IRIS,{255,231,123},eye,60);
    float gx=-s*.008f+.008f*sinf(hyaw*2.1f)+.002f*sinf(.063f*f),gy=.002f-.006f*sinf(2*hbow);
    buf.sphere({gx,gy,.031},{.081,.091,.044},EYE,{},eye,60);
    buf.sphere({gx-.027f,gy+.043f,.066},{.0151,.014,.009},HIGH,{249,250,242},eye,28);
    buf.sphere({gx+.024f,gy+.019f,.072},{.006,.006,.004},HIGH,{238,245,255},eye,20);
   }
  }
  float w=.156f*width,talk=speech;
  buf.surface(65,28,LIP,[&](float u,float v){
     float t=(u-.5f)*2,edge=powf(max(.00001f,1-t*t),.67f);
     float x=w*t,sm=1.163f+.018f*t*t*(1-.96f*talk);
     float y=sm+((v-.5f)*(.018f+.148f*talk)-.023f*talk)*edge;
     V c=mix(V{54,24,13},V{72,23,24},talk);
     if(talk>.24&&v<(.29f-.36f*t*t)*smooth(.24,.7,talk))c=mix(V{220,93,89},V{255,151,124},v*3);
     if(talk>.45&&v>.868f+.186f*t*t+.11f*(1-smooth(.32,.58,talk)))c={253,235,201};
     if(v<.06f||v>.96f)c={65,28,13};
     return Point{body({x,y,surfZ(x,y)+.0064f}),c};
  },false);
 }

 void trainer(V center,float ang,float dir){
  auto tr=[&](V p){return center+p.pitch(ang).ry(dir);};
  auto sneaker=[](float u,float v,float add=0.f){
   float a=2*pi*u,y=v*.246f-.119f,zv=cosf(a),cut=smooth(.55,1,v);
   float w=.169f*powf(max(.0f,sinf(pi*v)),.255f)*(1+.04f*zv)+add;
   float d=.234f*powf(max(.0f,sinf(pi*v)),.224f)+add;
   float z=.052f-.08f*cut+d*zv;
   return V{w*sinf(a),y+.041f*sqr(max(0.f,-zv))*v-.045f*sqr(max(0.f,zv))*v,z};
  };
  buf.surface(62,36,COAT,[&](float u,float v){return Point{tr(sneaker(u,v)),one*.947f};});
  auto sole=[](float u,float v){
    float a=2*pi*u,c=cosf(a),s=sinf(a),b=.994f+.018f*sinf(v*pi)-.032f*smooth(.139f,0.f,v);
    return V{s*b*.169f*(1+.038f*c),-.121f+.059f*v+.022f*sqr(max(0.f,c)),.056f+b*.232f*c};
  };
  buf.surface(62,14,CUFF,[&](float u,float v){return Point{tr(sole(u,v)),one*(v<.28f?.64f:1.19f)};});
  buf.surface(64,7,LINING,[&](float u,float v){
    V p=sole(u,.51f+.38f*v);p.x*=1.008f;p.z=(p.z-.056f)*1.008f+.056f;
    return Point{tr(p),V{251,202,99}};
  });
  buf.surface(62,4,CUFF,[&](float u,float v){
    V p=sole(u,0.f);p.x*=v;p.z=(p.z-.056f)*v+.056f;p.y=-.121f+v*(p.y+.121f);
    return Point{tr(p),one*.76f};
  });
  buf.tube([&](float v){float a=2*pi*v;return make_pair(tr({.139f*sinf(a),.117f,-.008f+.147f*cosf(a)}),.019f);},58,10,CUFF,one*.91f,Y);
  buf.tube([&](float v){float a=2*pi*v;return make_pair(tr({.135f*sinf(a),.137f,-.008f+.138f*cosf(a)}),.0076f);},58,8,STITCH,one*.72f,Y);
  for(int s:{-1,1}){
    for(int j=0;j<2;j++)buf.tube([&](float t){
      return make_pair(tr(sneaker(s*(.154f+.038f*j+.065f*t),.315f+.418f*t,.002f)),.0105f);},12,8,GOLD,one);
    buf.tube([&](float t){return make_pair(tr(sneaker(s*(.045f+.042f*t),.775f-.305f*t,.002f)),.007f);},11,8,STITCH,one*1.13f);
  }
  for(int j=0;j<3;j++)buf.tube([&](float v){
    return make_pair(tr(sneaker((v-.5f)*(.133f-j*.019f),.552f+.105f*j+.012f*sinf(pi*v),.004f)),.007f);},14,9,j==0?GOLD:STITCH,one*.991f,Y);
  buf.tube([&](float v){return make_pair(tr(sneaker((v-.5f)*.287f,.438f-.028f*sinf(v*pi),.001f)),.0037f);},25,7,STITCH,one*.69f,Y);
 }
 void lower(){
  for(int i=0;i<2;i++){
   float s=i*2-1,angle=feet[4*i+3]*D;
   V a=root({s*.235f,.358f,-.018f}),b=shoe[i];
   float lift=b.y,dir=yaw+s*.132f;
   if(i==1)dir+=.64f*smooth(41,48,f)*smooth(151,142,f);
   if(f>570&&f<600)dir-=.65f*smooth(570,580,f)*smooth(600,587,f)*s;
   float h=.121f+(jacket?.088f:.048f)*abs(sinf(angle));
   V center=b+Y*h;
   V k=mix(a,center,.5f)+V{s*.016f,.026f,.031f+min(.126f,lift*.642f)}.ry(yaw);
   if(f>41&&f<152&&i==1)k+=V{.115f,.086f,.142f}*smooth(41,49,f)*smooth(152,144,f);
   if(f>545&&f<668&&angle<0)k.y-=.043f;
   if(f>570&&f<585&&i==0)k.y-=.052f*bump(f,578,4.0f);
   buf.tube([&](float t){
    V p=mix(a,center,t)+(k-(a+center)*.5f)*(4*t*(1-t));
    return make_pair(p,.112f+.041f*sqr(1-t)+.017f*sinf(t*pi));},22,32,FOOT,{252,191,82});
   if(jacket){trainer(center,angle,dir);continue;}
   buf.surface(64,38,FOOT,[&](float u,float v){
     float a=2*pi*u,t=pi*(v-.5f);
     float r=powf(max(0.f,cosf(t)),.626f);
     float y=copysignf(powf(abs(sinf(t)),.74f),t)*.119f;
     float toe=.023f*smooth(.11,-.09,y);
     V p=center+V{.161f*r*sinf(a),y,.192f*r*cosf(a)+toe}.pitch(angle).ry(dir);p.y=max(0.f,p.y);
     V c=mix(V{245,173,64},V{255,207,96},smooth(.04,.38,v));return Point{p,c};
   });
  }
 }
 float flare()const{
  return .046f+.104f*bump(f,48,5)+.06f*bump(f,91,39)+.074f*bump(f,141,10)+.17f*bump(f,228,6)+.064f*bump(f,590,6)+.068f*bump(f,647,6)+.021f*sinf(.273f*f);
 }
 V coat(float u,float v,float extra=0)const{
  float w=.722f+.23f*sqr(v-.6f)+flare()*(1-v),a=mix(w,pi*2-w,u);
  float y=.371f+v*.638f+.018f*sinf(3*a+1.6f)-.01f*cosf(a*4.04f)+flare()*sqr(1-v)*(.38f-.5f*cosf(a))+.021f*smooth(.92,1,v);
  float wave=pi*(3*v+.023f*sinf(7*a+.4f)+.012f*sinf(16*a));
  float seam=.041f*powf(sat(abs(sinf(wave))),.55f);
  float noise=.0036f*sinf(25*a-18*v+.82f*sinf(4*a))+.0023f*cosf(20*a+52*v)+.0024f*cosf(41*a-9*v);
  float r=radius(y)+.038f+seam+noise+extra+(flare()-.04f)*(.52f-.25f*cosf(a))*sqr(1-v);
  return root({sinf(a)*r,y,cosf(a)*r*.906f});
 }
 void clothes(){
  buf.surface(174,87,COAT,[&](float u,float v){
   float a=(u-.5f)*4.85f+pi;
   return Point{coat(u,v),one*(1-.23f*powf(abs(cosf((v*3+.022f*sinf(7*a))*pi)),29))};
  },false);
  for(int s=0;s<=1;s++){
   buf.surface(9,69,LINING,[&](float u,float v){return Point{coat(float(s),v,-u*.118f),V{22,22,25}};},false);
   buf.tube([&](float v){return make_pair(coat(s,v,.002),.018f);},75,10,TRIM,one);
   buf.tube([&](float v){return make_pair(coat(s,v,.017),.0053f);},75,8,GOLD,one);
   for(int i=0;i<39;i++)buf.sphere(coat(s,(i+.5f)/39.f,.019f),{.0088,.0041,.0089},GOLD,one,noChange,8);
  }
  buf.tube([&](float u){return make_pair(coat(u,.012f,.003f),.023f);},136,14,CUFF,one);
  buf.tube([&](float u){return make_pair(coat(u,.964f,.012f),.049f);},148,18,COAT,one*.82f);
  buf.tube([&](float u){return make_pair(coat(u,.929f,.041f),.0052f);},126,7,STITCH,one*.65f);
  V p=coat(1,.103f,.027f);
  buf.sphere(p,{.018,.021,.018},GOLD,one,noChange,16);
  buf.tube([&](float v){return make_pair(p+V{.01f*sinf(f*.167f),-.056f,.012f}*v,.011f);},6,8,GOLD,one);
  buf.surface(120,56,HIGH,[&](float u,float v){
   int i=min(195,(int)(u*196)),j=min(95,int((1-v)*96));
   float alpha=embroidery[j*196+i]/255.f;
   return Point{coat(.018f+.091f*u,.758f+v*.142f,alpha>.24f?.006f:-.012f),V{255,218,129}*(.9f+.1f*v+.05f*cosf(v*88))};
  },false);
 }

 void arms(){
  for(int i=0;i<2;i++){
    float s=2*i-1;
    V a={s*.426f,.87f,.006f},b=elbow[i],c=hand[i];
    float l=(a-b).mag()+(b-c).mag();
    float t0=clamp(1-.093f/l,.67f,.94f);
    auto armLine=[&](float t){return root(mix(a,c,t)+(b-(a+c)*.5f)*(3.58f*t*(1-t)));};
    V ec=armLine(1.f);
    float point=i==0?smooth(155,163,f)*smooth(192,180,f):0;
    float rad=.104f+.014f*smooth(.35,.646,l);
    buf.tube([&](float t){
     float r=rad*(.973f+.062f*sinf(pi*t)-.04f*t);
     if(!jacket)r*=1-.07f*smooth(.74f,1.f,t);
     return make_pair(armLine(t),r);
    },38,30,ARM,{255,207,89},Z);
    buf.sphere(ec,{rad*.956f,rad*.96f,rad*.982f},ARM,{255,212,99},noChange,36);
    if(point>.01f){
     V tip=ec+V{.009f,.185f,.002f}.ry(yaw)*point;
     buf.tube([&](float v){return make_pair(mix(ec,tip,v),mix(.059f,.042f,v));},12,18,ARM,{255,215,106});
     buf.sphere(tip,{.042,.045,.043},ARM,{255,216,106},noChange,20);
     buf.sphere(ec+V{.093f,.03f,.022f}*point,{.049,.055,.054},ARM,{255,216,106},noChange,20);
    }
    if(jacket){
      int segs=(int)clamp(l*4.25f,2.f,5.f);
      buf.tube([&](float t){
        float puff=powf(abs(sinf(t*segs*pi)),.5f);
        float r=(.143f+.019f*puff+.0025f*sinf(55*t)-.025f*t)*(.97f+.014f*sinf(26*t+f*.091f));
        return make_pair(armLine(t*t0),r);
      },56,36,COAT,one);
      buf.sphere(armLine(.111f),{.144,.144,.144},COAT,one,noChange,36);
      buf.tube([&](float t){
        return make_pair(armLine(t0+(t-.81f)*.061f/l),.127f-.005f*t+.0022f*sinf(t*pi*7));
      },14,32,CUFF,one);
      buf.tube([&](float t){return make_pair(armLine(t0+.0105f/l+t*.005f/l),.121f-.024f*t);},3,32,TRIM,one);
    }
  }
 }
 void paint(){lower();skin();if(jacket)clothes();arms();face();}
};
