"""Enumerate all orbit multiplicity profiles for a packing with symmetry 1^2 5^5."""
from collections import Counter
from itertools import product, combinations, combinations_with_replacement

def enumerate_profiles():
    candidates = [w for w in product(range(2), range(2), range(3), range(3), range(3)) if sum(w) == 5]
    signatures = {}
    for rows in combinations_with_replacement(candidates, 4):
        sums = tuple(sum(r[i] for r in rows) for i in range(5))
        if any(sum(r[i] * (r[i] - 1) // 2 for r in rows) > 2 for i in range(2, 5)):
            continue
        for omitted in combinations_with_replacement(range(5), 2):
            full = tuple(tuple(int(i != o) for i in range(5)) for o in omitted) + rows
            if any(sums[i]+sum(r[i] for r in full[:2])+int(i<2) != 6 for i in range(5)):
                continue
            if any(sum(r[i]*r[j] for r in full)>5 for i,j in combinations(range(5),2)):
                continue
            signatures[full] = True
    return signatures

if __name__ == "__main__":
    s=enumerate_profiles()
    print("complete profiles:", len(s))
    print(Counter((z[0].index(0), z[1].index(0)) for z in s))
