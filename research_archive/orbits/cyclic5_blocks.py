"""Exhaust the profiles of cyclic5_profiles.py with exact difference constraints."""
from itertools import combinations, product
from functools import lru_cache
from cyclic5_profiles import enumerate_profiles

def rotate(block, shift):
    return tuple(sorted(5*(a//5)+(a%5+shift)%5 if a<25 else a for a in block))

def orbit_index(a,b):
    i,x=divmod(a,5)
    j,y=divmod(b,5)
    if i==j:
        return 2*i+min((x-y)%5,(y-x)%5)-1
    digits = list(combinations(range(5),2))
    return 10 + 5*digits.index((i,j)) + (y-x)%5

@lru_cache(None)
def options(profile):
    result=[]
    for choices in product(*(combinations(range(5),k) for k in profile)):
        block=tuple(i*5+x for i,part in enumerate(choices) for x in part)
        if block != min(rotate(block,t) for t in range(5)):
            continue
        indices=[orbit_index(a,b) for a,b in combinations(block,2)]
        if len(set(indices))!=len(indices):
            continue
        result.append((block,sum(1<<i for i in indices)))
    return result

def solve(profiles):
    # Independent shifts of the five moving cycles can simultaneously fix these four entries.
    first=tuple(5*i for i,k in enumerate(profiles[0]) if k)
    firstmask=dict(options(profiles[0]))[first]
    rows=[[(block,mask) for block,mask in options(profile) if not (mask & firstmask)] for profile in profiles[1:]]
    # The two fixed blocks are respectively cycles 0 and 1; their internal pairs are already excluded by the profiles.
    compatible={}
    for i, ri in enumerate(rows):
        for j, rj in enumerate(rows):
            if i==j: continue
            compatible[i,j]=[sum(1<<k for k,(_,mj) in enumerate(rj) if not (mi & mj)) for _,mi in ri]

    def backtrack(allowed, chosen):
        if not allowed:
            return chosen
        i=min(allowed, key=lambda j:bin(allowed[j]).count("1"))
        candidates=allowed[i]
        while candidates:
            bit=candidates & -candidates
            k=bit.bit_length()-1
            candidates ^= bit
            following={j:bits & compatible[i,j][k] for j,bits in allowed.items() if j!=i}
            if all(following.values()):
                found=backtrack(following, {**chosen, i:k})
                if found is not None: return found
        return None
    result=backtrack({i:(1<<len(ri))-1 for i,ri in enumerate(rows)}, {})
    if result is not None:
        starters=[first+(25,)]+[rows[i][result[i]][0]+((26,) if i==0 else ()) for i in range(5)]
        blocks=[tuple(range(5)),tuple(range(5,10))]+[rotate(b,t) for b in starters for t in range(5)]
        pairs=[p for b in blocks for p in combinations(b,2)]
        assert len(blocks)==32 and len(set(pairs))==len(pairs)==320
        return blocks

if __name__ == "__main__":
    all_profiles=enumerate_profiles()
    exhausted=0
    for profile in all_profiles:
        print("testing",profile,flush=True)
        solution=solve(profile)
        if solution:
            print("WITNESS",solution)
            break
        exhausted+=1
    print("exhausted profiles",exhausted,"of",len(all_profiles))
