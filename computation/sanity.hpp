#pragma once
#include <stdexcept>
// Separate literal witness validator, with no degree or recursion assumptions.
template<class Matrix,class Answer> void validate(const Matrix &adj,int n,const Answer &p){
 if(p.k<5||p.k>n)throw std::runtime_error("length");
 unsigned vertices[2]{},taken[18]{};
 for(int j=0;j<2;j++){
  const int *c=j?p.b:p.a;
  for(int i=0;i<p.k;i++){
   int u=c[i],v=c[(i+1)%p.k];
   if(u<0||u>=n||v<0||v>=n||u==v||(vertices[j]>>u&1)||
      !(adj[u]>>v&1)||!(adj[v]>>u&1)||(taken[u]>>v&1))throw std::runtime_error("cycle");
   vertices[j]|=1u<<u;taken[u]|=1u<<v;taken[v]|=1u<<u;
  }
 }
 if(vertices[0]!=vertices[1])throw std::runtime_error("sets");
}
