#define main degree5_app
#include "bounded.cpp"
#undef main
#include <random>
#include <memory>
// Directly enumerate group labels. Check the number of non-neighbours
// outside each class for every partial prefix.
bool direct(Solve& s,int n,int i,int open,M classes[5]){
    if(i==n)return true;
    for(int j=0;j<std::min(5,open+1);++j){
        if(pc(classes[j])==4||(classes[j]&s.adjacency[i]))continue;
        classes[j]|=1u<<i;
        bool viable=true;
        for(int c=0;c<5&&viable;++c)for(M m=classes[c];m;m&=m-1){
            int a=low(m);
            if(pc(((1u<<(i+1))-1)&~classes[c]&~s.adjacency[a])>s.extra[a])viable=false;
        }
        if(viable&&direct(s,n,i+1,std::max(j+1,open),classes))return true;
        classes[j]^=1u<<i;
    }
    return false;
}
int main(){
    std::mt19937 rng(510292);
    auto s=std::make_unique<Solve>();int yes=0;
    for(int trial=0;trial<30000;++trial){
        int n=1+rng()%20;std::fill_n(s->adjacency,20,0);
        for(int i=0;i<n;++i){
            s->extra[i]=rng()%(i==0?7:3);
            for(int j=0;j<i;++j){
                if((trial%3==0&&i%5==j%5)||rng()%10<2)continue;
                s->adjacency[i]|=1u<<j;s->adjacency[j]|=1u<<i;
            }
        }
        M classes[5]{};
        bool a=direct(*s,n,0,0,classes),b=s->feasible(n-1);
        if(a!=b)throw std::logic_error("mismatch");
        yes+=int(a);
    }
    std::cout<<"matched 30000 feasible "<<yes<<" infeasible "<<30000-yes<<'\n';
}
