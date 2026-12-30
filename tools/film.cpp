// film: turns meshes and points per frame into raw pictures for ffmpeg. No window, no graphics card.
// film job.txt > rgb24. One thread draws one whole picture.
// job.txt:  size W H FRAMES | panel | cam ex ey ez tx ty tz fov | mesh file points|- r g b r2 g2 b2 grid | marks 0/1 | floor z
#include "cross.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <fstream>
#include <sstream>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <atomic>
#include <io.h>
#include <fcntl.h>
using std::vector;using std::string;
struct Mesh{vector<V3> p;vector<Tri> t;string pts;int64_t recSize=0;int real=8;int64_t frames=0;V3 front,back;double grid=0;};
struct Panel{V3 eye{2,-2,1.5},at{0,0,.5};double fov=35;bool marks=false;double floorZ=0;vector<Mesh> m;};
static void die(string s){fprintf(stderr,"film: %s\n",s.c_str());exit(2);}
static void loadMesh(Mesh&m,string f){FILE*h=fopen(f.c_str(),"rb");char g[8];int n[2];if(!h||fread(g,1,8,h)!=8||memcmp(g,"LOOMMSH1",8)||fread(n,4,2,h)!=2)die("bad mesh "+f);
  m.p.resize(n[0]);m.t.resize(n[1]);if(fread(m.p.data(),24,n[0],h)!=(size_t)n[0]||fread(m.t.data(),12,n[1],h)!=(size_t)n[1])die("short mesh "+f);fclose(h);}
static void openPoints(Mesh&m){FILE*h=fopen(m.pts.c_str(),"rb");char g[8];int n[6];if(!h||fread(g,1,8,h)!=8||memcmp(g,"LOOMPTS1",8)||fread(n,4,6,h)!=6||n[0]!=(int)m.p.size())die("bad points "+m.pts);
  m.real=n[1];m.recSize=16+int64_t(n[0])*3*n[1]*(n[2]?2:1);_fseeki64(h,0,SEEK_END);m.frames=(_ftelli64(h)-32)/m.recSize;fclose(h);if(m.frames<1)die("no frames in "+m.pts);}
static void readFrame(const Mesh&m,int64_t f,vector<V3>&P){if(m.pts.empty()){P=m.p;return;}f=std::min(f,m.frames-1);FILE*h=fopen(m.pts.c_str(),"rb");if(!h)die("cannot open "+m.pts);_fseeki64(h,32+f*m.recSize+16,SEEK_SET);
  P.resize(m.p.size());size_t want=P.size()*3,got;if(m.real==8)got=fread(P.data(),8,want,h);else{vector<float>b(want);got=fread(b.data(),4,want,h);for(size_t i=0;i<P.size();i++)P[i]={b[3*i],b[3*i+1],b[3*i+2]};}
  fclose(h);if(got!=want)die("short frame");}
struct Rast{int W,H;vector<float> z;vector<int> id;vector<float> u,v;
  Rast(int w,int h):W(w),H(h),z(w*h,1e30f),id(w*h,-1),u(w*h),v(w*h){}
  void tri(const V3 s[3],int k,bool persp){double x0=s[0].x,y0=s[0].y,x1=s[1].x,y1=s[1].y,x2=s[2].x,y2=s[2].y,A=(x1-x0)*(y2-y0)-(x2-x0)*(y1-y0);if(std::fabs(A)<1e-12)return;
    int a=std::max(0,(int)std::floor(std::min({x0,x1,x2}))),b=std::min(W-1,(int)std::ceil(std::max({x0,x1,x2}))),c=std::max(0,(int)std::floor(std::min({y0,y1,y2}))),d=std::min(H-1,(int)std::ceil(std::max({y0,y1,y2})));
    for(int y=c;y<=d;y++)for(int x=a;x<=b;x++){double px=x+.5,py=y+.5,w1=((px-x0)*(y2-y0)-(x2-x0)*(py-y0))/A,w2=((x1-x0)*(py-y0)-(px-x0)*(y1-y0))/A,w0=1-w1-w2;if(w0<0||w1<0||w2<0)continue;
      double Z;if(persp){double i=w0/s[0].z+w1/s[1].z+w2/s[2].z;Z=1/i;w1=w1/s[1].z*Z;w2=w2/s[2].z*Z;}else Z=w0*s[0].z+w1*s[1].z+w2*s[2].z;
      int q=y*W+x;if(Z<z[q]){z[q]=(float)Z;id[q]=k;u[q]=(float)w1;v[q]=(float)w2;}}}};
