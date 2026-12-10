// Build the intersections on the ten non-neighbours of a degree-four point.
// 3-, 4-, 5-subsets are block intersections, 2-subsets in the key are uncovered pairs.
#include "../quotient/canonical.hpp"
#include <array>
#include <fstream>
#include <iostream>
#include <set>
#include <vector>
using Mask=unsigned;
std::set<Rows> decorated;
void matching(Rows& system,int n,int pos,int left,Mask available,Mask required){
    if(pop(required)>2*left||pop(available)<2*left)return;
    if(!left){decorated.insert(canonical(10,pos,system));return;}
    int i=__builtin_ctz(available);Mask a=1u<<i;
    available^=a;
    if(!(required&a))matching(system,n,pos,left,available,required);
    for(Mask b=available;b;b&=b-1){
        Mask v=b&-b,pair=a|v;
        bool ok=true;
        for(int h=0;h<n;++h)if((pair&system[h])==pair){ok=false;break;}
        if(!ok)continue;
        system[pos]=pair;
        matching(system,n,pos+1,left-1,available^v,required&~pair);
        system[pos]=0;
    }
}
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ofstream out(argv[1]);
    std::array<std::vector<Mask>,6> candidates;
    for(Mask m=1;m<1024;++m)if(pop(m)>=3&&pop(m)<=5)candidates[pop(m)].push_back(m);
    int total=0;
    for(int fives=0;6*fives<=13;++fives)
    for(int fours=0;6*fives+3*fours<=13;++fours){
        std::set<Rows> layer{Rows{}};
        int initial=6*fives+3*fours;
        for(int n=1;n<=fives+fours+13-initial;++n){
            int size=n<=fives?5:(n<=fives+fours?4:3);
            std::set<Rows> next;
            for(auto s:layer)for(auto m:candidates[size]){
                bool valid=true;
                for(int j=0;j<n-1;++j)if(pop(m&s[j])>1){valid=false;break;}
                if(valid){s[n-1]=m;next.insert(canonical(10,n,s));}
            }
            layer.swap(next);
            if(n<fives+fours)continue;
            int triples=n-fives-fours,missing=13-initial-triples;
            if(missing>5)continue;
            decorated.clear();
            for(auto s:layer){
                Mask required=0;bool valid=true;
                for(int j=0;j<10;++j){
                    int gain=0;
                    for(int h=0;h<n;++h)if(s[h]>>j&1)gain+=pop(s[h])-2;
                    if(gain<2){valid=false;break;}
                    if(gain==2)required|=1u<<j;
                }
                if(valid)matching(s,n,n,missing,1023,required);
            }
            std::cout<<"n5 "<<fives<<" n4 "<<fours<<" n3 "<<triples<<" missing "<<missing<<" bare "<<layer.size()<<" complete "<<decorated.size()<<std::endl;
            for(auto s:decorated){
                std::vector<Mask> blocks;int degree[10]{};
                for(auto r:s)if(pop(r)>=3)blocks.push_back(r);
                for(Mask m=1;m<1024;++m)if(pop(m)==2){
                    bool covered=false;
                    for(auto r:s)if((r&m)==m)covered=true;
                    if(!covered)blocks.push_back(m);
                }
                for(auto m:blocks)for(int j=0;j<10;++j)degree[j]+=m>>j&1;
                for(int j=0;j<10;++j){
                    if(degree[j]>6)throw std::logic_error("degree");
                    for(int d=degree[j];d<6;++d)blocks.push_back(1u<<j);
                }
                if(blocks.size()!=28)throw std::logic_error("size");
                int pairs=0,occ=0;
                for(int i=0;i<28;++i){
                    auto m=blocks[i];occ+=pop(m);pairs+=pop(m)*(pop(m)-1)/2;
                    for(int j=0;j<i;++j)if(pop(m&blocks[j])>1)throw std::logic_error("intersection");
                }
                if(pairs+missing!=45||occ!=60)throw std::logic_error("pair count");
                out<<total++<<' '<<missing;
                for(auto m:blocks)out<<' '<<m;
                out<<'\n';
            }
        }
    }
    std::cout<<"total "<<total<<std::endl;
}
