#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
using Rows=std::array<unsigned short,16>;
inline int pop(unsigned s){return __builtin_popcount(s);}

// Row invariants, then lexicographic refinement. A cell contains columns
// identical on the rows already placed. Split each cell into its ones and
// zeros in that order. Ties are explored in full, with no hashing.
struct RowOrder {
    using Cells=std::array<unsigned,13>;
    const Rows& input;
    std::array<uint64_t,16> invariant{};
    Rows best{},prefix{};
    int n;
    RowOrder(int t,int k,const Rows& rows):input(rows),n(k){
        std::array<int,13> degrees{};
        for(int i=0;i<k;++i)for(int j=0;j<t;++j)degrees[j]+=(rows[i]>>j)&1;
        for(int i=0;i<k;++i){
            for(int j=0;j<t;++j)if((rows[i]>>j)&1)invariant[i]+=uint64_t(1)<<(4*degrees[j]+4);
            for(int h=0;h<k;++h)if(pop(rows[i]&rows[h])==2)++invariant[i];
        }
        Cells initial{};initial[0]=(1u<<t)-1;
        search(0,initial,1,(1u<<k)-1);
    }
    void search(int depth,const Cells& cells,int nc,unsigned left){
        if(!left){if(prefix>best)best=prefix;return;}
        uint64_t high=0;
        for(unsigned s=left;s;s&=s-1)high=std::max(high,invariant[__builtin_ctz(s)]);
        unsigned largest=0,tied=0;
        for(unsigned s=left;s;s&=s-1){
            int i=__builtin_ctz(s);
            if(invariant[i]!=high)continue;
            unsigned mask=0;int shift=0;
            for(int c=0;c<nc;++c){
                mask|=((1u<<pop(cells[c]&input[i]))-1)<<shift;
                shift+=pop(cells[c]);
            }
            if(mask>largest){largest=mask;tied=0;}
            if(mask==largest)tied|=1u<<i;
        }
        prefix[depth]=largest;
        if(std::lexicographical_compare(prefix.begin(),prefix.begin()+depth+1,best.begin(),best.begin()+depth+1))return;
        for(unsigned s=tied;s;s&=s-1){
            int i=__builtin_ctz(s);Cells next{};int count=0;
            for(int c=0;c<nc;++c){
                unsigned yes=cells[c]&input[i],no=cells[c]^yes;
                if(yes)next[count++]=yes;
                if(no)next[count++]=no;
            }
            search(depth+1,next,count,left^(1u<<i));
        }
    }
};
inline Rows canonical(int t,int k,const Rows& rows){return RowOrder(t,k,rows).best;}
