#define main degree5_program
#include "refined.cpp"
#undef main
#include <random>
#include <memory>
bool control(int k,int n,int opened,M assigned[5],const M adj[20]){
    if(k==n)return true;
    for(int i=0;i<std::min(opened+1,5);++i){
        if(pc(assigned[i])==4||(assigned[i]&adj[k]))continue;
        assigned[i]|=1u<<k;
        if(control(k+1,n,std::max(i+1,opened),assigned,adj))return true;
        assigned[i]^=1u<<k;
    }
    return false;
}
int main(){
    std::mt19937 rng(239974);
    auto s=std::make_unique<Solve>();
    int success=0;
    for(int test=0;test<20000;++test){
        int n=1+rng()%20,p=25+rng()%75;
        std::fill_n(s->adjacency,20,0);
        for(int i=0;i<n;++i)for(int j=0;j<i;++j){
            if((test%4==0&&i%5==j%5)||int(rng()%100)>=p)continue;
            s->adjacency[i]|=1u<<j;s->adjacency[j]|=1u<<i;
        }
        M classes[5]{};
        bool a=control(0,n,0,classes,s->adjacency);
        bool b=s->canColour((1u<<n)-1,5);
        if(a!=b)throw std::logic_error("different answers");
        success+=int(a);
    }
    std::cout<<"matched 20000 cases feasible "<<success<<" infeasible "<<20000-success<<std::endl;
}
