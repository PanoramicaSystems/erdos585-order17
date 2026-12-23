// Independent verifier. No search headers or libraries.
// g++ -O3 -std=c++17 -march=native -fopenmp check.cpp -o check
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <omp.h>
using namespace std;
using Word=unsigned;
using Count=uint64_t;
using Graph=array<Word,18>;
static void require(bool b,const char *msg){if(!b)throw runtime_error(msg);}
static int sizeOf(Word w){return __builtin_popcount(w);}
static int idx(Word w){return __builtin_ctz(w);}
static Word flag(int i){return 1u<<i;}
#define EACH(i,set) for(Word loop_##i=(set),i;loop_##i && ((i=idx(loop_##i)),true);loop_##i&=loop_##i-1)
static Graph decode(const string &s,int n){
 require(s.size()==1+(n*(n-1)+11)/12 && s.front()==n+63,"incorrect row length or order");
 Graph G{};
 int u=0,v=1;
 for(size_t j=1;j<s.size();j++){
  int b=s[j]-63;require(0<=b&&b<64,"invalid character");
  for(int q=32;q;q>>=1){
   if(b&q){
    require(v<n,"nonzero padding");
    G[u]|=flag(v);G[v]|=flag(u);
   }
   if(++u==v){u=0;v++;}
  }
 }
 return G;
}
// Check the actual two colored edge sets: both 2-regular and connected
// on the same nonempty support, in the input graph, with empty intersection.
static void certify(const Graph&g,Word support,const Graph &red,const Graph &blue){
 require(sizeOf(support)>=5,"small");
 EACH(i,support){
  require(!(red[i]&blue[i]) && !((red[i]|blue[i])&~g[i]),"invalid edge");
 }
 for(const Graph *c:{&red,&blue}){
  EACH(i,support){
   require(sizeOf((*c)[i])==2&&!((*c)[i]&~support),"degree or support");
   EACH(j,(*c)[i])require(((*c)[j]&flag(i))!=0,"asymmetry");
  }
  Word reached=flag(idx(support)),front=reached;
  while(front){
   int i=idx(front);front-=flag(i);
   front|=(*c)[i]&~reached;reached|=front;
  }
  require(reached==support,"disconnected");
 }
}
// Complement method. Choose a support, then delete the excess edges,
// then color a spanning cycle red. Only certified pairs can reject.
struct PairTest{
 const Graph &input;
 Graph H{},red{};
 Word support=0;
 bool color(int start,int here,Word remaining){
  Word options=H[here]&(remaining?remaining:flag(start));
  EACH(j,options){
   red[here]|=flag(j);red[j]|=flag(here);
   bool yes=false;
   if(remaining)yes=color(start,j,remaining-flag(j));
   else{
    Graph blue{};
    EACH(i,support)blue[i]=H[i]^red[i];
    int a=start,b=idx(blue[start]),length=1;
    while(b!=start){
     int t=idx(blue[b]^flag(a));a=b;b=t;length++;
    }
    if(length==sizeOf(support)){certify(input,support,red,blue);yes=true;}
   }
   red[here]-=flag(j);red[j]-=flag(here);
   if(yes)return true;
  }
  return false;
 }
 bool remove(int i,Word possible,int k,Word high){
  while(sizeOf(possible)>=k){
   int j=idx(possible);possible-=flag(j);
   H[i]-=flag(j);H[j]-=flag(i);
   Word rest=sizeOf(H[j])==4?high-flag(j):high;
   bool yes=(k==1)?reduce(rest):remove(i,possible,k-1,rest);
   H[i]+=flag(j);H[j]+=flag(i);
   if(yes)return true;
  }
  return false;
 }
 bool reduce(Word high){
  if(!high){int s=idx(support);return color(s,s,support-flag(s));}
  int minWays=100000,pivot=-1,k=0;
  EACH(i,high){
   int excess=sizeOf(H[i])-4,room=sizeOf(H[i]&high);
   if(excess>room)return false;
   int ways=1;
   for(int j=0;j<excess;++j)ways=ways*(room-j)/(j+1);
   if(ways<minWays){pivot=i;k=excess;minWays=ways;}
  }
  return remove(pivot,H[pivot]&high,k,high-flag(pivot));
 }
 bool supports(Word allowed,Word must){
  // Peel low degrees and close the forced set at degree four.
  Word todo=allowed;
  while(todo){
   int i=idx(todo);todo-=flag(i);
   Word nbr=input[i]&allowed;
   if(sizeOf(nbr)<4){
    if(must&flag(i))return false;
    allowed-=flag(i);todo|=nbr;
   }else if(sizeOf(nbr)==4&&(must&flag(i))){
    todo|=nbr&~must;must|=nbr;
   }
  }
  if(!allowed)return false;
  if(allowed!=must){
   Word optional=allowed^must;
   int v=idx(optional);
   EACH(i,optional)if(sizeOf(input[i]&allowed)>sizeOf(input[v]&allowed))v=i;
   return supports(allowed-flag(v),must)||supports(allowed,must|flag(v));
  }
  support=allowed;Word high=0;
  EACH(i,support){H[i]=input[i]&support;if(sizeOf(H[i])>4)high|=flag(i);}
  return reduce(high);
 }
 bool any(int n,bool throughLast=false){
  return supports(flag(n)-1,throughLast?flag(n-1):0);
 }
};
// Index only accelerates lookup. A match is accepted only after comparing
// every row under a bijection. All arithmetic on fingerprints is unsigned.
using Colors=array<Count,18>;
static Count paint(const Graph &a,int n,Colors &colors){
 constexpr Count p[]={11,13,17,19,23,29,31,37,41,43,47,53,59,61,67,71,73,79};
 for(int i=0;i<n;i++)colors[i]=p[sizeOf(a[i])];
 for(int r=0;r<3;r++){
  Colors tmp;
  for(int i=0;i<n;i++){
   Count product=1;
   EACH(j,a[i])product*=colors[j];
   Count x=product+colors[i]*0xb492b66fbe98f273ULL;
   x=(x^(x>>33))*0xff51afd7ed558ccdULL;
   tmp[i]=(x^(x>>27))|1;
  }
  copy_n(tmp.begin(),n,colors.begin());
 }
 Count h=1;for(int i=0;i<n;i++)h*=colors[i];
 return h^(h>>29);
}
static bool equivalent(const Graph &x,const Graph &y,int n,const Colors &cx){
 Colors cy;paint(y,n,cy);
 Graph domains{};
 for(int i=0;i<n;i++){
  for(int j=0;j<n;j++)if(cx[i]==cy[j])domains[i]|=flag(j);
  if(!domains[i])return false;
 }
 int image[18];
 auto assign=[&](auto &&self,Word pending,const Graph &D)->bool{
  if(!pending)return true;
  int i=idx(pending);
  EACH(j,pending)if(sizeOf(D[j])<sizeOf(D[i]))i=j;
  if(!D[i])return false;
  pending-=flag(i);
  EACH(t,D[i]){
   image[i]=t;Graph next=D;
   EACH(j,pending)next[j]&=(x[i]&flag(j))?y[t]:(~y[t]&~flag(t));
   if(self(self,pending,next))return true;
  }
  return false;
 };
 if(!assign(assign,flag(n)-1,domains))return false;
 Word used=0;
 for(int i=0;i<n;i++){
  require(image[i]>=0&&image[i]<n&&!(used&flag(image[i])),"bijection");
  used|=flag(image[i]);
  Word row=0;EACH(j,x[i])row|=flag(image[j]);
  require(y[image[i]]==row,"edge comparison");
 }
 return true;
}
struct Record { Graph g; Count hash; int next; int matched; };
struct Catalogue {
 int n;
 vector<Record> list;
 vector<int> buckets;
 int find(const Graph &g) const{
  Colors c;Count h=paint(g,n,c);
  for(int i=buckets[h%buckets.size()];i>=0;i=list[i].next)
   if(h==list[i].hash && equivalent(g,list[i].g,n,c))return i;
  return -1;
 }
 void build(int order,const string& path,bool verify){
  n=order;
  ifstream f(path,ios::binary|ios::ate);require(bool(f),"missing catalogue");
  size_t bytes=f.tellg(),width=2+(n*(n-1)+11)/12;
  require(bytes%width==0&&bytes/width<100000000,"file size");
  int count=int(bytes/width);
  f.seekg(0);
  list.resize(count);buckets.assign(1+count*2,-1);
  string s;
  for(int i=0;i<count;i++){
   require(bool(getline(f,s)),"short input");list[i].g=decode(s,n);list[i].matched=0;
  }
  require(f.peek()==EOF&&f.eof(),"long input");
  #pragma omp parallel for schedule(dynamic,256)
  for(int i=0;i<count;i++){
   auto &r=list[i];
   Colors c;r.hash=paint(r.g,n,c);
   if(verify&&PairTest{r.g}.any(n))throw runtime_error("bad catalogue member");
  }
  for(int i=0;i<count;i++){
   auto &r=list[i];auto &b=buckets[r.hash%buckets.size()];r.next=b;b=i;
  }
  #pragma omp parallel for schedule(dynamic,256)
  for(int i=0;i<count;i++){
   auto &r=list[i];
   for(int j=r.next;j>=0;j=list[j].next)if(r.hash==list[j].hash){
    Colors c;paint(r.g,n,c);
    if(equivalent(r.g,list[j].g,n,c))throw runtime_error("duplicate class");
   }
  }
 }
};
// Separate implementation of the predicate on the whole degree sequence.
constexpr int threshold[]={0,0,1,2,4,6,8,11,14,18,22,26,31,36,41,47,53};
static bool eligible(int n,int edges,int minimum,int d4,int d5){
 if(edges<threshold[n])return false;
 if(n==9&&edges==18)return minimum>=3;
 if(n==10&&edges==22)return minimum>=3;
 if(n==11&&edges==26)return minimum>=4;
 if(n==12&&edges==31)return minimum>=4&&d4<=5&&2*d4+d5<=14;
 if(n==13&&edges==36)return minimum>=4&&d4<=5&&2*d4+d5<=10;
 if(n==13&&edges==37)return minimum>=4&&2*d4+d5<=14;
 if(n==14&&edges==41)return minimum>=5&&d5<=6;
 if(n==14&&edges==42)return minimum>=4&&2*d4+d5<=10;
 if(n==15&&edges==47)return minimum>=5&&d5<=6;
 return true;
}
static int summary(const Graph&g,int n){
 int twice=0,least=n,d4=0,d5=0;
 for(int i=0;i<n;i++){
  int d=sizeOf(g[i]);twice+=d;least=min(least,d);d4+=d==4;d5+=d==5;
 }
 require(eligible(n,twice/2,least,d4,d5),"ineligible member");
 return twice/2;
}
struct Counts { Count cover[137]{},pairs[137]{}; };
static vector<Word> choices[18][18];
static void checkParent(const Graph &parent,Catalogue &target,Counts &stats){
 int n=target.n,v=n-1;
 int edges=summary(parent,v);
 int deg[18],least=n;
 for(int i=0;i<v;i++){deg[i]=sizeOf(parent[i]);least=min(least,deg[i]);}
 for(int k=max(0,threshold[n]-edges);k<=min(v,least+1);k++){
  Word required=0;
  for(int i=0;i<v;i++)if(deg[i]<k)required|=flag(i);
  if(sizeOf(required)>k)continue;
  for(Word t:choices[v][k]){
   if((t&required)!=required)continue;
   int d4=k==4,d5=k==5;
   for(int i=0;i<v;i++){
    int d=deg[i]+int((t>>i)&1);d4+=(d==4);d5+=(d==5);
   }
   int m=edges+k;
   if(!eligible(n,m,k,d4,d5))continue;
   Graph graph=parent;graph[v]=t;
   EACH(i,t)graph[i]|=flag(v);
   int j=target.find(graph);
   if(j>=0){
    #pragma omp atomic write
    target.list[j].matched=1;
    stats.cover[m]++;
   }else{
    if(!PairTest{graph}.any(n,true)){
     #pragma omp critical
     {cerr<<"Uncovered order "<<n<<" size "<<m<<" rows";for(int i=0;i<n;i++)cerr<<" "<<graph[i];cerr<<endl;}
     throw runtime_error("uncovered extension");
    }
    stats.pairs[m]++;
   }
  }
 }
}
static string file(int n){return "L"+to_string(n)+".g6";}
static void verifyLevel(int n,bool verify){
 double t=omp_get_wtime();
 Catalogue target;target.build(n,file(n),verify);
 Count members[137]{};
 for(const auto &r:target.list)++members[summary(r.g,n)];
 cerr<<"Checked L"<<n<<" rows "<<target.list.size()<<" seconds "<<omp_get_wtime()-t<<endl;
 ifstream f(file(n-1));require(bool(f),"missing parents");
 vector<Counts> work(omp_get_max_threads());
 string line;Count read=0;
 for(;;){
  vector<Graph> parents;
  parents.reserve(100000);
  while(parents.size()<100000&&getline(f,line))parents.push_back(decode(line,n-1));
  if(parents.empty())break;
  #pragma omp parallel for schedule(dynamic,64)
  for(size_t i=0;i<parents.size();i++)checkParent(parents[i],target,work[omp_get_thread_num()]);
  read+=parents.size();if(read%1000000==0)cerr<<"L"<<n<<" parents "<<read<<" seconds "<<omp_get_wtime()-t<<endl;
 }
 require(f.eof()&&read&&((n!=2)||read==1),"parent read");
 for(auto &r:target.list)require(r.matched==1,"extra row");
 for(int i=0;i<137;i++){
  Count a=0,b=0;
  for(auto&r:work){a+=r.cover[i];b+=r.pairs[i];}
  if(a+b)cout<<n<<" "<<i<<" "<<a+b<<" "<<b<<" "<<a<<" "<<members[i]<<endl;
 }
 cerr<<"PASS L"<<n<<" parents "<<read<<" seconds "<<omp_get_wtime()-t<<endl;
}
#ifndef TEST_ONLY
int main(int argc,char**argv){
 int start=argc>1?stoi(argv[1]):2,end=argc>2?stoi(argv[2]):16;
 require(2<=start&&start<=end&&end<=16,"range");
 for(int v=1;v<end;v++)for(Word x=0;x<flag(v);x++)choices[v][sizeOf(x)].push_back(x);
 for(int n=start;n<=end;n++)verifyLevel(n,true);
}
#endif
