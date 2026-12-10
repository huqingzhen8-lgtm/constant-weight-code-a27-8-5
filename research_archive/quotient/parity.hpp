#pragma once
#include <array>
#include <cstdint>
#include <stdexcept>
#include <vector>
// Variables are the incidences (row, cycle). A double intersection of rows
// forces opposite relative signs in the two columns. For an inconsistent
// system the returned value is false. One representative sign per row is 0.
inline bool liftable(const std::vector<unsigned>& rows,std::vector<unsigned>* signs=nullptr) {
    using W=unsigned __int128;
    constexpr W rhs=W(1)<<100;
    W var[16][13]{},basis[100]{};
    int n=0;
    for(int i=0;i<(int)rows.size();++i){
        unsigned r=rows[i];
        for(r&=r-1;r;r&=r-1)var[i][__builtin_ctz(r)]=W(1)<<n++;
    }
    if(n>=100)throw std::logic_error("sign matrix too large");
    for(int i=0;i<(int)rows.size();++i)for(int j=0;j<i;++j){
        unsigned s=rows[i]&rows[j];
        if(!s||!(s&(s-1)))continue;
        if(__builtin_popcount(s)>2)return false;
        W eq=rhs;
        for(;s;s&=s-1){int k=__builtin_ctz(s);eq^=var[i][k]^var[j][k];}
        while(eq&~rhs){
            int k=uint64_t(eq)?__builtin_ctzll(uint64_t(eq)):64+__builtin_ctzll(uint64_t(eq>>64));
            if(!basis[k]){basis[k]=eq;break;}
            eq^=basis[k];
        }
        if(eq==rhs)return false;
    }
    if(signs){
        W solution=0;
        for(int i=n-1;i>=0;--i)if(basis[i]){
            W m=solution&basis[i];
            if((__builtin_parityll(uint64_t(m))^__builtin_parityll(uint64_t(m>>64)))!=bool(basis[i]&rhs))solution|=W(1)<<i;
        }
        signs->assign(rows.size(),0);
        for(int i=0;i<(int)rows.size();++i)for(int k=0;k<13;++k)if(solution&var[i][k])(*signs)[i]|=1u<<k;
    }
    return true;
}
