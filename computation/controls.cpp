// Exhaustive literal checks on all labeled graphs through order seven.
#define TEST_ONLY
#include "check.cpp"
#include "twins.hpp"
#include "sanity.hpp"
#include <numeric>
#include <random>
static void exhaustive(int n){
 vector<pair<int,int>> edges;
 Word symbol[8][8]{};
 for(int a=0;a<n;a++)for(int b=a+1;b<n;b++){
  symbol[a][b]=symbol[b][a]=1u<<edges.size();edges.emplace_back(a,b);
 }
 size_t length=1u<<edges.size();
 // bit 0 for existence anywhere, bit 1 for existence using the last vertex
 vector<unsigned char> truth(length);
 for(Word set=1;set<flag(n);set++){
  vector<int> vertices;
  for(int i=0;i<n;i++)if(set&flag(i))vertices.push_back(i);
  if(vertices.size()<5)continue;
  vector<Word> cycles;
  do{
   if(vertices[1]>vertices.back())continue;
   Word c=symbol[vertices.back()][vertices.front()];
   for(size_t i=1;i<vertices.size();i++)c|=symbol[vertices[i-1]][vertices[i]];
   for(Word d:cycles)if(!(c&d))truth[c|d]|=(set&flag(n-1))?3:1;
   cycles.push_back(c);
  }while(next_permutation(vertices.begin()+1,vertices.end()));
 }
 for(size_t step=1;step<length;step*=2)
  for(size_t a=0;a<length;a+=2*step)for(size_t j=0;j<step;j++)truth[a+step+j]|=truth[a+j];
 size_t any=0,through=0;
 for(Word z=0;z<length;z++){
  Graph graph{};
  for(size_t i=0;i<edges.size();i++)if(z&(1u<<i)){
   auto [a,b]=edges[i];graph[a]|=flag(b);graph[b]|=flag(a);
  }
  bool answer=PairTest{graph}.any(n);
  bool last=PairTest{graph}.any(n,true);
  require(answer==bool(truth[z]&1),"literal comparison");
  require(last==bool(truth[z]&2),"rooted comparison");
  Finder test{graph};bool found=test.run(n,n-1);
  if(found)validate(graph,n,test.ans);
  require(last==found,"search comparison");
  any+=answer;through+=last;
 }
 cout<<"order "<<n<<" graphs "<<length<<" pairs "<<any<<" through last "<<through<<endl;
}
template<class F> void mustFail(F f){
 try{f();}catch(const runtime_error&){return;}throw runtime_error("corrupt fixture accepted");
}
int main(){
 for(int n=1;n<=7;n++)exhaustive(n);
 Graph g{};
 for(int base:{0,5}){
  for(int v=base;v<base+5;v++)for(int w=v+1;w<base+5;w++)flip(g,v,w);
  flip(g,base,base+1);flip(g,base,10);flip(g,base+1,10);
 }
 for(int i=0;i<11;i++)require(pop(g[i])==4,"counterexample degree");
 require(!PairTest{g}.any(11),"articulation");
 for(int i=0;i<11;i++)require(!Finder{g}.run(11,i),"articulation finder");
 cout<<"PASS connected 4-regular graph without twins"<<endl;
 // The two alternative cycle validators reject a damaged witness.
 Graph h{},a{},b{};
 for(int i=0;i<5;i++){flip(a,i,(i+1)%5);flip(b,i,(i+2)%5);}
 for(int i=0;i<5;i++)h[i]=a[i]|b[i];
 certify(h,31,a,b);mustFail([&]{certify(h,31,a,a);});
 flip(b,0,2);mustFail([&]{certify(h,31,a,b);});
 Finder t{h};require(t.run(5,4),"K5");validate(h,5,t.ans);
 t.ans.a[0]=t.ans.a[1];mustFail([&]{validate(h,5,t.ans);});
 mustFail([]{decode("D~~",5);});mustFail([]{decode("D?",5);});
 mustFail([]{decode("D ?",5);});mustFail([]{decode("C??",5);});
 cout<<"PASS malformed inputs and invalid cycles"<<endl;
 mt19937 rnd(585);
 for(int n=8;n<=17;n++){
  vector<int> p(n);iota(p.begin(),p.end(),0);
  for(int run=0;run<250;run++){
   shuffle(p.begin(),p.end(),rnd);
   Graph x{},y{};
   for(int i=0;i<n;i++)for(int j=0;j<i;j++)if(rnd()%n<unsigned(3+run%5)){
    flip(x,i,j);flip(y,p[i],p[j]);
   }
   Colors c;paint(x,n,c);
   require(equivalent(x,y,n,c),"permutation");
   bool ans=PairTest{x}.any(n);
   require(ans==PairTest{y}.any(n),"relabel");
   bool via=PairTest{x}.any(n,true);
   Finder f{x};bool search=f.run(n,n-1);
   require(search==via,"different finders");
   if(search)validate(x,n,f.ans);
  }
 }
 cout<<"PASS 2500 relabelings and rooted checks"<<endl;
 return 0;
}
