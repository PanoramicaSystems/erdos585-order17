// Arithmetic audit of graph6 layers, independent of the search and verifier.
// g++ -std=c++17 -O3 census.cpp -o census
// Run with the directory of L1.g6 through L16.g6 as the sole argument.
#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <stdexcept>
#include <tuple>
#include <vector>
using namespace std;
using U=uint64_t;
int bound[]={0,0,1,2,4,6,8,11,14,18,22,26,31,36,41,47,53,59};
struct Gate{int low=0,fours=18,deficit=110;};
Gate gate(int n,int m){
    if((n==9&&m==18)||(n==10&&m==22))return {3};
    if(n==11&&m==26)return {4};
    if(n==12&&m==31)return {4,5,14};
    if(n==13&&m==36)return {4,5,10};
    if(n==13&&m==37)return {4,18,14};
    if(n==14&&m==41)return {5,18,6};
    if(n==14&&m==42)return {4,18,10};
    if(n==15&&m==47)return {5,18,6};
    return {};
}
void insist(bool ok){if(!ok)throw runtime_error("arithmetic or input inconsistency");}
int main(int argc,char** argv){
    insist(argc==2);
    U C[18][18]{};
    for(int j=0;j<18;j++){
        C[j][0]=C[j][j]=1;
        for(int k=1;k<j;k++)C[j][k]=C[j-1][k]+C[j-1][k-1];
    }
    map<pair<int,int>,U> result;
    // A separate table of implications for arbitrary admissible child sizes.
    for(int n=2;n<=17;n++)for(int m=bound[n];m<=n*(n-1)/2;m++){
        auto q=gate(n,m);
        for(int k=q.low;k<n && n*k<=2*m;k++){
            if(m-k>(n-1)*(n-2)/2)continue;
            auto p=gate(n-1,m-k);
            insist(m-k>=bound[n-1] && max(0,k-1)>=p.low);
            if(p.deficit<110)insist((k>=6?0:q.deficit-(6-k))+k<=p.deficit);
            if(p.fours<18)insist(k>=5 && (k==5?5:0)<=p.fours);
        }
    }
    for(int v=1;v<=16;v++){
        // In each graph6 digit add the degrees contributed to each endpoint.
        // One 4-bit digit per vertex suffices even for K16.
        U add[20][64]{};
        int pos=0;
        for(int b=1;b<v;b++)for(int a=0;a<b;a++,pos++){
            U inc=(U(1)<<(4*a))+(U(1)<<(4*b));
            for(int d=0;d<64;d++)if(d&(32>>(pos%6)))add[pos/6][d]+=inc;
        }
        ifstream file(string(argv[1])+"/L"+to_string(v)+".g6",ios::binary);
        insist(file.good());
        map<tuple<int,int,int,int,int,int>,U> groups;
        string row;
        while(getline(file,row)){
            insist(row.size()==1u+(pos+5)/6&&row[0]==63+v);
            U deg=0;
            for(size_t b=1;b<row.size();b++){
                unsigned x=row[b]-63;
                insist(x<64);
                deg+=add[b-1][x];
            }
            if(pos%6)insist(((row.back()-63)&((1<<(6-pos%6))-1))==0);
            int md=v,mins=0,d4=0,D=0,low=0,s=0;
            for(int j=0;j<v;j++,deg>>=4){
                int a=deg&15;
                s+=a;
                if(a<md){md=a;mins=0;}
                mins+=a==md;
                d4+=a==4;
                D+=max(6-a,0);
                low+=a<6;
            }
            auto p=gate(v,s/2);
            insist(!(s%2)&&s/2>=bound[v]&&md>=p.low&&d4<=p.fours&&D<=p.deficit);
            groups[{s/2,md,mins,d4,D,low}]++;
        }
        insist(file.eof()&&!groups.empty());
        for(auto& entry:groups){
            auto [m,md,mins,f,D,low]=entry.first;
            for(int k=0;k<=v;k++){
                auto t=gate(v+1,m+k);
                if(m+k<bound[v+1]||md+1<k||k<t.low)continue;
                int forced=md<k?mins:0;
                if(forced>k)continue;
                // The forced group consists of every old degree k-1.
                // If there is a bound on fours, every old three is forced.
                int x=f-(md==4?forced:0);
                int y=low-(md<6?forced:0)-x;
                int z=v-forced-x-y;
                insist(min({x,y,z})>=0);
                for(int a=0;a<=x;a++)for(int b=0;b<=y;b++){
                    int c=k-forced-a-b;
                    if(c<0||c>z)continue;
                    int newD=D+max(0,6-k)-(md<6?forced:0)-a-b;
                    if(newD>t.deficit)continue;
                    if(t.fours<18){
                        insist(k>=4);
                        int new4=x-a+(md==3?forced:0)+(k==4);
                        if(new4>t.fours)continue;
                    }
                    result[{v+1,m+k}]+=entry.second*C[x][a]*C[y][b]*C[z][c];
                }
            }
        }
    }
    for(auto &e:result)cout<<e.first.first<<" "<<e.first.second<<" "<<e.second<<"\n";
}
