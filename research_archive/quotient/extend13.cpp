// Enumerate all extensions of seven free orbits to thirteen or fourteen.
// A support must have opposite signs on each pair it shares with another row.
#include <algorithm>
#include <set>
#include <iostream>
#include <fstream>
#ifdef WITH_NAUTY
#include "nauty_order.hpp"
#else
#include "canonical.hpp"
#endif
#include "parity.hpp"
#include <sstream>
using Wide=unsigned __int128;
int indexOf(Wide x){return uint64_t(x)?__builtin_ctzll(uint64_t(x)):64+__builtin_ctzll(uint64_t(x>>64));}
int sizeOf(Wide x){return __builtin_popcountll(uint64_t(x))+__builtin_popcountll(uint64_t(x>>64));}
struct Extend{
    Wide pairs[8192]{},contains[78]{},ok[128]{};
    unsigned candidate[128]{};
    std::vector<unsigned> masks,rows;
    std::set<Rows> accepted[2];
    uint64_t nodes=0,leaves=0,solvable=0;
    int maxPool=0;
    bool allowAsymmetry=false;
    Extend(){
        for(unsigned s=0;s<8192;++s)if(pop(s)==5){
            masks.push_back(s);int l=0;
            for(int i=0;i<13;++i)for(int j=0;j<i;++j,++l)if((s>>i&1)&&(s>>j&1))pairs[s]|=Wide(1)<<l;
        }
    }
    void walk(Wide available,Wide once){
        ++nodes;
        int left=13-int(rows.size());
        if(left<=0){
            ++leaves;int numLow=0,numHigh=0;
            for(int i=0;i<13;++i){
                int d=0;for(unsigned m:rows)d+=(m>>i)&1;
                if(d<4)return;
                numLow+=d==4;numHigh+=d==6;
            }
            bool exact=left==0?(numLow==numHigh&&numLow<=1):(numLow==0&&numHigh==5);
            if(!exact&&(!available||left<0))return;
            if(!allowAsymmetry&&!liftable(rows))return;
            if(exact){
                ++solvable;
                Rows r{};std::copy(rows.begin(),rows.end(),r.begin());
                accepted[-left].insert(canonical(13,rows.size(),r));
            }
            if(left<0)return;
        }
        while(available && sizeOf(available)>=left){
            int i=indexOf(available);available&=available-1;
            Wide next=available&ok[i];
            if(sizeOf(next)+1<left)continue;
            unsigned m=candidate[i];
            for(Wide s=once&pairs[m];s;s&=s-1)next&=~contains[indexOf(s)];
            if(sizeOf(next)+1<left)continue;
            rows.push_back(m);
            walk(next,once|pairs[m]);
            rows.pop_back();
        }
    }
    void search(){
        if(!allowAsymmetry&&!liftable(rows))return;
        Wide once=0,twice=0;
        for(auto r:rows){twice|=once&pairs[r];once|=pairs[r];}
        int n=0;std::fill_n(contains,78,Wide(0));
        for(auto m:masks){
            if(twice&pairs[m])continue;
            bool valid=true;
            for(auto s:rows)if(pop(m&s)>2){valid=false;break;}
            if(!valid)continue;
            if(n>=128)throw std::logic_error("pool overflow");
            candidate[n]=m;
            for(Wide p=pairs[m];p;p&=p-1)contains[indexOf(p)]|=Wide(1)<<n;
            ++n;
        }
        maxPool=std::max(maxPool,n);
        for(int i=0;i<n;++i){
            ok[i]=0;
            for(int j=i+1;j<n;++j)if(pop(candidate[i]&candidate[j])<=2)
                ok[i]|=Wide(1)<<j;
        }
        walk(n==128?~Wide(0):(Wide(1)<<n)-1,once);
    }
};
int main(int argc,char**argv){
    if(argc!=5&&argc!=6)return 2;
    std::ifstream file(argv[1]);if(!file)return 2;
    int begin=std::stoi(argv[2]),end=std::stoi(argv[3]),line=0;
    std::string s;Extend e;e.allowAsymmetry=argc==6&&std::string(argv[5])=="relaxed";
    while(line<end&&std::getline(file,s)){
        int current=line++;
        if(current<begin)continue;
        std::istringstream in(s);unsigned x;e.rows.clear();while(in>>x)e.rows.push_back(x);
        if(e.rows.size()!=7)throw std::logic_error("invalid seed");
        e.search();
        if(line%5000==0)std::cout<<"at "<<line<<" nodes "<<e.nodes<<" leaves "<<e.leaves<<" accepted "<<e.accepted[0].size()<<" "<<e.accepted[1].size()<<std::endl;
    }
    std::cout<<"range "<<begin<<' '<<line<<" maxPool "<<e.maxPool<<" nodes "<<e.nodes<<" leaves "<<e.leaves<<" lifted "<<e.solvable<<std::endl;
    for(int k=0;k<2;++k){
        std::ofstream out(std::string(argv[4])+std::to_string(13+k)+".txt");
        std::cout<<"rows "<<13+k<<" types "<<e.accepted[k].size()<<std::endl;
        for(auto& x:e.accepted[k])for(int i=0;i<13+k;++i)out<<x[i]<<(i==12+k?'\n':' ');
    }
}
