// Complete the quotient in the opposite order to the fixed-block search.
// Usage: ./stars F V catalog, F = 1,3,5; V = number of free rows.
#include "parity.hpp"
#include <map>
#include "canonical.hpp"
#include <algorithm>
#include <array>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
using Wide=unsigned __int128;
using Row=unsigned;

int low(Row x){return __builtin_ctz(x);}
struct Star {
    Row covered=0, paired=0;
    Wide once=0,twice=0;
    std::vector<Row> parts;
};
struct Profile {int point;std::vector<Star> options;};
struct Solver {
    int f,t,v;
    std::map<Rows,uint64_t> catalogue;
    bool record=false,allowAsymmetry=false;
    Row all;
    std::array<Wide,8192> edges{};
    std::vector<Row> sets,freeRows,blockList;
    std::vector<int> anchor;
    Wide vOnce=0,vTwice=0;
    Row reserved=0;
    std::array<int,13> target{},remaining{};
    std::array<Row,5> banned{};
    std::vector<Profile> stars;
    std::array<std::array<int,13>,6> upper{},lower{};
    uint64_t templates=0,possible=0,patterns=0,nodes=0,systems=0;
    Solver(int fixed,int n):f(fixed),t((27-f)/2),v(n),all((1u<<t)-1){
        for(Row m=1;m<=all;++m)if(pop(m)==2||pop(m)==4||pop(m)==5){
            int k=0;
            for(int i=0;i<t;++i)for(int j=0;j<i;++j,++k)if((m>>i&1)&&(m>>j&1))edges[m]|=Wide(1)<<k;
        }
    }
    bool check(){
        ++systems;
        if(record){
            Rows r{};
            if(sets.size()>r.size())throw std::logic_error("too many rows");
            std::copy(sets.begin(),sets.end(),r.begin());
            ++catalogue[canonical(t,int(sets.size()),r)];
        }
        std::vector<Row> signs;
        if(!liftable(sets,&signs))return false;
        std::vector<Row> blocks=blockList;
        for(int i=0;i<(int)sets.size();++i)for(int sign=0;sign<2;++sign){
            Row block=anchor[i]<0?0:1u<<anchor[i];
            for(Row m=sets[i];m;m&=m-1){
                int a=low(m);block|=1u<<(f+2*a+(sign^((signs[i]>>a)&1)));
            }
            blocks.push_back(block);
        }
        if(blocks.size()!=32)throw std::logic_error("size");
        for(int i=0;i<32;++i){
            if(pop(blocks[i])!=5)throw std::logic_error("weight");
            for(int j=0;j<i;++j)if(pop(blocks[i]&blocks[j])>1)throw std::logic_error("intersection");
        }
        std::cout<<"WITNESS\n";
        for(Row m:blocks){for(int i=0;i<27;++i)std::cout<<((m>>i)&1);std::cout<<'\n';}
        return true;
    }
    bool fit(int depth,Row paired,Wide once,Wide twice,int deficit){
        ++nodes;
        int shortage=0;
        for(int j=0;j<t;++j){
            if(remaining[j]<lower[depth][j])return false;
            shortage+=std::max(0,remaining[j]-upper[depth][j]);
        }
        if(shortage>deficit)return false;
        if(depth==f)return check();
        auto& group=stars[depth];
        for(auto const& s:group.options){
            if((s.paired&paired)||(s.once&twice)||(s.twice&once))continue;
            bool ok=true;
            for(auto m:s.parts)if(pop(m)==4){
                for(int j=v;j<(int)sets.size();++j)if(pop(sets[j]&m)>2){ok=false;break;}
                if(!ok)break;
            }
            if(!ok)continue;
            auto old=sets.size(),fixed=blockList.size();
            for(Row m:s.parts){
                if(pop(m)==4){sets.push_back(m);anchor.push_back(group.point);}
                else {
                    Row b=1u<<group.point;
                    for(;m;m&=m-1)b|=3u<<(f+2*low(m));
                    blockList.push_back(b);
                }
            }
            for(Row m=s.covered;m;m&=m-1)--remaining[low(m)];
            if(fit(depth+1,paired|s.paired,once|s.once,twice|s.twice|(once&s.once),deficit))return true;
            for(Row m=s.covered;m;m&=m-1)++remaining[low(m)];
            sets.resize(old);anchor.resize(old);blockList.resize(fixed);
        }
        return false;
    }
    std::array<std::vector<Row>,13> through;
    void partition(Star& current,Row left,std::vector<Star>& options){
        if(!left){options.push_back(current);return;}
        for(Row m:through[low(left)]){
            if((left&m)!=m||(pop(m)==2&&(m&reserved)))continue;
            current.parts.push_back(m);
            current.once|=edges[m];
            if(pop(m)==2){current.twice|=edges[m];current.paired|=m;}
            partition(current,left^m,options);
            current.once^=edges[m];
            if(pop(m)==2){current.twice^=edges[m];current.paired^=m;}
            current.parts.pop_back();
        }
    }
    bool solvePattern(int a,const std::vector<Row>& triples,const std::vector<int>& assigned,const std::vector<int>& degrees){
        ++patterns;reserved=0;banned.fill(0);blockList.clear();stars.clear();
        std::array<int,5> prior{};prior.fill(a);
        if(a)blockList.push_back(31);
        for(int i=0;i<(int)triples.size();++i){
            int j=assigned[i];reserved|=1u<<j;
            blockList.push_back(triples[i]|(3u<<(f+2*j)));
            for(Row s=triples[i];s;s&=s-1){++prior[low(s)];banned[low(s)]|=1u<<j;}
        }
        int deficit=0;Row allowed=0,must=0;
        for(int j=0;j<t;++j){
            remaining[j]=target[j]-int(reserved>>j&1);
            if(remaining[j]<0)return false;
            deficit+=remaining[j];
            if(remaining[j])allowed|=1u<<j;
        }
        for(int i=0;i<f;++i)deficit-=2*(degrees[i]-prior[i]);
        if(deficit<0||deficit>1)throw std::logic_error("deficit");
        int missing=0;
        for(int j=0;j<t;++j){
            int can=f;
            for(int i=0;i<f;++i)if(banned[i]>>j&1)--can;
            missing+=std::max(0,remaining[j]-can);
            if(remaining[j]-deficit>=can)must|=1u<<j;
        }
        if(missing>deficit)return false;
        for(int i=0;i<f;++i){
            int width=2*(degrees[i]-prior[i]);
            Row possible=allowed&~banned[i],required=must&~banned[i];
            if(pop(possible)<width||pop(required)>width)return false;
            Profile group{i,{}};
            for(Row m=possible;;m=(m-1)&possible){
                if(pop(m)==width&&(m&required)==required){
                    Star empty;empty.covered=m;
                    partition(empty,m,group.options);
                }
                if(!m)break;
            }
            if(group.options.empty())return false;
            stars.push_back(std::move(group));
        }
        std::sort(stars.begin(),stars.end(),[](const auto& a,const auto& b){return a.options.size()<b.options.size();});
        for(int i=f-1;i>=0;--i){
            Row some=0,every=all;
            for(auto& s:stars[i].options){some|=s.covered;every&=s.covered;}
            for(int j=0;j<t;++j){
                upper[i][j]=upper[i+1][j]+int(some>>j&1);
                lower[i][j]=lower[i+1][j]+int(every>>j&1);
            }
        }
        sets=freeRows;anchor.assign(v,-1);
        return fit(0,reserved,vOnce,vTwice,deficit);
    }
    bool run(const std::vector<Row>& input){
        ++templates;freeRows=input;
        if((int)input.size()!=v)throw std::logic_error("row count");
        target.fill(6);vOnce=vTwice=0;
        for(auto m:input){
            if(pop(m)!=5||m>all||(edges[m]&vTwice))throw std::logic_error("bad catalogue");
            vTwice|=vOnce&edges[m];vOnce|=edges[m];
            for(;m;m&=m-1)--target[low(m)];
        }
        int lack=0;for(int j=0;j<t;++j)lack+=std::max(0,target[j]-f);
        if(lack>1||(!allowAsymmetry&&!liftable(input)))return false;
        ++possible;
        for(auto& list:through)list.clear();
        for(Row m=1;m<=all;++m){
            if(pop(m)==2){if(edges[m]&vOnce)continue;}
            else if(pop(m)==4){
                if(edges[m]&vTwice)continue;
                if(std::any_of(input.begin(),input.end(),[&](Row r){return pop(m&r)>2;}))continue;
            }else continue;
            through[low(m)].push_back(m);
        }
        // Fixed triple systems on at most five labels are unique at each size.
        for(int a=0;a<=(f==5);++a)for(int b=0;b<=(a?0:(f==5?2:(f==3?1:0)));++b){
            int delta=6*f-32-4*a-2*b+2*v;
            if(delta!=0&&delta!=2)continue;
            std::vector<Row> triples;
            if(b)triples.push_back(7);
            if(b==2)triples.push_back(25);
            std::vector<std::vector<int>> degrees;
            if(!delta)degrees.push_back(std::vector<int>(f,6));
            else for(int i=0;i<f;++i)for(int j=i;j<f;++j){
                std::vector<int> d(f,6);--d[i];--d[j];degrees.push_back(d);
            }
            for(int h=0;h<(b?t:1);++h)for(int j=0;j<(b==2?t:1);++j){
                if(b==2&&h==j)continue;
                for(auto& d:degrees)if(solvePattern(a,triples,{h,j},d))return true;
            }
        }
        return false;
    }
};
int main(int argc,char**argv){
    if(argc!=4&&argc!=5&&argc!=6)return 2;
    Solver s(std::stoi(argv[1]),std::stoi(argv[2]));
    s.record=argc>=5;
    s.allowAsymmetry=argc==6&&std::string(argv[5])=="relaxed";
    std::ifstream in(argv[3]);if(!in)return 2;
    std::string line;
    while(std::getline(in,line)){
        std::istringstream data(line);std::vector<Row> rows;Row m;
        while(data>>m)rows.push_back(m);
        if(s.run(rows))return 0;
    }
    if(s.record){
        std::ofstream out(argv[4]);
        for(const auto& [r,c]:s.catalogue){
            out<<c;
            for(auto m:r)if(m)out<<' '<<m;
            out<<'\n';
        }
    }
    std::cout<<"f "<<s.f<<" v "<<s.v<<" types "<<s.templates<<" pass_precheck "<<s.possible
             <<" patterns "<<s.patterns<<" nodes "<<s.nodes<<" sign_systems "<<s.systems<<" no witness"<<std::endl;
}
