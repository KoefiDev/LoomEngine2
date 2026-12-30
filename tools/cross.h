// Finds where triangles pass through each other. Plain doubles; results nearer to zero than the
// rounding error count as "unsure" and are kept apart from "crossed".
#pragma once
#include <vector>
#include <cmath>
#include <unordered_map>
#include <algorithm>
#include <cstdint>
struct V3{double x=0,y=0,z=0;};
inline V3 operator+(V3 a,V3 b){return{a.x+b.x,a.y+b.y,a.z+b.z};}
inline V3 operator-(V3 a,V3 b){return{a.x-b.x,a.y-b.y,a.z-b.z};}
inline V3 operator*(V3 a,double s){return{a.x*s,a.y*s,a.z*s};}
inline double dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V3 cross(V3 a,V3 b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline V3 unit(V3 a){double l=std::sqrt(dot(a,a));return l>0?a*(1/l):V3{0,0,1};}
struct Tri{int a,b,c;};

// 1 crossed, 0 not, -1 unsure
inline int edgeHitsTri(V3 p,V3 q,V3 a,V3 b,V3 c,V3&hit){
  auto vol=[](V3 a,V3 b,V3 c,V3 d,double&err){V3 u=a-d,v=b-d,w=c-d;double r=dot(u,cross(v,w));
    double m=(std::fabs(u.x)+std::fabs(u.y)+std::fabs(u.z))*(std::fabs(v.x)+std::fabs(v.y)+std::fabs(v.z))*(std::fabs(w.x)+std::fabs(w.y)+std::fabs(w.z));
    err=m*2e-15;return r;};
  double e1,e2,e3,e4,e5;double sp=vol(a,b,c,p,e1),sq=vol(a,b,c,q,e2);
  if((sp>e1&&sq>e2)||(sp<-e1&&sq<-e2))return 0;
  double s1=vol(p,q,a,b,e3),s2=vol(p,q,b,c,e4),s3=vol(p,q,c,a,e5);
  bool pos=s1>e3||s2>e4||s3>e5,neg=s1<-e3||s2<-e4||s3<-e5;
  if(pos&&neg)return 0;
  // flat beside each other (neighbours in an even sheet): apart if a line in the plane separates them
  V3 n=cross(b-a,c-a),ax[4]={cross(n,b-a),cross(n,c-b),cross(n,a-c),cross(n,q-p)};
  for(V3 k:ax){double x=dot(p-a,k),y=dot(q-a,k),u=dot(b-a,k),v=dot(c-a,k),m=1e-9*(std::fabs(x)+std::fabs(y)+std::fabs(u)+std::fabs(v));
    if(std::min(x,y)>std::max({0.,u,v})+m||std::max(x,y)<std::min({0.,u,v})-m)return 0;}
  if(std::fabs(sp)<=e1||std::fabs(sq)<=e2||std::fabs(s1)<=e3||std::fabs(s2)<=e4||std::fabs(s3)<=e5)return -1;
  hit=p+(q-p)*(sp/(sp-sq));return 1;
}

struct CrossResult{std::vector<V3> hits;int unsure=0;};
// All edges against all triangles that share no corner with them.
inline CrossResult findCrossings(const std::vector<V3>&P,const std::vector<Tri>&T){
  CrossResult R;if(T.empty())return R;
  struct E{int a,b;};std::vector<E> edges;std::vector<uint64_t> keys;
  for(auto&t:T){int v[3]={t.a,t.b,t.c};for(int i=0;i<3;i++){uint64_t a=v[i],b=v[(i+1)%3];if(a>b)std::swap(a,b);keys.push_back(a<<32|b);}}
  std::sort(keys.begin(),keys.end());keys.erase(std::unique(keys.begin(),keys.end()),keys.end());
  double len=0;for(auto k:keys){E e{int(k>>32),int(k&0xffffffff)};edges.push_back(e);V3 d=P[e.a]-P[e.b];len+=std::sqrt(dot(d,d));}
  double cell=1.5*len/edges.size();if(!(cell>0))return R;
  auto ci=[&](double x){return(int64_t)std::floor(x/cell);};
  auto key=[](int64_t x,int64_t y,int64_t z){return uint64_t(x&0x1fffff)<<42|uint64_t(y&0x1fffff)<<21|uint64_t(z&0x1fffff);};
  std::unordered_map<uint64_t,std::vector<int>> grid;grid.reserve(T.size()*4);
  auto range=[&](V3 lo,V3 hi,auto f){for(auto x=ci(lo.x);x<=ci(hi.x);x++)for(auto y=ci(lo.y);y<=ci(hi.y);y++)for(auto z=ci(lo.z);z<=ci(hi.z);z++)f(key(x,y,z));};
  auto mn=[](V3 a,V3 b){return V3{std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};};
  auto mx=[](V3 a,V3 b){return V3{std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};};
  std::vector<V3> lo(T.size()),hi(T.size());
  for(size_t i=0;i<T.size();i++){V3 a=P[T[i].a],b=P[T[i].b],c=P[T[i].c];lo[i]=mn(a,mn(b,c));hi[i]=mx(a,mx(b,c));range(lo[i],hi[i],[&](uint64_t k){grid[k].push_back((int)i);});}
  std::vector<int> seen(T.size(),-1);
  for(size_t e=0;e<edges.size();e++){V3 p=P[edges[e].a],q=P[edges[e].b],l=mn(p,q),h=mx(p,q);
    range(l,h,[&](uint64_t k){auto it=grid.find(k);if(it==grid.end())return;
      for(int i:it->second){if(seen[i]==(int)e)continue;seen[i]=(int)e;auto&t=T[i];
        if(lo[i].x>h.x||hi[i].x<l.x||lo[i].y>h.y||hi[i].y<l.y||lo[i].z>h.z||hi[i].z<l.z)continue;
        int A=edges[e].a,B=edges[e].b;if(A==t.a||A==t.b||A==t.c||B==t.a||B==t.b||B==t.c)continue;
        V3 hit;int r=edgeHitsTri(p,q,P[t.a],P[t.b],P[t.c],hit);if(r==1)R.hits.push_back(hit);else if(r<0)R.unsure++;}});}
  return R;
}
