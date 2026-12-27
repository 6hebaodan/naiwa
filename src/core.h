#include <bits/stdc++.h>
#include <omp.h>
using namespace std;
constexpr float pi=M_PI,D=pi/180;
using uc=unsigned char;
struct V{
 float x=0,y=0,z=0;
 V operator+(V p)const{return {x+p.x,y+p.y,z+p.z};}
 V operator-(V p)const{return {x-p.x,y-p.y,z-p.z};}
 V operator*(V p)const{return {x*p.x,y*p.y,z*p.z};}
 V operator*(float k)const{return {x*k,y*k,z*k};}
 V&operator+=(V p){return *this=*this+p;}
 V&operator*=(float k){return *this=*this*k;}
 float dot(V p)const{return x*p.x+y*p.y+z*p.z;}
 V cross(V p)const{return {y*p.z-z*p.y,z*p.x-x*p.z,x*p.y-y*p.x};}
 float sq()const{return dot(*this);}
 float mag()const{return sqrtf(sq());}
 V dir()const{return *this*(1/sqrtf(sq()+1e-20f));}
 V roll(float a)const{return {x*cosf(a)+y*sinf(a),y*cosf(a)-x*sinf(a),z};}
 V ry(float a)const{return {x*cosf(a)+z*sinf(a),y,z*cosf(a)-x*sinf(a)};}
 V pitch(float a)const{return {x,y*cosf(a)-z*sinf(a),z*cosf(a)+y*sinf(a)};}
};
V one{1,1,1},white{255,255,255},Y{0,1,0},Z{0,0,1},X{1,0,0};
float sat(float a){return clamp(a,0.f,1.f);}
float sqr(float a){return a*a;}
float smooth(float a,float b,float t){t=sat((t-a)/(b-a));return t*t*(3-2*t);}
float bump(float f,float a,float b){return expf(-sqr((f-a)/b));}
template<class T>T mix(T a,T b,float x){return a+(b-a)*x;}
template<int K>struct Track{
 vector<array<float,K+1>> frames;
 void open(string file,int count) {
  ifstream in(file);array<float,K+1> f;
  while(in>>f[0]){for(int j=1;j<=K;j++)if(!(in>>f[j]))abort();if(!frames.empty()&&f[0]<=frames.back()[0])abort();frames.push_back(f);}
  if(count!=frames.size()){cerr<<file<<": expected "<<count<<", got "<<frames.size()<<endl;abort();}
 }
 array<float,K> operator()(float t)const{
  int n=frames.size(),i=0;
  while(i<n-2 && t>frames[i+1][0])i++;
  auto &a=frames[max(0,i-1)],&b=frames[i],&c=frames[i+1],&d=frames[min(i+2,n-1)];
  float h=c[0]-b[0];t=sat((t-b[0])/h);array<float,K> o;
  for(int j=1;j<=K;j++){
   float q=c[j]-b[j],s=(b[j]-a[j])*2*h/(c[0]-a[0]),e=(d[j]-c[j])*2*h/(d[0]-b[0]);
   auto limit=[](float x,float y){return x*y>0?2*x*y/(x+y):0.f;};
   float m=limit(s,q),l=limit(e,q);
   o[j-1]=b[j]+t*(m+t*(3*q-2*m-l+t*(m+l-2*q)));
  }return o;
 }
};
Track<10> torso;Track<8> legs;Track<12> hands;Track<2> lips;
template<class T>void readRaw(T& v,const char*filename){
 FILE*fp=fopen(filename,"rb");if(!fp||fread(&v,1,sizeof v,fp)!=sizeof v){cerr<<filename<<" read failed\n";abort();}fclose(fp);
}
struct Pixel{uc r,g,b;V vec()const{return V{float(r),float(g),float(b)};}};
uc pack(float a){return (uc)min(255.f,max(0.f,a+.5f));}
Pixel pix(V v){return {pack(v.x),pack(v.y),pack(v.z)};}
struct Fragment{float z;V c;};
struct Vertex{V pos,c;};
enum Mat{SKIN,ARM,FOOT,COAT,CUFF,TRIM,GOLD,OUTLINE,IRIS,EYE,HIGH,LIP,LINING,STITCH};
const V light=V{-.445,.769,.48}.dir(),halfv=(light+Z).dir(),sideLight=V{.65,.66,-.25}.dir();
V shade(V p,V n,V tint,Mat mat){
 if(n.z<0)n=n*(-1);
 float r=sqr(1-sat(n.z)),d=sat(.5f+.52f*n.dot(light)),e=max(0.f,n.dot(sideLight)),h=sat(n.dot(halfv));
 switch(mat){
 case SKIN:case FOOT:case ARM:case IRIS:{
   float g=.815f+.185f*smooth(-.12,.48,p.y);
   float hi=.085f*powf(h,16)+.11f*powf(e,5)+.12f*r;
   V b={min(1.019f,.783f+.263f*d),.655f+.341f*d,.553f+.397f*d};
   if(mat==FOOT)b=b*V{1,.961,.939};
   if(mat==IRIS)b=b*V{.976,.97,1};
   return (tint*b+V{73,123,151}*hi+V{7,9,18}*sqr(1-d))*g;
 }
 case GOLD:{
   float a=.47f+.22f*d+.25f*sinf(20*n.y+1.6f)+.13f*sinf(n.x*15+2);
   return V{246,176,55}*(a+.22f)+V{252,226,119}*(.66f*powf(h,37)+.56f*r+.38f*e);
 }
 case COAT:case CUFF:case TRIM:case STITCH:{
   float dark=mat==CUFF?.59f:mat==TRIM?.47f:mat==STITCH?1.78f:1;
   float sh=powf(h,48)+.5f*powf(sat(n.dot(V{.31,.59,.744})),27);
   V base=V{6,8,12}+V{12,14,18}*d+V{12,15,21}*smooth(-.38,.58,n.y)+V{25,29,33}*powf(h,13)+V{34,33,33}*sh+V{26,30,34}*r+V{17,17,16}*powf(e,5)+V{7,4,0}*sqr(min(n.y,0.f));
   return (base*tint)*dark;
 }
 case EYE:return V{13,11,9}+V{5,8,12}*smooth(-.3,.86,n.y)+V{15,16,16}*powf(h,52)+V{28,23,12}*r+V{6,5,3}*smooth(-.6,-.94,n.y);
 case OUTLINE:return tint*(.78f+.24f*d);
 case LIP:return tint*(.93f+.1f*d);
 case LINING:return tint*(.86f+.14f*d);
 default:return tint;
 }
}
struct Point{V pos,tint;};
struct Buffer{
 int w,h,ss;float scale,mx,my;vector<Fragment> a;vector<Point> ps;vector<Vertex> vs;
 int x0=INT_MAX,x1=INT_MIN,y0=INT_MAX,y1=INT_MIN;
 Buffer(float sc,int s):ss(s){
   scale=sc*s;w=2*s*ceilf(sc*1.48);h=s*ceilf(sc*2.74);mx=w*.5f;my=s*ceilf(sc*2.43);
   a.assign(size_t(w)*h,{-20,{}});
 }
 void tri(Vertex A,Vertex B,Vertex C){
   V p=A.pos,d=B.pos-p,e=C.pos-p;
   float det=d.x*e.y-d.y*e.x;if(fabsf(det)<1e-6f)return;
   int xl=max(0,(int)ceilf(min(p.x,min(B.pos.x,C.pos.x)))),xr=min(w-1,(int)floorf(max(p.x,max(B.pos.x,C.pos.x))));
   int yt=max(0,(int)ceilf(min(p.y,min(B.pos.y,C.pos.y)))),yb=min(h-1,(int)floorf(max(p.y,max(B.pos.y,C.pos.y))));
   if(xl>xr||yt>yb)return;
   x0=min(x0,xl);x1=max(x1,xr);y0=min(y0,yt);y1=max(y1,yb);
   float id=1.f/det,dx=e.y*id,ex=-d.y*id,dy=-e.x*id,ey=d.x*id;
   V cd=B.c-A.c,ce=C.c-A.c;
   for(int y=yt;y<=yb;y++){
    float u=(xl-p.x)*dx+(y-p.y)*dy,v=(xl-p.x)*ex+(y-p.y)*ey;Fragment*q=&a[y*w+xl];
    for(int x=xl;x<=xr;x++,q++,u+=dx,v+=ex){
     if(u>=-.00007f&&v>=-.00007f&&u+v<=1.00007f){
       float z=p.z+u*d.z+v*e.z;
       if(z>q->z){q->z=z;q->c=A.c+cd*u+ce*v;}
     }
    }
   }
 }
 template<class F>void surface(int nu,int nv,Mat mat,F fun,bool wrap=true){
   int m=(nu+1)*(nv+1),step=nu+1;ps.resize(m);vs.resize(m);
   for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
     auto q=fun(i*(1.f/nu),j*(1.f/nv));q.pos=q.pos.pitch(.088f);ps[j*step+i]=q;
   }
   for(int j=0;j<=nv;j++)for(int i=0;i<=nu;i++){
     int k=j*step+i;V p=ps[k].pos;
     V u=ps[i<nu?k+1:wrap?k-nu+1:k].pos-ps[i>0?k-1:wrap?k+nu-1:k].pos;
     V v=ps[j<nv?k+step:k].pos-ps[j>0?k-step:k].pos;
     if(u.sq()<1.e-13f&&wrap){int l=j<nv?k+step:k-step;u=ps[i<nu?l+1:l].pos-ps[i>0?l-1:l].pos;}
     V n=u.cross(v).dir();
     vs[k]={{p.x*scale+mx-.5f,my-p.y*scale-.5f,p.z},shade(p,n,ps[k].tint,mat)};
   }
   for(int j=0;j<nv;j++)for(int i=0;i<nu;i++){
     int k=j*step+i;tri(vs[k],vs[k+1],vs[k+step]);tri(vs[k+step+1],vs[k+1],vs[k+step]);
   }
 }
 template<class F>void sphere(V c,V r,Mat mat,V tint,F transform,int n=36){
   surface(n,n/2,mat,[&](float u,float v){
     float a=2*pi*u,b=(v-.5f)*pi;V p={sinf(a)*cosf(b),sinf(b),cosf(a)*cosf(b)};
     return Point{transform(c+p*r),tint};
   });
 }
 template<class F>void tube(F path,int samples,int edges,Mat mat,V tint,V ref=Z){
   struct Slice{V p,t,b;float r;};vector<Slice> plane(samples+1);
   for(int k=0;k<=samples;k++){
    float s=float(k)/samples;
    auto [p,r]=path(s);V tangent=(path(min(1.f,s+.001f)).first-path(max(0.f,s-.001f)).first).dir();
    if(abs(ref.dot(tangent))>.9999f)ref=X;
    V t=ref.cross(tangent).dir();ref=tangent.cross(t);plane[k]={p,t,ref,r};
   }
   surface(edges,samples,mat,[&](float u,float v){
    auto&s=plane[(int)roundf(v*samples)];return Point{s.p+(s.t*cosf(2*pi*u)+s.b*sinf(2*pi*u))*s.r,tint};
   });
 }
};