static void drawPanel(const Panel&pa,int64_t f,int W,int H,vector<unsigned char>&out,int ox,int fullW){
  const int S=2,w=W*S,h=H*S;
  vector<V3> P,N,U;vector<Tri> T;vector<int> owner;
  for(size_t i=0;i<pa.m.size();i++){vector<V3> q;readFrame(pa.m[i],f,q);int b=(int)P.size();for(auto&t:pa.m[i].t){T.push_back({t.a+b,t.b+b,t.c+b});owner.push_back((int)i);}
    P.insert(P.end(),q.begin(),q.end());U.insert(U.end(),pa.m[i].p.begin(),pa.m[i].p.end());}
  N.resize(P.size());for(auto&t:T){V3 n=cross(P[t.b]-P[t.a],P[t.c]-P[t.a]);N[t.a]=N[t.a]+n;N[t.b]=N[t.b]+n;N[t.c]=N[t.c]+n;}for(auto&n:N)n=unit(n);
  V3 fw=unit(pa.at-pa.eye),rt=unit(cross(fw,{0,0,1})),up=cross(rt,fw);double foc=h*.5/std::tan(pa.fov*3.14159265358979/360);
  auto proj=[&](V3 p){V3 d=p-pa.eye;double z=dot(d,fw);return V3{w*.5+foc*dot(d,rt)/z,h*.5-foc*dot(d,up)/z,z};};
  Rast cam(w,h);for(size_t i=0;i<T.size();i++){V3 s[3]={proj(P[T[i].a]),proj(P[T[i].b]),proj(P[T[i].c])};if(s[0].z<.05||s[1].z<.05||s[2].z<.05)continue;cam.tri(s,(int)i,true);}
  // light from the upper left of the camera, flat enough that folds throw shadows
  V3 L=unit(rt*-.75+up*.25+fw*-.35+V3{0,0,.75}),lx=unit(cross({0,0,1},L)),ly=cross(L,lx);
  double lo[2]={1e30,1e30},hi[2]={-1e30,-1e30};for(auto&p:P){double a=dot(p,lx),b=dot(p,ly);lo[0]=std::min(lo[0],a);hi[0]=std::max(hi[0],a);lo[1]=std::min(lo[1],b);hi[1]=std::max(hi[1],b);}
  const int SM=2048;double sc=(SM-8)/std::max(1e-6,std::max(hi[0]-lo[0],hi[1]-lo[1]));Rast sh(SM,SM);
  auto lp=[&](V3 p){return V3{(dot(p,lx)-lo[0])*sc+4,(dot(p,ly)-lo[1])*sc+4,-dot(p,L)};};
  for(size_t i=0;i<T.size();i++){V3 s[3]={lp(P[T[i].a]),lp(P[T[i].b]),lp(P[T[i].c])};sh.tri(s,0,false);}
  auto lit=[&](V3 p,V3 n){V3 q=lp(p+n*(2.5/sc+.002));double s=0;for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++){int x=(int)std::floor(q.x+dx*1.3),y=(int)std::floor(q.y+dy*1.3);s+=(x<0||y<0||x>=SM||y>=SM||sh.z[y*SM+x]>q.z-.001)?1:0;}return s/25;};
  auto ray=[&](int x,int y){return unit(fw*foc+rt*(x+.5-w*.5)+up*(h*.5-y-.5));};
  vector<char> isF(w*h,0);for(int y=0;y<h;y++)for(int x=0;x<w;x++){V3 r=ray(x,y);if(r.z<-1e-4){double t=(pa.floorZ-pa.eye.z)/r.z;if(t<=0)continue;double z=t*dot(r,fw);int q=y*w+x;if(z<cam.z[q]&&z<40){cam.z[q]=(float)z;isF[q]=1;}}}
  vector<float> col(size_t(w)*h*3);
  static const double off[16][2]={{1,0},{.92,.38},{.7,.7},{.38,.92},{0,1},{-.38,.92},{-.7,.7},{-.92,.38},{-1,0},{-.92,-.38},{-.7,-.7},{-.38,-.92},{0,-1},{.38,-.92},{.7,-.7},{.92,-.38}};
  for(int y=0;y<h;y++)for(int x=0;x<w;x++){int q=y*w+x;V3 r=ray(x,y);double g=.5+.5*(double)y/h;V3 sky{.80*g+.12,.84*g+.10,.90*g+.08},c=sky;double z=cam.z[q];
    if(z<1e29){V3 p=pa.eye+r*(z/dot(r,fw)),n,b;
      if(isF[q]){n={0,0,1};b={.74,.75,.77};double fx=p.x*2-std::floor(p.x*2),fy=p.y*2-std::floor(p.y*2);if(fx<.012||fy<.012)b=b*.88;}
      else{auto&t=T[cam.id[q]];double u=cam.u[q],v=cam.v[q],o=1-u-v;n=unit(N[t.a]*o+N[t.b]*u+N[t.c]*v);auto&m=pa.m[owner[cam.id[q]]];V3 gn=cross(P[t.b]-P[t.a],P[t.c]-P[t.a]);bool back=dot(gn,r)>0;b=back?m.back:m.front;if(back)n=n*-1;
        if(m.grid>0){V3 q2=U[t.a]*o+U[t.b]*u+U[t.c]*v;double a=q2.x/m.grid,d=q2.y/m.grid;a-=std::floor(a);d-=std::floor(d);if(a<.06||d<.06)b=b*.68;}}
      // darker in hollows: how much of the near surroundings stands above this spot
      double ao=0,rad=foc*.05/z;for(int k=0;k<16;k++){double rr=rad*(.35+.65*((k*7)%16)/16.);int X=x+(int)(off[k][0]*rr),Y=y+(int)(off[k][1]*rr);if(X<0||Y<0||X>=w||Y>=h)continue;double z2=cam.z[Y*w+X];if(z2>1e29)continue;V3 r2=ray(X,Y),s=pa.eye+r2*(z2/dot(r2,fw))-p;double l=std::sqrt(dot(s,s));if(l>1e-6&&l<.12)ao+=std::max(0.,dot(s,n)/l-.12);}
      ao=std::max(.25,1-1.7*ao/16);double d=std::max(0.,dot(n,L)),l=d>0?lit(p,n):0;double sp=isF[q]?0:.06*std::pow(std::max(0.,dot(n,unit(L-r))),24.)*l;
      double fill=std::max(0.,dot(n,unit(rt+up*.3-fw*.6)));double amb=(.30+.12*n.z+.10*fill)*ao;c={b.x*(amb+.80*d*l)+sp,b.y*(amb*1.02+.78*d*l)+sp,b.z*(amb*1.10+.72*d*l)+sp};
      if(isF[q]){double far_=std::min(1.,std::max(0.,(z-5)/12));c=c*(1-far_)+sky*far_;}}
    col[3*q]=(float)c.x;col[3*q+1]=(float)c.y;col[3*q+2]=(float)c.z;}
  if(pa.marks){auto R=findCrossings(P,T);for(auto&p:R.hits){V3 s=proj(p);if(s.z<.05)continue;double rr=4.0*S;for(int y=(int)(s.y-rr);y<=s.y+rr;y++)for(int x=(int)(s.x-rr);x<=s.x+rr;x++){if(x<0||y<0||x>=w||y>=h||(x-s.x)*(x-s.x)+(y-s.y)*(y-s.y)>rr*rr)continue;int q=y*w+x;double a=s.z<cam.z[q]+.02?.95:.12;float k[3]={1.f,.05f,.05f};for(int i=0;i<3;i++)col[3*q+i]=float(col[3*q+i]*(1-a)+k[i]*a);}}
    fprintf(stderr,"frame %lld panel %d crossings %zu unsure %d\n",(long long)f,ox/W,R.hits.size(),R.unsure);}
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)for(int i=0;i<3;i++){double s=0;for(int a=0;a<S;a++)for(int b=0;b<S;b++)s+=std::min(1.f,std::max(0.f,col[3*((y*S+a)*w+x*S+b)+i]));out[3*(size_t(y)*fullW+ox+x)+i]=(unsigned char)(255*std::pow(s/(S*S),1/1.25)+.5);}
}
int main(int ac,char**av){if(ac<2)die("film job.txt");std::ifstream in(av[1]);string ln;int W=1280,H=720,F=1;vector<Panel> pn;
  while(std::getline(in,ln)){std::istringstream s(ln);string k;if(!(s>>k))continue;if(k=="size")s>>W>>H>>F;else if(k=="panel")pn.emplace_back();else if(pn.empty())die("panel first");
    else if(k=="cam"){auto&p=pn.back();s>>p.eye.x>>p.eye.y>>p.eye.z>>p.at.x>>p.at.y>>p.at.z>>p.fov;}else if(k=="marks")s>>pn.back().marks;else if(k=="floor")s>>pn.back().floorZ;
    else if(k=="mesh"){Mesh m;string f;s>>f>>m.pts>>m.front.x>>m.front.y>>m.front.z>>m.back.x>>m.back.y>>m.back.z>>m.grid;if(m.pts=="-")m.pts="";loadMesh(m,f);if(!m.pts.empty())openPoints(m);pn.back().m.push_back(m);}else die("unknown word "+k);}
  if(pn.empty())die("no panel");_setmode(_fileno(stdout),_O_BINARY);
  std::atomic<int> next{0};int turn=0;std::mutex mu;std::condition_variable cv;vector<std::thread> th;int n=std::max(1u,std::thread::hardware_concurrency());
  for(int i=0;i<n;i++)th.emplace_back([&]{for(;;){int f=next++;if(f>=F)return;vector<unsigned char> o(size_t(W)*H*3);int pw=W/(int)pn.size();for(size_t k=0;k<pn.size();k++)drawPanel(pn[k],f,pw,H,o,int(k)*pw,W);
    std::unique_lock<std::mutex> l(mu);cv.wait(l,[&]{return turn==f;});if(fwrite(o.data(),1,o.size(),stdout)!=o.size())die("nobody takes the pictures");turn++;cv.notify_all();}});
  for(auto&t:th)t.join();return 0;}
