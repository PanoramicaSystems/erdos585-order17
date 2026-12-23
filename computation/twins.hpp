// Twin-cycle finder. Only positive answers are used to discard graphs.
// G is a symmetric adjacency matrix, rows as bit masks.
#pragma once
#include <cstdint>
#include <array>
#include <cassert>
#include <algorithm>
using G=std::array<uint32_t,18>;
inline int pop(unsigned x){ return __builtin_popcount(x); }
inline int first(unsigned x){ return __builtin_ctz(x); }
inline unsigned bit(int v){ return 1u<<v; }
inline unsigned low(unsigned x){return x&-x;}
inline void flip(G &g,int v,int w){g[v]^=bit(w);g[w]^=bit(v);}
struct Cycles { int k; int a[18],b[18]; };
struct Finder {
 const G &g;
 G f{};
 Cycles ans{};
 bool split(int v,unsigned left){
  if(!left){
   int s=ans.a[0];
   if(!(f[v]&bit(s)))return false;
   flip(f,v,s);
   int u=s,prev=0,l=0;
   do {
    ans.b[l++]=u;
    int w=first(f[u]&~unsigned(prev));prev=bit(u);u=w;
   }while(u!=s);
   flip(f,v,s);
   return l==ans.k;
  }
  for(unsigned t=left&f[v];t;t&=t-1){
   int w=first(t);flip(f,v,w);
   ans.a[ans.k-pop(left)]=w;
   bool ok=split(w,left^bit(w));flip(f,v,w);if(ok)return true;
  }
  return false;
 }
 // Settle a vertex with k edges left to choose. x,y are the low
 // and high bits of each live vertex's assigned edge count.
 bool choose(int v,unsigned options,int k,unsigned live,unsigned x,unsigned y,unsigned used){
  while(pop(options)>=k){
   unsigned b=low(options);int w=first(b);options-=b;
   flip(f,v,w);
   unsigned next=live^(x&y&b),nx=x^b,ny=y^(x&b);
   bool ok=k==1?solve(next,nx,ny,used|b):choose(v,options,k-1,next,nx,ny,used|b);
   flip(f,v,w);
   if(ok)return true;
  }
  return false;
 }
 bool solve(unsigned live,unsigned x,unsigned y,unsigned used){
  unsigned req=x|y;
  if(!req){
   int start=first(used);ans.k=pop(used);ans.a[0]=start;
   return split(start,used^bit(start));
  }
  int best=1000,vertex=-1,need=0;
  for(unsigned t=req;t;t&=t-1){
   int u=first(t),d=pop(g[u]&live),r=4-((x>>u)&1)-2*((y>>u)&1);
   if(d<r)return false;
   int score=d==r?0:(r==1?d:(r==2?d*(d-1)/2:d*(d-1)*(d-2)/6));
   if(score<best){best=score;vertex=u;need=r;if(!score)break;}
  }
  return choose(vertex,g[vertex]&live,need,live^bit(vertex),x&~bit(vertex),y&~bit(vertex),used);
 }
 bool run(int n,int root){
  unsigned live=bit(n)-1;
  for(;;){
   unsigned old=live;
   for(unsigned t=old;t;t&=t-1)if(pop(g[first(t)]&live)<4)live^=low(t);
   if(!(live&bit(root)))return false;
   if(old==live)break;
  }
  return choose(root,g[root]&live,4,live^bit(root),0,0,bit(root));
 }
};
