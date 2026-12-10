// Enumerate unlabelled incidence patterns of the block orbits containing
// no fixed points. Run: ./catalog number_of_cycles max_rows output_prefix
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <vector>
#ifdef WITH_NAUTY
#include "nauty_order.hpp"
#else
#include "canonical.hpp"
#endif

int main(int argc,char**argv){
    if(argc!=4)return 2;
    int t=std::stoi(argv[1]), limit=std::stoi(argv[2]);
    if(t<11||t>13||limit>14||limit<1)return 2;
    std::vector<unsigned> pool;
    for(unsigned m=0;m<(1u<<t);++m)if(pop(m)==5)pool.push_back(m);
    std::set<Rows> old{Rows{}};
    for(int k=1;k<=limit;++k){
        std::set<Rows> next;
        for(Rows rows:old){
            unsigned cols[13]{},previous[13]{},saturated[13]{},full=0;
            for(int i=0;i<t;++i){
                for(int h=0;h<k-1;++h)if((rows[h]>>i)&1)cols[i]|=1u<<h;
                if(pop(cols[i])>=6)full|=1u<<i;
                for(int j=0;j<i;++j){
                    if(cols[i]==cols[j])previous[i]|=1u<<j;
                    if(pop(cols[i]&cols[j])>=2)saturated[i]|=1u<<j;
                }
            }
            for(unsigned m:pool){
                if(m&full)continue;
                bool ok=true;
                for(unsigned s=m;s;s&=s-1){
                    int i=__builtin_ctz(s);
                    if((previous[i]&~m)||(saturated[i]&m)){ok=false;break;}
                }
                if(!ok)continue;
                for(int j=0;j<k-1;++j)if(pop(rows[j]&m)>2){ok=false;break;}
                if(!ok)continue;
                rows[k-1]=m;
                next.insert(canonical(t,k,rows));
            }
        }
        old.swap(next);
        std::cout<<"cycles "<<t<<" rows "<<k<<" types "<<old.size()<<std::endl;
        if(k>=3){
            std::ofstream out(std::string(argv[3])+std::to_string(k)+".txt");
            for(auto& rows:old){for(int j=0;j<k;++j)out<<rows[j]<<(j+1==k?'\n':' ');}
        }
    }
}
