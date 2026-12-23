// g++ -std=c++17 -O3 -march=native -fopenmp ladder.cpp -o ladder
#include "twins.hpp"
#include "sanity.hpp"
#include <vector>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <fstream>
#include <string>
#include <omp.h>
using namespace std;
using U=uint64_t;
using Packed=__uint128_t;
int cut[]={0,0,1,2,4,6,8,11,14,18,22,26,31,36,41,47,53,59};
bool retain(int n,int m,int delta,int fours,int deficit){
 if(m<cut[n])return false;
 switch(n){
 case 9: if(m==18)return delta>=3; break;
 case 10: if(m==22)return delta>=3; break;
 case 11: if(m==26)return delta>=4; break;
 case 12: if(m==31)return delta>=4&&fours<=5&&deficit<=14; break;
 case 13:
  if(m==36)return delta>=4&&fours<=5&&deficit<=10;
  if(m==37)return delta>=4&&deficit<=14;
  break;
 case 14:
  if(m==41)return delta>=5&&deficit<=6;
  if(m==42)return delta>=4&&deficit<=10;
  break;
 case 15: if(m==47)return delta>=5&&deficit<=6; break;
 }
 return true;
}
Packed pack(const G&g,int n){
 Packed z=0;
 for(int i=n-1;i>0;--i)z=(z<<i)|(g[i]&(bit(i)-1));
 return z;
}
G unpack(Packed z,int n){
 G g{};
 for(int i=1;i<n;i++){
  unsigned row=z&(bit(i)-1);z>>=i;g[i]=row;
  for(;row;row&=row-1)g[first(row)]|=bit(i);
 }
 return g;
}
string g6(const G&g,int n){
 string s(1,char(n+63));int k=0,v=0;
 for(int j=1;j<n;j++)for(int i=0;i<j;i++){
  v=2*v+((g[j]>>i)&1);
  if(++k==6){s+=char(63+v);k=v=0;}
 }
 if(k)s+=char(63+(v<<(6-k)));
 return s;
}
G read6(string s,int n){
 if(s.size()!=size_t(1+(n*(n-1)/2+5)/6)||s[0]!=n+63)throw runtime_error("header");
 G g{};int k=0;
 for(int j=1;j<n;j++)for(int i=0;i<j;i++,k++)if(((s[1+k/6]-63)>>(5-k%6))&1)flip(g,i,j);
 if(g6(g,n)!=s)throw runtime_error("encoding");return g;
}
inline U scramble(U a){
 a^=a>>29;a*=0x9e3779b97f4a7c15ULL;return a^(a>>32);
}
U invariant(const G&g,int n,U *c){
 U tmp[18];
 for(int i=0;i<n;i++)c[i]=scramble(pop(g[i])+1);
 for(int j=0;j<3;j++){
  for(int i=0;i<n;i++){
   U x=17*c[i];for(unsigned t=g[i];t;t&=t-1)x+=c[first(t)];
   tmp[i]=scramble(x);
  }
  copy(tmp,tmp+n,c);
 }
 U h=0;for(int i=0;i<n;i++)h+=c[i];return scramble(h);
}
bool iso(const G&a,const G&b,int n,const U *ca){
 U cb[18];invariant(b,n,cb);
 unsigned cand[18]{};
 for(int i=0;i<n;i++)for(int j=0;j<n;j++)if(ca[i]==cb[j])cand[i]|=bit(j);
 int map[18];
 auto solve=[&](auto&&self,unsigned rem,unsigned avail)->bool{
  if(!rem)return true;
  int u=first(rem);
  for(unsigned t=rem;t;t&=t-1)if(pop(cand[first(t)]&avail)<pop(cand[u]&avail))u=first(t);
  for(unsigned t=cand[u]&avail;t;t&=t-1){
   int v=first(t);bool ok=true;
   for(unsigned z=(bit(n)-1)^rem;z;z&=z-1){
    int i=first(z);if(((a[u]>>i)^(b[v]>>map[i]))&1){ok=false;break;}
   }
   if(ok){map[u]=v;if(self(self,rem^bit(u),avail^bit(v)))return true;}
  }
  return false;
 };
 if(!solve(solve,bit(n)-1,bit(n)-1))return false;
 unsigned seen=0;
 for(int i=0;i<n;i++){
  unsigned row=0;for(unsigned t=a[i];t;t&=t-1)row|=bit(map[first(t)]);
  if(row!=b[map[i]]||(seen&bit(map[i])))throw runtime_error("map");
  seen|=bit(map[i]);
 }
 return true;
}
struct Table{
 struct Entry{Packed g;U hash;int next;};
 vector<Entry> rows;
 vector<int> heads=vector<int>(32,-1);
 bool insert(const G&g,int n){
  U c[18],h=invariant(g,n,c);
  if(heads.size()==rows.size()){
   heads.assign(heads.size()*2,-1);
   for(int i=0;i<int(rows.size());++i){
    auto &e=rows[i];auto &p=heads[e.hash%heads.size()];e.next=p;p=i;
   }
  }
  auto &p=heads[h%heads.size()];
  for(int i=p;i!=-1;i=rows[i].next)if(h==rows[i].hash&&iso(g,unpack(rows[i].g,n),n,c))return false;
  Packed z=pack(g,n);if(unpack(z,n)!=g)throw runtime_error("round trip");
  rows.push_back({z,h,p});p=int(rows.size())-1;return true;
 }
};
constexpr int B=128;
struct Stats{U generated=0,tested=0,twins=0,unique=0;};
struct Worker{
 vector<Packed> bucket[B]; Stats stat[137]{};
 void extend(G g,int n){
  int v=n-1,deg[18],m=0,delta=n,def=0,four=0;
  unsigned by[18]{},small=0;
  for(int i=0;i<v;i++){
   int d=deg[i]=pop(g[i]);m+=d;delta=min(delta,d);by[d]|=bit(i);def+=max(0,6-d);four+=d==4;
   if(d<6)small|=bit(i);
  }
  m/=2;
  for(int k=max(0,cut[n]-m);k<=min(v,delta+1);k++){
   unsigned must=k==delta+1?by[delta]:0;
   int extra=k-pop(must);if(extra<0)continue;
   unsigned base=(bit(v)-1)^must;
   auto generate=[&](auto&&self,unsigned choices,int r,unsigned mask)->void{
    if(r){
     while(pop(choices)>=r){unsigned b=low(choices);choices-=b;self(self,choices,r-1,mask|b);}
     return;
    }
    int f=four+int(k==4)+pop(by[3]&mask)-pop(by[4]&mask);
    int shortage=def+max(0,6-k)-pop(small&mask);
    if(!retain(n,m+k,k,f,shortage))return;
    Stats &s=stat[m+k];++s.generated;
    // Among minimum vertices require maximal sum of neighbor degrees.
    unsigned ties=(by[k]&~mask)|(k?by[k-1]&mask:0u);
    if(ties){
     int sum=k;for(unsigned t=mask;t;t&=t-1)sum+=deg[first(t)];
     for(unsigned t=ties;t;t&=t-1){
      int u=first(t),other=pop(g[u]&mask)+k*((mask>>u)&1);
      for(unsigned z=g[u];z;z&=z-1)other+=deg[first(z)];
      if(other>sum)return;
     }
    }
    ++s.tested;
    for(unsigned t=mask;t;t&=t-1)flip(g,v,first(t));
    Finder finder{g};
    if(finder.run(n,v)){validate(g,n,finder.ans);++s.twins;}
    else{
     U c[18];U h=invariant(g,n,c);
     bucket[h>>(64-7)].push_back(pack(g,n));
    }
    for(unsigned t=mask;t;t&=t-1)flip(g,v,first(t));
   };
   generate(generate,base,extra,must);
  }
 }
};
string filename(int n){return "L"+to_string(n)+".g6";}
int main(int argc,char**argv){
 int start=argc>1?atoi(argv[1]):2,end=argc>2?atoi(argv[2]):16;
 if(start<2||end>16||start>end)return 2;
 if(start==2){ofstream f(filename(1));f<<"@\n";}
 vector<Packed> prev;
 {ifstream in(filename(start-1));string s;while(getline(in,s))prev.push_back(pack(read6(s,start-1),start-1));if(!in.eof()||prev.empty())throw runtime_error("input");}
 int threads=omp_get_max_threads();
 for(int n=start;n<=end;n++){
  double t0=omp_get_wtime();vector<Worker> w(threads);
  vector<Table> tables(B);
  size_t batch=200000;
  for(size_t a=0;a<prev.size();a+=batch){
   size_t b=min(prev.size(),a+batch);
   #pragma omp parallel for schedule(dynamic,32)
   for(size_t j=a;j<b;j++)w[omp_get_thread_num()].extend(unpack(prev[j],n-1),n);
   #pragma omp parallel for schedule(dynamic,1)
   for(int i=0;i<B;i++){
    for(auto &r:w){
     for(auto z:r.bucket[i])tables[i].insert(unpack(z,n),n);
     r.bucket[i].clear();
    }
   }
   if(prev.size()>batch)cerr<<"n="<<n<<" "<<b<<"/"<<prev.size()<<" t="<<omp_get_wtime()-t0<<endl;
  }
  Stats totals[137]{};
  for(auto&r:w)for(int m=0;m<=136;m++){
   auto &s=totals[m],&z=r.stat[m];s.generated+=z.generated;s.tested+=z.tested;s.twins+=z.twins;
  }
  prev.clear();
  ofstream out(filename(n));out.exceptions(ios::failbit|ios::badbit);
  for(auto &tab:tables){
   vector<Packed> keep;
   for(auto &e:tab.rows)keep.push_back(e.g);
   sort(keep.begin(),keep.end());
   for(auto z:keep){
    prev.push_back(z);auto g=unpack(z,n);int sum=0;for(auto e:g)sum+=pop(e);
    ++totals[sum/2].unique;out<<g6(g,n)<<'\n';
   }
  }
  out.close();
  for(int m=0;m<=136;m++){
   auto &s=totals[m];if(s.generated)cout<<n<<" "<<m<<" "<<s.generated<<" "<<s.tested<<" "<<s.twins<<" "<<s.tested-s.twins<<" "<<s.unique<<endl;
  }
  cerr<<"L"<<n<<" classes "<<prev.size()<<" seconds "<<omp_get_wtime()-t0<<endl;
 }
}
