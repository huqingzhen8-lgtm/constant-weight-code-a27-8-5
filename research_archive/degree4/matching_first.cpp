// Independent generation: start with the missing matching; add large subsets
// only when their pairs are unused. All other edges and singletons are forced.
#ifdef WITH_NAUTY
#include <array>
#include <stdexcept>
#include "../quotient/nauty_order.hpp"
#else
#include "../quotient/canonical.hpp"
#endif
#include <set>
#include <fstream>
#include <vector>
#include <iostream>
constexpr int cost(int k){return (k-1)*(k-2)/2;}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ofstream out(argv[1]);
    std::vector<unsigned> blocks;
    for(unsigned m=0;m<1024;++m)if(pop(m)>=3&&pop(m)<=5)blocks.push_back(m);
    int total=0;
    for(int k=0;k<=5;++k){
        Rows start{};
        for(int j=0;j<k;++j)start[j]=3u<<(2*j);
        std::set<Rows> frontier{start};
        int found=0;
        for(int h=k;!frontier.empty();++h){
            std::set<Rows> next;
            for(auto row:frontier){
                int used=k;
                int demand[10]{};
                int last=5;
                for(int i=0;i<h;++i){
                    int size=pop(row[i]);
                    if(size>2){used+=cost(size);last=std::min(last,size);}
                    for(int j=0;j<10;++j)if(row[i]>>j&1)demand[j]+=size==2?1:size-2;
                }
                int shortage=0;
                for(int n:demand)shortage+=std::max(0,3-n);
                if(shortage>3*(13-used))continue;
                if(used==13){
                    ++found;auto key=canonical(10,h,row);for(int j=0;j<h;++j)out<<key[j]<<(j+1==h?'\n':' ');
                    continue;
                }
                for(auto m:blocks){
                    if(pop(m)>last||used+cost(pop(m))>13)continue;
                    bool ok=true;for(int i=0;i<h;++i)if(pop(m&row[i])>1){ok=false;break;}
                    if(!ok)continue;
                    row[h]=m;
                    next.insert(canonical(10,h+1,row));
                }
            }
            frontier.swap(next);
        }
        std::cout<<k<<' '<<found<<std::endl;total+=found;
    }
    std::cout<<"all "<<total<<std::endl;
}
