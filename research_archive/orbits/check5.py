"""Cross-check by expanding actual point pairs under the order-five permutation.
No difference-index convention is used.  The distribution table is shared
with cyclic5_blocks.py; full block compatibility is checked independently.
"""
from itertools import combinations
from cyclic5_profiles import enumerate_profiles

def shift(mask):
    return sum((((mask>>(5*i)&31)<<1)&31 | (mask>>(5*i+4)&1))<<(5*i) for i in range(5)) | (mask & (3<<25))

def orbit(start):
    out=[start]
    for _ in range(4):out.append(shift(out[-1]))
    return out

def all_pairs(blocks):
    mask=0
    for b in blocks:
        for a,c in combinations([i for i in range(27) if b>>i&1],2):
            bit=1<<(c*(c-1)//2+a)
            if mask&bit:return None
            mask|=bit
    return mask

def run():
    profiles=enumerate_profiles()
    needed={(i if i<2 else 2,group) for rows in profiles for i,group in enumerate(rows)}
    pool={k:[] for k in needed}
    fixed=all_pairs([31,31<<5]);seen=set()
    for comb in combinations(range(27),5):
        mask=sum(1<<v for v in comb)
        if mask in seen:continue
        blocks=orbit(mask);seen.update(blocks)
        if len(set(blocks))<5:continue
        special=mask>>25
        if special==3:continue
        kind={1:0,2:1,0:2}[special]
        group=tuple(((mask>>(5*i))&31).bit_count() for i in range(5))
        if (kind,group) not in pool:continue
        coverage=all_pairs(blocks)
        if coverage is not None and not coverage & fixed:pool[kind,group].append((mask,coverage))
    def extend(rows):
        if not rows:return True
        i=min(range(len(rows)),key=lambda j:len(rows[j]))
        if not rows[i]:return False
        remaining=rows[:i]+rows[i+1:]
        return any(extend([[u for u in line if not u&v] for line in remaining]) for v in rows[i])
    for profile in profiles:
        # One independent rotation of each of the four occupied point cycles
        # sends an orbit representative through fixed point 25 to these residues.
        first=(1<<25)|sum(1<<(5*i) for i,j in enumerate(profile[0]) if j)
        used=all_pairs(orbit(first))
        candidates=[[coverage for _,coverage in pool[1 if i==1 else 2,row] if not used&coverage] for i,row in enumerate(profile) if i]
        assert not extend(candidates),profile
    print('full point-pair checks: excluded',len(profiles),'profiles')
if __name__=='__main__':run()
