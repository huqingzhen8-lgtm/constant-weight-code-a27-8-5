// Recheck matching-first input by an independent implementation. Rows and
// virtual holes are simultaneous exact demands. No previous search log used.
#include <algorithm>
#include <array>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <cstdint>
#include <stdexcept>
using U=uint32_t;
using B=uint64_t;
using std::vector;
int pc(U x){return __builtin_popcount(x);}
int first(B x){return __builtin_ctzll(x);}
constexpr U lower=(1u<<28)-1;
struct Check{
    int left[38]{};
    U avail[28]{},h[28]{},chosen[16]{};
    vector<B> all;
    uint64_t calls=0,terminal=0;
    void sets(U pool,int n,U active,U used){
        if(n==5){
            if(pc(used)<8)return;
            U missing=1023^used;
            for(U m=missing;m;m&=m-1)if(!left[28+first(m)])return;
            all.push_back(B(active)|(B(missing)<<28));
            return;
        }
        while(pc(pool)>=5-n){
            int i=first(pool);pool&=pool-1;
            sets(pool&avail[i],n+1,active|(1u<<i),used|h[i]);
        }
    }
    bool group(int i,int opened,std::array<U,4> used,std::array<int,4> size){
        if(i==16)return true;
        for(int j=0;j<std::min(4,opened+1);++j){
            if(size[j]==4||(used[j]&chosen[i]))continue;
            used[j]|=chosen[i];++size[j];
            if(group(i+1,std::max(opened,j+1),used,size))return true;
            used[j]^=chosen[i];--size[j];
        }
        return false;
    }
    bool dfs(const vector<B>& candidates,int depth){
        ++calls;
        if(depth==16){
            for(int n:left)if(n)throw std::logic_error("unused demand");
            ++terminal;
            return group(0,0,{},{});
        }
        int sizes[38]{};
        for(B m:candidates)for(;m;m&=m-1)++sizes[first(m)];
        int pivot=-1;
        for(int i=0;i<38;++i)if(left[i]){
            if(sizes[i]<left[i])return false;
            if(pivot<0||sizes[i]*left[pivot]<sizes[pivot]*left[i])pivot=i;
        }
        if(pivot<0)throw std::logic_error("demand");
        B bit=B(1)<<pivot;
        for(B selected:candidates)if(selected&bit){
            B ban=0;
            for(B s=selected;s;s&=s-1)if(--left[first(s)]==0)ban|=B(1)<<first(s);
            vector<B> next;next.reserve(candidates.size());
            for(B other:candidates){
                if((other&ban)||((other&bit)&&other<=selected))continue;
                U common=selected&other&lower;
                if(!(common&(common-1)))next.push_back(other);
            }
            chosen[depth]=selected&lower;
            if(dfs(next,depth+1))return true;
            for(B s=selected;s;s&=s-1)++left[first(s)];
        }
        return false;
    }
    bool check(const vector<U>& input){
        int row=0;
        U absent=0;
        for(U x:input)if(pc(x)==2)absent|=x;else h[row++]=x;
        for(int i=0;i<10;++i){
            left[28+i]=!(absent>>i&1);
            for(int j=0;j<i;++j){
                U p=(1u<<i)|(1u<<j);
                if(std::none_of(input.begin(),input.end(),[&](U x){return (x&p)==p;}))h[row++]=p;
            }
        }
        for(int i=0;i<10;++i){
            int d=0;for(int j=0;j<row;++j)d+=h[j]>>i&1;
            for(;d<6;++d)h[row++]=1u<<i;
        }
        if(row!=28)throw std::logic_error("row count");
        U pool=0;
        for(int i=0;i<28;++i){
            left[i]=5-pc(h[i]);
            if(left[i])pool|=1u<<i;
            for(int j=0;j<28;++j)if(!(h[i]&h[j]))avail[i]|=1u<<j;
        }
        sets(pool,0,0,0);
        return dfs(all,0);
    }
};
int main(int argc,char**argv){
    if(argc!=2)return 2;
    std::ifstream file(argv[1]);if(!file)return 2;
    std::string line;int rows=0;uint64_t calls=0,terminal=0;
    while(std::getline(file,line)){
        std::istringstream in(line);U m;vector<U> data;while(in>>m)data.push_back(m);
        Check c;
        if(c.check(data)){std::cout<<"survivor "<<rows<<std::endl;return 1;}
        calls+=c.calls;terminal+=c.terminal;++rows;
        if(rows%10000==0)std::cout<<"checked "<<rows<<std::endl;
    }
    std::cout<<"checked "<<rows<<" calls "<<calls<<" complete selections "<<terminal<<" no survivor"<<std::endl;
}
