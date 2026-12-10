// Search among 32-block incidence matrices of the required point degrees.
// Objective: sum over point pairs p of binom(multiplicity(p),2).
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <vector>
using Row=uint32_t;
int low(Row x){return __builtin_ctz(x);}
int pop(Row x){return __builtin_popcount(x);}
struct Design{
    std::array<Row,32> rows{};
    int counts[27][27]{}, deg[27]{}, score=0;
    void adjust(int a,int b,int k){
        int& n=counts[a][b];score+=k==1?n:1-n;n+=k;counts[b][a]=n;
    }
    void replace(int i,int a,int b){
        Row others=rows[i]^(1u<<a);
        for(Row s=others;s;s&=s-1){int x=low(s);adjust(a,x,-1);adjust(b,x,1);}
        --deg[a];++deg[b];rows[i]=others|(1u<<b);
    }
    int delta(int i,int a,int b,int j) const{
        Row u=rows[i]^(1u<<a),v=j<0?0:rows[j]^(1u<<b);
        int diff=0;
        for(Row s=u&~v;s;s&=s-1){int x=low(s);diff+=counts[b][x]-counts[a][x]+1;}
        for(Row s=v&~u;s;s&=s-1){int x=low(s);diff+=counts[a][x]-counts[b][x]+1;}
        return diff;
    }
    void init(){
        for(Row row:rows)for(Row s=row;s;s&=s-1){int a=low(s);++deg[a];for(Row v=s&(s-1);v;v&=v-1)adjust(a,low(v),1);}
    }
};
struct Move{int i,a,b,j;};
int main(int argc,char**argv){
    if(argc!=5)return 2;
    std::ifstream file(argv[1]);std::vector<Row> seed;std::string word;
    while(file>>word){Row x=0;for(int i=0;i<27;++i)if(word.at(i)=='1')x|=1u<<i;seed.push_back(x);}
    if(seed.size()!=31&&seed.size()!=32)return 2;
    int iterations=std::stoi(argv[2]);std::mt19937 rng(std::stoul(argv[3]));
    std::vector<Design> seeds;int deg[27]{};
    for(Row row:seed)for(Row s=row;s;s&=s-1)++deg[low(s)];
    if(seed.size()==32) {
        Design d;std::copy(seed.begin(),seed.end(),d.rows.begin());d.init();
        for(int a=0;a<27;++a)if(d.deg[a]>6)throw std::logic_error("degree incompatible");
        seeds.push_back(d);
    }
    for(Row s=31;seed.size()==31 && s<(1u<<27);){
        bool ok=true;for(Row m=s;m;m&=m-1)if(deg[low(m)]>=6)ok=false;
        if(ok){Design d;std::copy(seed.begin(),seed.end(),d.rows.begin());d.rows.back()=s;d.init();seeds.push_back(d);}
        Row b=s&-s,k=s+b;s=k+((s^k)/b>>2);
    }
    if(seeds.empty())throw std::logic_error("no degree-compatible seed");
    Design d=*std::min_element(seeds.begin(),seeds.end(),[](const Design&a,const Design&b){return a.score<b.score;});
    Design best=d;int bestScore=100,tabu[32][27]{};uint64_t tested=0;
    auto record=[&](int iter){
        if(d.score>=bestScore)return;
        best=d;bestScore=d.score;
        std::ofstream out(argv[4]);for(Row x:d.rows){for(int a=0;a<27;++a)out<<((x>>a)&1u);out<<'\n';}
        std::cout<<"iteration="<<iter<<" score="<<bestScore<<" moves_evaluated="<<tested<<std::endl;
    };
    record(0);
    for(int iter=1;iter<=iterations && bestScore;++iter){
        if(iter%6000==0)d=(rng()%3==0)?seeds[rng()%seeds.size()]:best;
        // Randomly select one occurrence in a repeated pair.
        std::vector<std::pair<int,int>> conflicts;
        for(int a=0;a<27;++a)for(int b=0;b<a;++b)if(d.counts[a][b]>=2)conflicts.emplace_back(a,b);
        auto p0=conflicts[rng()%conflicts.size()];int a=p0.first,b=p0.second;if(rng()%2)std::swap(a,b);
        int implicated[32],n=0;Row p=(1u<<a)|(1u<<b);
        for(int i=0;i<32;++i)if((d.rows[i]&p)==p)implicated[n++]=i;
        int i=implicated[rng()%n],score=100,ties=0;Move pick{};
        bool perturb=iter%111<5;
        auto consider=[&](int other,int j){
            int delta=d.delta(i,a,other,j);++tested;
            if((tabu[i][other]>iter||(j>=0&&tabu[j][a]>iter)) && d.score+delta>=bestScore)return;
            int rating=perturb?int(rng()%5)+delta:delta;
            if(rating<score){score=rating;ties=0;}
            if(rating==score && rng()%++ties==0)pick={i,a,other,j};
        };
        for(int c=0;c<27;++c)if(d.deg[c]<6 && !(d.rows[i]&(1u<<c)))consider(c,-1);
        for(int j=0;j<32;++j)if(j!=i&&!(d.rows[j]&(1u<<a))){
            for(Row m=d.rows[j]&~d.rows[i];m;m&=m-1)consider(low(m),j);
        }
        if(!ties)continue;
        int delta=d.delta(i,a,pick.b,pick.j),old=d.score;
        d.replace(i,a,pick.b);
        if(pick.j>=0)d.replace(pick.j,pick.b,a);
        if(d.score!=old+delta)throw std::logic_error("bad delta");
        tabu[i][a]=iter+3+rng()%10;if(pick.j>=0)tabu[pick.j][pick.b]=iter+3+rng()%10;
        record(iter);
    }
    std::cout<<"finished score="<<bestScore<<" evaluated="<<tested<<std::endl;
}
