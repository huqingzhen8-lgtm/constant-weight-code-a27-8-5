"""Export any Branch B six-point layout (0..215) to a pure DIMACS CNF instance.

Encodes the exact completion problem of Lemma 2.2 with zero symmetry breaking:
  - Candidate variables x_0 .. x_{N-1} for all valid 4- or 5-row sets.
  - Exact cardinality constraints on row demands (5 - h_i), H-miss demands (L_z),
    and the special 4-row count (adj).
  - Pairwise overlap conflicts (|P & Q| >= 2).
  - Partition of the 20 selected sets into 5 classes of size <= 4 (every row
    appears at most once per class), via assignment variables y_{k,g}.

Requires Python 3.10+.
"""
from itertools import combinations
from pathlib import Path
import argparse


def gen_candidates(h: list[int], adj: int):
    need_row = [5 - m.bit_count() for m in h]
    need_miss = []
    must = 0
    for z in range(6):
        contacts = sum(need_row[i] for i in range(27) if (h[i] >> z) & 1)
        lz = 20 - contacts
        if lz < 0:
            return None
        need_miss.append(lz)
        if lz == 0:
            must |= 1 << z

    cands = []

    def dfs_build(start: int, rem: int, rows: int, covered: int, min_t: int, special: int):
        if rem == 0:
            if (covered & must) != must or covered.bit_count() < min_t:
                return
            cands.append((rows, 63 ^ covered, special))
            return
        for i in range(start, 27 - rem + 1):
            if need_row[i] > 0 and not (h[i] & covered):
                dfs_build(i + 1, rem - 1, rows | (1 << i), covered | h[i], min_t, special)

    if adj:
        dfs_build(0, 4, 0, 0, 0, 1)
    dfs_build(0, 5, 0, 0, 4, 0)
    return need_row, need_miss, cands


class CNFBuilder:
    def __init__(self) -> None:
        self.nvars = 0
        self.clauses: list[list[int]] = []

    def new_var(self) -> int:
        self.nvars += 1
        return self.nvars

    def add(self, *lits: int) -> None:
        self.clauses.append(list(lits))

    def force_false(self) -> None:
        v = self.new_var()
        self.add(v)
        self.add(-v)

    def at_most_k(self, vars_list: list[int], k: int) -> None:
        n = len(vars_list)
        if k < 0:
            self.force_false()
            return
        if k >= n:
            return
        if k == 0:
            for v in vars_list:
                self.add(-v)
            return
        if k == 1 and n <= 4:
            for a, b in combinations(vars_list, 2):
                self.add(-a, -b)
            return
        # Sinz sequential counter (here 1 <= k < n and n >= 2)
        s = [[self.new_var() for _ in range(k)] for _ in range(n - 1)]
        self.add(-vars_list[0], s[0][0])
        for j in range(1, k):
            self.add(-s[0][j])
        for i in range(1, n - 1):
            self.add(-vars_list[i], s[i][0])
            self.add(-s[i - 1][0], s[i][0])
            for j in range(1, k):
                self.add(-vars_list[i], -s[i - 1][j - 1], s[i][j])
                self.add(-s[i - 1][j], s[i][j])
            self.add(-vars_list[i], -s[i - 1][k - 1])
        self.add(-vars_list[n - 1], -s[n - 2][k - 1])

    def exact_k(self, vars_list: list[int], k: int) -> None:
        if k < 0 or k > len(vars_list):
            self.force_false()
            return
        self.at_most_k(vars_list, k)
        self.at_most_k([-v for v in vars_list], len(vars_list) - k)


def build_cnf(h: list[int], adj: int) -> CNFBuilder:
    parsed = gen_candidates(h, adj)
    cnf = CNFBuilder()
    if parsed is None:
        v = cnf.new_var()
        cnf.add(v)
        cnf.add(-v)
        return cnf

    need_row, need_miss, cands = parsed
    n = len(cands)
    x = [cnf.new_var() for _ in range(n)]
    y = [[cnf.new_var() for _ in range(5)] for _ in range(n)]

    # Link x_k and y_{k, g}
    for k in range(n):
        cnf.add(-x[k], *y[k])
        for g in range(5):
            cnf.add(-y[k][g], x[k])
        for g1, g2 in combinations(range(5), 2):
            cnf.add(-y[k][g1], -y[k][g2])

    # Pairwise overlap conflicts: |P & Q| >= 2
    row_cands: list[list[int]] = [[] for _ in range(27)]
    for k, (rows, _, _) in enumerate(cands):
        m = rows
        while m:
            lsb = m & -m
            row_cands[lsb.bit_length() - 1].append(k)
            m ^= lsb

    seen_pairs: set[tuple[int, int]] = set()
    for i, j in combinations(range(27), 2):
        both = [k for k in row_cands[i] if (cands[k][0] >> j) & 1]
        for a, b in combinations(both, 2):
            pair = (a, b) if a < b else (b, a)
            if pair not in seen_pairs:
                seen_pairs.add(pair)
                cnf.add(-x[pair[0]], -x[pair[1]])

    # Exact row demands
    for i in range(27):
        if need_row[i] > 0 or row_cands[i]:
            cnf.exact_k([x[k] for k in row_cands[i]], need_row[i])

    # Exact H-miss demands
    for z in range(6):
        hitting = [x[k] for k in range(n) if (cands[k][1] >> z) & 1]
        cnf.exact_k(hitting, need_miss[z])

    # Exact special 4-row demand
    special_vars = [x[k] for k in range(n) if cands[k][2] == 1]
    cnf.exact_k(special_vars, adj)

    # Disjointness inside each of the 5 classes + class size <= 4
    for g in range(5):
        cnf.at_most_k([y[k][g] for k in range(n)], 4)
        for i in range(27):
            if len(row_cands[i]) > 1:
                cnf.at_most_k([y[k][g] for k in row_cands[i]], 1)

    return cnf


def main() -> None:
    ap = argparse.ArgumentParser(description="Export Branch B case to DIMACS CNF")
    ap.add_argument("case_id", type=int, help="Branch B layout index 0..215")
    ap.add_argument("-o", "--output", type=Path, required=True, help="Output .cnf path")
    ap.add_argument(
        "--six",
        type=Path,
        default=Path(__file__).with_name("six.txt"),
        help="Path to six.txt",
    )
    args = ap.parse_args()
    if not 0 <= args.case_id < 216:
        raise ValueError("case_id must be in 0..215")

    lines = args.six.read_text().splitlines()
    idx, adj, *h = map(int, lines[args.case_id].split())
    assert idx == args.case_id and len(h) == 27
    cnf = build_cnf(h, adj)
    with args.output.open("w") as out:
        out.write(f"c Branch B case {idx} (adj={adj})\n")
        out.write(f"p cnf {cnf.nvars} {len(cnf.clauses)}\n")
        for cl in cnf.clauses:
            out.write(" ".join(map(str, cl)) + " 0\n")
    print(f"wrote {args.output}: {cnf.nvars} vars, {len(cnf.clauses)} clauses")


if __name__ == "__main__":
    main()
