#include "actor.h"
#include "../campuses/ncepu/layout.h"
constexpr int W = campus::width, H = campus::height;
struct Cell{
 V color;float a=0;
 Cell operator*(float x)const{return {color*x,a*x};}
 Cell operator+(Cell b)const{return {color+b.color,a+b.a};}
 Cell operator-(Cell b)const{return {color-b.color,a-b.a};}
};
struct Sprite{
 int w,h,mx,my;
 vector<Cell> cells;
 Sprite(const Buffer&t){
  int k=t.ss,L=t.x0/k-4,T=t.y0/k-4;
  w=t.x1/k+6-L;h=t.y1/k+6-T;mx=t.mx/k-L;my=t.my/k-T;
  vector<float> z(w*h,-20);cells.resize(w*h);
  for(int y=3;y<h-3;y++)for(int x=3;x<w-3;x++){
    int ix=(x+L)*k,iy=(y+T)*k,idx=y*w+x;
    if(ix<0 || iy<0 || ix+k>t.w || iy+k>t.h)continue;
    V c={};float a=0,d=-20;
    for(int j=0;j<k;j++){
      const Fragment* p=&t.a[(iy+j)*t.w+ix];
      for(int i=0;i<k;i++,p++)if(p->z>-19){a+=1;c+=p->c;d=max(d,p->z);}
    }
    if(a>0){z[idx]=d;cells[idx]={c*(1.f/(k*k)),a/(k*k)};}
  }
  const float sc=t.scale/k;
  vector<float> ao(w*h,1);
  int offsets[3][6],radius[]={int(sc*.018f),int(sc*.051f),int(sc*.12f)};
  for(int j=0;j<3;j++)for(int i=0;i<6;i++){
    float angle=pi*(i/6.f+.052f*j);
    offsets[j][i]=int(roundf(radius[j]*cosf(angle)))+int(roundf(radius[j]*sinf(angle)))*w;
  }
  for(int y=2;y<h-2;y++)for(int x=2;x<w-2;x++){
    int idx=y*w+x;float d=z[idx];if(d<-19)continue;
    float occ=0;
    for(int j=0;j<3;j++)if(x>radius[j]&&y>radius[j]&&x+radius[j]+1<w&&y+radius[j]+1<h){
      float r=radius[j]/sc;
      for(int i=0;i<6;i++){
        int shift=offsets[j][i];float a=z[idx-shift]-d,b=z[idx+shift]-d;
        auto horizon=[&](float u){return u<-.9f?-1.f:u/sqrtf(u*u+r*r);};
        float oc=sat(horizon(a)+horizon(b)-.04f);
        occ+=oc*sat(1.f-(max(a,b)-.13f)*1.95f);
      }
    }
    ao[idx]=1-.028f*occ;
  }
  for(int p=w+1;p<(h-1)*w-1;p++)if(cells[p].a>0){
    float a=ao[p]*.3f+.118f*(ao[p+1]+ao[p-1]+ao[p+w]+ao[p-w])+.057f*(ao[p+w+1]+ao[p+w-1]+ao[p-w+1]+ao[p-w-1]);
    cells[p].color=cells[p].color*V{a,.99f*a+.01f,.92f*a+.08f};
  }
 }
 void soften(){
  vector<Cell> t(cells.size());
  for(int i=2*w;i<(h-2)*w;i++)t[i]=cells[i]*.42f+(cells[i-w]+cells[i+w])*.24f+(cells[i-2*w]+cells[i+2*w])*.05f;
  for(int i=2;i<(h-1)*w;i++)cells[i]=t[i]*.42f+(t[i-1]+t[i+1])*.24f+(t[i-2]+t[i+2])*.05f;
 }
 Cell get(float x,float y)const{
  if(x<0||y<0||x>=w-1||y>=h-1)return {};
  int i=int(x),j=int(y);float u=x-i,v=y-j;
  const Cell*p=&cells[j*w+i];return mix(mix(p[0],p[1],u),mix(p[w],p[w+1],u),v);
 }
 void draw(Pixel*out,float cx,float floor,float ratio,float back,float opacity=1)const{
  int l=max(0,int(cx-mx*ratio)-1),r=min(W,int(cx+(w-mx)*ratio)+2);
  int top=max(0,int(floor-my*ratio)-1),bottom=min(H,int(floor+(h-my)*ratio)+2);
  float factor=1-.056f*back;
  for(int y=top;y<bottom;y++){
   float fy=(y-floor)/ratio+my;Pixel* p=out+y*W+l;
   for(int x=l;x<r;x++,p++){
    float fx=(x-cx)/ratio+mx;Cell q=get(fx,fy);if(q.a<=0)continue;
    *p=pix((q.color*factor+V{2.5,3,4.6}*(back*q.a))*opacity+p->vec()*(1.f-opacity*q.a));
   }
  }
 }
};
void spot(Pixel*dst,float cx,float cy,float sx,float sy,float power,float drift=0){
 if(power<.001)return;
 int l=max(0,int(cx-sx*2.37f-abs(drift)*sy*2.37f)),r=min(W,int(cx+sx*2.37f+abs(drift)*sy*2.37f));
 int t=max(0,int(cy-sy*2.37f)),b=min(H,int(cy+sy*2.37f));
 for(int y=t;y<b;y++){
  float v=sqr((y-cy)/sy),mx=cx+drift*(y-cy);
  for(int x=l;x<r;x++){
   float d=v+sqr((x-mx)/sx);if(d>5.9)continue;
   float a=power*expf(-d);
   Pixel&p=dst[y*W+x];p=pix(p.vec()*V{1.f-a,1.f-.977f*a,1.f-.895f*a});
  }
 }
}
void shadow(Pixel*out,Actor&p,float x,float y,float s,float alpha){
 float lift=min(p.shoe[0].y,p.shoe[1].y);
 spot(out,x+.173f*s,y-.061f*s,.675f*s,.14f*s,.255f*alpha,-1.13f);
 spot(out,x+.019f*s,y+.022f*s,.451f*s,.072f*s,(.246f-lift*.44f)*alpha,-.24f);
 for(V foot:p.shoe){
  float h=foot.y,fx=x+s*(foot.x+h*.27f),fy=y+s*(.088f*foot.z-.04f*h+.004f);
  spot(out,fx+.026f*s,fy,(.193f+.24f*h)*s,(.046f+.111f*h)*s,.41f*alpha*expf(-7*h),-.26f);
  spot(out,fx,fy+.005f*s,.147f*s,.019f*s,.626f*alpha*expf(-18*h));
 }
}
constexpr int tw=800,th=154;
uc title[2][tw*th];float matte[2][tw*th],txshadow[2][tw*th];
void glyphs(){
 readRaw(title,"motion/captions.raw");
 for(int m=0;m<2;m++){
  for(int y=4;y<th-4;y++)for(int x=4;x<tw-4;x++){
    int p=y*tw+x;
    float a=title[m][p]/255.f,disc=0;
    for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++)disc+=title[m][p+i+j*tw]/(255.f*9);
    matte[m][p]=sat((a*.90f+.10f*disc-.659f)/.305f);
  }
  vector<float> tmp(tw*th);
  for(int y=0;y<th;y++)for(int x=0;x<tw;x++){
   int p=y*tw+x;float w=0;
   for(int i=-14;i<15;i++)if(x+i>=0&&x+i<tw){float a=expf(-sqr(i*.167f));tmp[p]+=a*matte[m][p+i];w+=a;}
   tmp[p]/=w;
  }
  for(int y=0;y<th;y++)for(int x=0;x<tw;x++){
   int p=y*tw+x;float w=0;
   for(int i=-14;i<15;i++)if(y+i>=0&&y+i<th){float a=expf(-sqr(i*.167f));txshadow[m][p]+=a*tmp[p+i*tw];w+=a;}
   txshadow[m][p]/=w;
  }
 }
}
// Fit the two glyph layers on the stone lintel. The plate is never resized.
void caption(Pixel* frame, int m) {
    constexpr auto region = campus::captions;
    constexpr int left = region.x, top = region.y, width = region.w, height = region.h;
    for (int j = 0; j < height; ++j) {
        for (int i = 0; i < width; ++i) {
            float x = (i + .5f) * tw / width - .5f;
            float y = (j + .5f) * th / height - .5f;
            auto sample = [&](const float *plane, float row) {
                int ix = min(int(x), tw - 2), iy = min(int(row), th - 2);
                float u = x - ix, v = row - iy;
                const float *p = plane + iy * tw + ix;
                return mix(mix(p[0], p[1], u), mix(p[tw], p[tw+1], u), v);
            };
            float a = sample(matte[m], y);
            float b = sample(txshadow[m], max(0.f, y - 5));
            Pixel &c = frame[(top + j) * W + left + i];
            c = pix(mix(c.vec() * (1.f - .88f*b), white, a));
        }
    }
}
