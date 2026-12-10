# Exact Determination of the Binary Constant-Weight Code Number $A(27,8,5)=31$

**Qingzhen Hu** · December 10, 2026

> **Abstract.** Let $A(n,d,w)$ denote the maximum cardinality of a binary code of length $n$, constant Hamming weight $w$, and minimum Hamming distance at least $d$. Equivalently, $A(n,8,5)$ is the packing number $D(n,5,2)$—the maximum number of $5$-element blocks on $n$ points such that every pair of points is contained in at most one block. Aw, Chee, and Ling (2003) proved $A(27,8,5)\ge 31$, whereas the elementary Johnson–Schönheim bound gives $A(27,8,5)\le 32$, leaving $n=27$ as the sole unresolved entry for $n\le 28$ (and the smallest open length overall) in Brouwer's tables for $A(n,8,5)$.
>
> We prove that no $2$-$(27,5,1)$ packing of size $32$ exists, establishing **$A(27,8,5)=D(27,5,2)=31$**. The proof combines elementary degree-deficit counting with a general projection–completion framework from a point of degree $4$ or $5$ onto its $10$ or $6$ non-neighbours, requiring no symmetry assumptions. The degree-$4$ branch reduces to $66{,}254$ canonical $10$-point residual layouts, all excluded by two independent generators and two independent exact-cover solvers ($1{,}221$ terminal selections, $0$ valid $4+4+4+4$ partitions). The degree-$5$ branch reduces to $216$ six-point residual classes (independently verified against all $16{,}085$ labelled layouts), which are exhausted across $1{,}545{,}363{,}867$ search nodes by `complete5.cpp` and independently confirmed across $2{,}088{,}803{,}376$ nodes by a second C++17 solver `recheck5.cpp` (alongside $19{,}171{,}753$ zero-symmetry nodes on all $58$ cases with $k\ge 3$ and a $31$-block positive-control recovery test), yielding $0$ completions.
>
> As an immediate consequence of the Johnson shortening bound, we tighten Brouwer's upper bound for $A(28,8,6)$ from $149$ to $144$, and consequently $A(29,8,7)$ from $617$ to $596$. We also establish independent structural obstructions for any hypothetical $32$-block packing: its automorphism group must be trivial, it can share at most $21$ blocks with the Aw–Chee–Ling code or $17$ lines with the affine plane $\mathrm{AG}(2,5)$, and any $32$ quintuples retaining at least $19$ lines of $\mathrm{AG}(2,5)$ on $25$ of the $27$ points cover at most $318$ distinct pairs (with $318$ achieved by a $21$-line configuration). All computational certificates use exact integer arithmetic and are archived at `https://github.com/huqingzhen8-lgtm/constant-weight-code-a27-8-5`.

**2020 Mathematics Subject Classification:** Primary 05B40, 94B65; Secondary 05B05, 05-08.  
**Keywords:** Binary constant-weight codes, packing designs, Johnson bound, Schönheim bound, computer-assisted proof, symmetry breaking.

---

## 1. Introduction and Main Results

Let $V$ be a $v$-element set of points. A $2$-$(v,k,1)$ **packing** is a family $\mathcal{B}$ of $k$-element subsets of $V$ (called **blocks**) such that any two distinct blocks intersect in at most one point, or equivalently, every unordered pair of points in $V$ is contained in at most one block. Identifying each block $B\in\mathcal{B}$ with its binary incidence vector $\mathbf{1}_B\in\{0,1\}^v$ of weight $k$, the Hamming distance between distinct blocks satisfies

$$d_H(\mathbf{1}_B,\mathbf{1}_{B'})=2k-2|B\cap B'|.$$

Consequently, the maximum size of a $2$-$(n,5,1)$ packing—denoted $D(n,5,2)$ in design theory (Stinson–Wei–Yin, 2007)—equals $A(n,8,5)$, the maximum cardinality of a binary constant-weight code of length $n$, minimum Hamming distance $8$, and constant weight $5$.

In their 1990 table, Brouwer, Shearer, Sloane, and Smith (BSSS) recorded $A(27,8,5)\ge 30$ against the Johnson–Schönheim upper bound

$$A(n,8,5)\le\left\lfloor\frac{n}{5}\left\lfloor\frac{n-1}{4}\right\rfloor\right\rfloor,$$

which evaluates to $\lfloor\frac{27}{5}\lfloor\frac{26}{4}\rfloor\rfloor=\lfloor\frac{162}{5}\rfloor=32$ for $n=27$. In 2003, Aw, Chee, and Ling constructed a $31$-codeword $(27,8,5)$ code, raising the lower bound to $31$. In Brouwer's continuously maintained online tables (`aeb.win.tue.nl/codes/Andw.html#d8`), $A(n,8,5)$ is known exactly for every $n\le 26$ and for $n=28$ (where $A(28,8,5)=33$), leaving $A(27,8,5)\in\{31,32\}$ as the unique unresolved entry in the $n\le 28, d=8, w=5$ range and the smallest open length for packing pairs by quintuples.

**Theorem 1.1 (Main Theorem).** *Let $V$ be a $27$-element set and let $\mathcal{B}$ be a family of $5$-element subsets of $V$ such that $|B\cap B'|\le 1$ for all distinct $B,B'\in\mathcal{B}$. Then $|\mathcal{B}|\le 31$, and equality is attained. Equivalently,*

$$A(27,8,5)=D(27,5,2)=31.$$

**Corollary 1.2 (Improved Upper Bounds).** *We have $A(28,8,6)\le 144$ and $A(29,8,7)\le 596$.*

*Proof.* In any binary $(28,8,6)$ code $\mathcal{C}$ of size $M$, the $M$ codewords contain $6M$ ones in total, so some coordinate position contains at least $\lceil 6M/28\rceil$ ones. Deleting that coordinate and retaining only the codewords with a $1$ in that position yields a $(27,8,5)$ code of size at least $\lceil 6M/28\rceil$. By Theorem 1.1, $\lceil 6M/28\rceil\le 31$, hence $M\le\lfloor 28\cdot 31/6\rfloor=\lfloor 434/3\rfloor=144$. Applying the Johnson shortening inequality once more yields $A(29,8,7)\le\lfloor\frac{29}{7}A(28,8,6)\rfloor\le\lfloor\frac{29\cdot 144}{7}\rfloor=596$. $\square$

*Remark.* In Brouwer's online table (checked December 10, 2026), $A(28,8,6)$ is listed as $132\text{--}149$, so Corollary 1.2 tightens the upper bound by $5$ codewords to $132\text{--}144$, and the induced Johnson bound on $A(29,8,7)$ drops from $617$ to $596$.

---

## 2. Preliminaries: Lower Bound, Degree Deficit, and Projection Equivalence

### 2.1 The Lower Bound $A(27,8,5)\ge 31$

Aw, Chee, and Ling (2003) constructed a $(27,8,5)$ code of size $31$ (listed in full in Appendix A). Each of its $31$ blocks contributes $\binom{5}{2}=10$ unordered pairs; all $310$ pairs are distinct (directly verified by `check.py --lower`). Thus $A(27,8,5)\ge 31$.

### 2.2 Degree Classification for $|\mathcal{B}|=32$

For $p\in V$, let $d(p)=|\{B\in\mathcal{B}:p\in B\}|$ be the **degree** of $p$, and call points sharing a block with $p$ its **neighbours**.

**Lemma 2.1 (Degree Classification).** *Suppose $\mathcal{B}$ is a $2$-$(27,5,1)$ packing with $|\mathcal{B}|=32$. Then $d(p)\le 6$ for all $p\in V$, and the multiset of point degrees is one of:*
- *(A) one point of degree $4$ and twenty-six points of degree $6$ (Branch A); or*
- *(B) two points of degree $5$ and twenty-five points of degree $6$ (Branch B).*

*Proof.* Each block through $p$ adds $4$ distinct neighbours, so $4d(p)\le 26$ and $d(p)\le 6$. Summing over $V$ gives $\sum_{p\in V}(6-d(p))=27\cdot 6-5\cdot 32=2$, leaving only $2=2$ and $2=1+1$. $\square$

### 2.3 Projection and Completion Equivalence

Fix $x\in V$ with $d(x)=r\in\{4,5\}$. Deleting $x$ from its $r$ incident blocks leaves $r$ pairwise disjoint quadruples $G_1,\dots,G_r$. Define

$$S=G_1\cup\cdots\cup G_r,\qquad H=V\setminus(S\cup\{x\}),$$

so $|S|=4r$ and $|H|=26-4r$. Removing the $r$ blocks through $x$ leaves $m=32-r$ remaining blocks (**rows**). Let $R_i=B_i\cap H$ and $h_i=|R_i|$. Since each row takes at most one point from each $G_j$, we have $5-r\le h_i\le 5$. Rows retain distinct indices $i\in\{1,\dots,m\}$ even when their $H$-intersections coincide.

**Lemma 2.2 (Projection–Completion Equivalence).** *Let $(R_1,\dots,R_m)$ be a tuple of $m=32-r$ subsets of $H$ ($|H|=26-4r$) in which each $z\in H$ occurs $d(z)$ times and each pair in $H$ lies in at most one $R_i$. Let $P_s\subseteq\{1,\dots,m\}$ be the row indices assigned to $s\in S$. Then $(R_1,\dots,R_m)$ extends to a valid $32$-block packing with $S$ as the neighbours of $x$ if and only if there exists $\{P_s:s\in S\}$ satisfying:*
1. $|P_s|=d(s)-1$ *for all $s\in S$, and $\{R_i:i\in P_s\}$ are pairwise disjoint;*
2. *each row $i$ lies in $P_s$ for exactly $5-h_i$ points $s\in S$, and $|P_s\cap P_t|\le 1$ for all distinct $s,t\in S$;*
3. *the $4r$ sets $\{P_s:s\in S\}$ partition into $r$ classes of size $4$ with pairwise disjoint sets within each class.*

*Proof.* Necessity: (1) avoids repeated $H$–$S$ pairs, (2) fills each row to size $5$ without repeating $S$-pairs, and (3) reflects that the $4$ points in each $G_j$ already co-occur in $G_j\cup\{x\}$. Sufficiency: place $s$ in rows $P_s$ and form $r$ blocks $C_j\cup\{x\}$ from the classes $C_j$ of (3); all pairs in $H$, $S$, $H\times S$, and with $x$ occur at most once across $m+r=32$ blocks of size $5$. $\square$

**Lemma 2.3 (Counting Constraints).** *Suppose $\{P_s:s\in S\}$ satisfies Conditions (1)–(3) of Lemma 2.2 (i.e., forms a valid $32$-block completion). By Condition (1), $t_s=\sum_{i\in P_s}h_i$ is the exact number of distinct points of $H$ met by $s$. By Conditions (1)–(3), any degree-$6$ point $s\in S$ meets $20$ distinct neighbours across its $5$ rows, at most $4r-4$ from the other $r-1$ quadruples, so $t_s\ge 24-4r$ ($t_s\ge 8$ in Branch A; $t_s\ge 4$ in Branch B; a degree-$5$ point in $S$ allows $t_s\ge 0$). Moreover, by Conditions (1)–(2), for each $z\in H$ the number of points in $S$ missing $z$ is exactly*

$$L_z=4r-\sum_{i:\,z\in R_i}(5-h_i).$$

---

## 3. Exclusion of the Degree-Four Case (Branch A)

Here $d(x)=4$, $|S|=16$, $|H|=10$, $m=28$, and every $z\in H$ has degree $6$. Since $z$ misses $x$ and one other point, uncovered pairs inside $H$ form a **matching** of size $k\in\{0,\dots,5\}$. Letting $n_j$ count rows with $h_i=j$ ($1\le h_i\le 5$), double counting gives $\sum h_i=60$, $\sum\binom{h_i}{2}=45-k$, $\sum 1=28$, whence

$$n_3+3n_4+6n_5=\sum_{i=1}^{28}\frac{(h_i-1)(h_i-2)}{2}=13-k. \tag{1}$$

Fixing the large intersections ($h_i\ge 3$) and the $k$-edge missing matching forces every uncovered non-matching pair to be a $2$-row, and singletons pad each point to multiplicity $6$. Writing $e_z\in\{0,1\}$ for matching incidence and $g_z=\sum_{i:z\in R_i,\,h_i\ge 3}(h_i-2)$, point $z$ has multiplicity $9-e_z-g_z$ after $2$-rows, requiring $e_z+g_z\ge 3$.

Two independent layout generators—`ten.cpp` (large intersections first) and `matching_first.cpp` (canonical $k$-matching first, pruning when remaining shortage exceeds $3(13-k-\sum\binom{h_i-1}{2})$, valid since $h(h-2)\le 3\binom{h-1}{2}$ for $h\in\{3,4,5\}$)—produce identical counts totaling **$66{,}254$** canonical $10$-point layouts. Two independent exact-cover solvers—`complete4.cpp` (bitset filtering) and `recheck.cpp` (list scanning with $\min \text{sizes}_i/\text{left}_i$ pivot and sequential $4$-colouring)—exhaust all $66{,}254$ layouts, find **$1{,}221$** terminal $16$-set selections ($2{,}686{,}810$ calls in `recheck.cpp`), and find **$0$** valid $4+4+4+4$ partitions:

| Missing pairs $k$ | 0 | 1 | 2 | 3 | 4 | 5 | Total |
|---|---:|---:|---:|---:|---:|---:|---:|
| Canonical $10$-point layouts | 126 | 2,339 | 14,742 | 30,466 | 17,282 | 1,299 | **66,254** |
| Terminal $16$-set selections | 205 | 1,014 | 0 | 2 | 0 | 0 | **1,221** |
| Valid $4+4+4+4$ partitions | 0 | 0 | 0 | 0 | 0 | 0 | **0** |

**Proposition 3.1.** *No $2$-$(27,5,1)$ packing of size $32$ contains a point of degree $4$.*

---

## 4. Exclusion of the Degree-Five Case (Branch B)

Let the two degree-$5$ points be $x,y$ and project from $x$: $|S|=20$, $|H|=6$, $m=27$, allowing $h_i=0$. When $y\in S$ (adjacent), all $6$ points in $H$ have degree $6$ and the missing graph on $H$ is a matching; when $y\in H$ (non-adjacent), the missing graph is a star centred at $y$ plus a disjoint matching on the remaining vertices. Modulo degree-preserving permutations ($S_5$ fixing $y=0$ if $y\in H$, and $S_6$ if $y\in S$), `six.py` classifies **$216$** orbit representatives ($177$ non-adjacent, $39$ adjacent). An independent edge-partition enumeration of $K_6$ (`cover_check.py`) confirms exact one-to-one agreement against all **$9{,}403+6{,}682=16{,}085$** labelled layouts:

| Case | $k=0$ | $k=1$ | $k=2$ | $k=3$ | $k=4$ | $k=5$ | Total | Labelled |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| Non-adjacent ($y\in H$) | 17 | 47 | 60 | 38 | 12 | 3 | **177** | 9,403 |
| Adjacent ($y\in S$) | 9 | 13 | 12 | 5 | 0 | 0 | **39** | 6,682 |

**Lemma 4.1 (Partial-Partition Bound).** *Suppose a partial selection includes $P_s$ of size $p_s\in\{4,5\}$ with $t_s=\sum_{i\in P_s}h_i$, and let $E_s=16-4p_s+t_s$. At most $E_s$ points $u\in S$ can lie outside $s$'s quadruple class while having $P_u\cap P_s=\varnothing$. Thus if $D_s$ already-selected sets other than $P_s$ are disjoint from $P_s$, then $P_s$ must have at least $m_s=\max(0,D_s-E_s)$ class-mates among the already-selected sets ($m_s\le 3$, and when $E_s=0$ all such sets are pairwise disjoint).*

*Proof.* $s$ meets $4p_s-t_s$ distinct points of $S$ in $P_s$, and $3$ other points of $S$ share its initial quadruple, leaving $19-(4p_s-t_s)-3=16-4p_s+t_s=E_s$ points outside $s$'s class that can avoid $P_s$. $\square$

Using `complete5.cpp` (with `feasible`/`boundedPartition` enforcing Lemma 4.1), all $216$ layouts are searched independently from scratch with no cutoffs, totaling **$1{,}545{,}363{,}867$** main search nodes and **$0$** survivors:

| $k$ | Non-adjacent nodes | Adjacent nodes |
|---:|---:|---:|
| 0 | 687,590,818 | 320,690,476 |
| 1 | 350,147,676 | 106,228,775 |
| 2 | 72,144,513 | 4,098,406 |
| 3 | 4,273,218 | 93,705 |
| 4 | 92,997 | — |
| 5 | 3,283 | — |
| **Total** | **1,114,252,505** | **431,111,362** |

An independent second C++17 solver (`verification/recheck5.cpp`, with exact rational ratio pivoting, independent stabilizer tracking disabling Rule 2 on $H$-miss-demand pivots, and an independent sequential $5$-colouring check `assign_class`) confirms $216/216$ exact candidate-count agreement, passes `recheck5 --selftest lower31.txt` ($2{,}000/2{,}000$ differential $5$-colouring checks and $13$-node recovery of a valid $31$-block packing from $8$ pre-seeded $S$-points), and excludes all layouts with $0$ survivors: **Tier 1** (`--max-sym-depth 5`, all $216$ cases): **$2{,}088{,}803{,}376$** nodes ($1{,}123{,}420{,}335$ non-adjacent, $965{,}383{,}041$ adjacent; `recheck5.log`); **Tier 2** (`--max-sym-depth 0`, all $58$ cases with $k\ge 3$ and zero $H$-automorphism pruning): **$19{,}171{,}753$** nodes (`recheck5_nosym_k3.log`). In addition, `verification/export_cnf.py` exports any Branch B case to symmetry-free DIMACS CNF for external SAT/DRAT verification.

**Proposition 4.2.** *No $2$-$(27,5,1)$ packing of size $32$ contains two points of degree $5$.*

Combining Section 2.1, Lemma 2.1, and Propositions 3.1 and 4.2 completes the proof of Theorem 1.1. $\square$

---

## 5. Soundness of Canonicalization and Dynamic Symmetry Breaking

- **Proposition 5.1 (Canonicalization, `canonical.hpp`).** *`RowOrder::search` places rows by an isomorphism-invariant signature (column degrees and pairwise size-$2$ row overlaps), refines column cells into ones and zeros, explores all tied branches, and takes the lexicographically largest row matrix. Every key arises from an explicit row–column permutation, so equal keys guarantee isomorphism and layer-by-layer extension loses no layout.*
- **Proposition 5.2 (Dynamic Symmetry Breaking, `complete5.cpp`).** *Let $\Pi=(P_0,\dots,P_{19})$ be the unpruned solution path with lexicographically minimal `slots`-index sequence among all valid completions. Its survival under Rules 1–2 follows from three exact properties:*
  1. *(Ordering & cardinality)* `build()` emits all $4$-row candidates before $5$-row candidates in strictly increasing row-index order, so `slots`-index order on equal-cardinality masks coincides with lowest-differing-bit lexicographical order (`((A^B)&-(A^B))&A != 0`), matching `active` bitset traversal in `dfs` and mask comparisons in `earlier`/`representative`, while every row bijection preserves cardinality (`special`).
  2. *(Constraint & pivot invariance)* Any admissible $\sigma$ at step $d$ preserves $h_{\sigma(i)}=h_i$ and $P_0,\dots,P_{d-1}$ as sets. Rule 1 (`earlier`) swaps only unpivoted rows with identical $H$-mask and incidence history (preserving all row pivots, all $L_z$, and `special`); Rule 2 (`stabilizer` + `representative`) is active only when `!(frozen >> 30)` (no $H$-miss-demand pivot $27\le p\le 32$ used through step $d$), fixes all past and current row pivots ($p<27$), and preserves `special` ($p=33$). Thus $\sigma$ fixes the step-$d$ pivot and all prior pivots.
  3. *(Prefix determinism & sibling safety)* By induction on $t\le d$, any path $\Pi'$ sharing prefix $P_0,\dots,P_{t-1}$ with $\Pi$ has identical unpruned state $(\texttt{active}_t,\texttt{need}_t,\texttt{cont}_t)$ and identical $\texttt{pivot}_t$. If $\Pi'=\Pi(\sigma(\mathcal{S}))$ differs before $d$, it is strictly smaller at that first $t<d$. Otherwise $\texttt{active}_d$ and $\texttt{pivot}_d$ agree; moreover $\sigma(P_d)$ cannot have been removed by sibling deletion at any $t<d$ (else $\sigma(P_d)\in\sigma(\mathcal{S})$ would have beaten $P_t$ at step $t$), so $\sigma(P_d)\in\texttt{active}_d$ hits $\texttt{pivot}_d$ with $\mathrm{idx}(\sigma(P_d))<\mathrm{idx}(P_d)$, forcing $\Pi'<\Pi$ at step $d$—contradicting the minimality of $\Pi$.

---

## 6. Additional Structural Obstructions for Near-Optimal Packings

Independently of the general degree-$5$ exclusion, earlier structural investigations establish three sharp obstructions for hypothetical $32$-block packings and near-optimal configurations:

- **Theorem 6.1 (Trivial Automorphism Group).** *Any hypothetical $2$-$(27,5,1)$ packing $\mathcal{B}$ of size $32$ has $\mathrm{Aut}(\mathcal{B})=\{1\}$.*  
  *Proof summary.* By Cauchy's theorem, prime-order automorphisms $p$ are excluded case by case: $p\ge 7$ forces all $27$ points fixed via degree-$6$ collinearity expansion; $p=3$ ($3\mid f>0$) is excluded by fixed-block degree-sum bounds across $f\in\{3,6,\dots,24\}$; $p=5$ excludes $f\ge 12$ (a degree-$6$ fixed point would require $24$ other fixed points), excludes $f=7$ because the $7$ fixed points have degree sum $\ge 7\cdot 6-2=40$ whereas at most one all-fixed block can exist (any two $5$-subsets of a $7$-set intersect in $\ge 3$ points) and each of the remaining $31$ blocks hits at most one fixed point (degree sum $\le 5+31=36<40$, or equivalently all $7$ fixed points retain non-zero degree $\ge 3$ outside the unique all-fixed block divisible by $5$, forcing $7$ disjoint $5$-orbits and $35>32$ blocks), and excludes $f=2$ across $14$ parameter tables; $p=2$ excludes $f\ge 9$ analytically, $f=7$ across $23$ fixed-block layouts ($21{,}420$ labelled), and $f\in\{1,3,5\}$ via quotient-row enumeration ($1,3,6$ sign matrices, each refuted by an explicit $9$-equation $\mathbb{F}_2$-parity contradiction `0 = 1 (mod 2)` in `odd-xor.txt`).

- **Theorem 6.2 (Sharp Pair-Coverage Bound near $\mathrm{AG}(2,5)$).** *Any $32$ quintuples on $27$ points retaining at least $19$ lines of $\mathrm{AG}(2,5)$ on $25$ points cover at most $318$ distinct pairs (at least $2$ repetitions), and $318$ is achieved by an explicit $32$-block family retaining $21$ affine lines.*  
  *Proof summary.* The explicit $32$-block family listed in Appendix B retains $21$ affine lines (blocks $1$–$21$) and achieves $318$ distinct pairs with degree sequence $(6^{25},5^2)$ (block $32$, $\{3,5,6,8,17\}$, repeats only $(3,8)$ with block $19$ and $(5,17)$ with block $16$; deleting block $32$ gives a valid $31$-block packing). Any $32$-block family with $\le 1$ repetition yields a valid $31$-block packing upon deleting one non-line block, leaving deficit $7$; exhausting all $9{,}728$ affine-equivalence classes of $m\le 11$ line deletions ($107{,}636{,}402$ subsets) and all $\le\binom{7}{5}=21$ extra blocks rules out $<2$ repetitions (`affine_one.cpp`).

- **Proposition 6.3 (Overlap Exclusions).** *No $32$-block packing can share $\ge 22$ blocks with the Aw–Chee–Ling $31$-code (verified across all $\sum_{k=0}^9\binom{31}{k}=31{,}621{,}024$ deletions in `overlap.cpp`), nor $\ge 18$ lines with $\mathrm{AG}(2,5)$ (`affine_overlap.cpp`).*

---

## 7. Reproducibility and Trust Boundary

All verification files, logs, manuscript sources, and structural-obstruction witnesses are hosted at `https://github.com/huqingzhen8-lgtm/constant-weight-code-a27-8-5`. Computations use exact integer and bitset operations with zero floating-point arithmetic, packaged into the core $14$-file suite (`verification/`) plus a $6$-file supplementary Branch B verification and SAT-export suite. Under Python 3.10+ and `clang++`/`g++` (`-std=c++17`), `check.py --lower`, `check.py --classify`, `check.py --case <id>`, and `check.py --jobs 4` reproduce every claim and bit-exact log in `replay.log` and `complete5.log`, while `python3.13 recheck5_all.py --jobs 8` compiles and runs `--selftest`, Tier 2 (`58/58` $k\ge 3$ cases at `--max-sym-depth 0`), and Tier 1 (`216/216` cases at `--max-sym-depth 5`), and `python3.13 export_cnf.py <case_id>` generates pure DIMACS CNF instances. Every stage now has dual independent C++/Python implementations, though independent third-party replay, SAT/DRAT certification, or Lean 4 / Coq formalization of Lemma 2.2's reduction remains valuable.

Supplementary Branch B SHA-256 digests (`verification/`): `recheck5.cpp` (`b17dcbc4a5b5461a4370f61eec71cd1385c04db0da8f8aa5c8a18d17bbd8d0ef`), `recheck5_all.py` (`3cc7faa9897a65d19ad8778cdd97a4c0ead846b2a51cc13619cd7b1623b89700`), `recheck5.log` (`bbeb91ebafa96f877d4e192e21c07929da8321b2febe2046fc970a71f6ab0f69`), `recheck5_nosym_k3.log` (`d95c5c213d432ec91b924f5d9a13a3ba3a04b07fe7d87a32f942abaef974fb63`), `recheck5_selftest.log` (`ca3647318533b552a4df72b4fb3e5e53e0f692d97755e65a3e0b46732a2ea126`), `export_cnf.py` (`a76bbf022037988b950a4416548b6aa9f2a1e3e116d8e514f9072240566742f2`).

---

## References

1. E. Agrell, A. Vardy, and K. Zeger, *Upper bounds for constant weight codes*, IEEE Trans. Inform. Theory **46** (2000), 2373–2395.
2. H. K. Aw, Y. M. Chee, and A. C. H. Ling, *Six new constant weight binary codes*, Ars Combin. **67** (2003), 313–318.
3. A. E. Brouwer, *Bounds on $A(n,d,w)$*, online tables of binary constant-weight codes, `https://aeb.win.tue.nl/codes/Andw.html#d8` (checked Dec. 10, 2026).
4. A. E. Brouwer, J. B. Shearer, N. J. A. Sloane, and W. D. Smith, *A new table of constant weight codes*, IEEE Trans. Inform. Theory **36** (1990), 1334–1380.
5. S. M. Johnson, *A new upper bound for error-correcting codes*, IRE Trans. Inform. Theory **8** (1962), 203–207.
6. R. C. Mullin and J. Yin, *On packings of pairs by quintuples: $v \equiv 3, 9$ or $17 \pmod{20}$*, Ars Combin. **35** (1993), 161–171.
7. J. Schönheim, *On maximal systems of $k$-tuples*, Studia Sci. Math. Hungar. **1** (1966), 363–368.
8. D. R. Stinson, R. Wei, and J. Yin, *Packings*, in *Handbook of Combinatorial Designs*, 2nd ed., CRC Press, 2007, pp. 550–556.
9. J. Yin, *Packing pairs by quintuples: the case $v\equiv 0\pmod 4$*, Appl. Math. J. Chinese Univ. Ser. B **9** (1994), 401–404.

---

## Appendix A. The 31-Block Aw–Chee–Ling Code

Archived in `verification/lower31.txt`:

| # | Quintuple | # | Quintuple |
|---:|:---|---:|:---|
| 1 | `5, 8, 14, 25, 27` | 17 | `6, 13, 16, 19, 25` |
| 2 | `3, 7, 10, 21, 25` | 18 | `5, 6, 12, 17, 21` |
| 3 | `3, 8, 13, 17, 24` | 19 | `4, 6, 18, 24, 26` |
| 4 | `7, 12, 14, 20, 24` | 20 | `3, 6, 15, 20, 23` |
| 5 | `3, 9, 14, 19, 26` | 21 | `2, 9, 16, 21, 24` |
| 6 | `5, 7, 16, 23, 26` | 22 | `2, 13, 20, 26, 27` |
| 7 | `4, 7, 17, 19, 22` | 23 | `2, 8, 12, 19, 23` |
| 8 | `4, 8, 10, 16, 20` | 24 | `2, 7, 11, 15, 18` |
| 9 | `4, 13, 14, 21, 23` | 25 | `2, 6, 10, 14, 22` |
| 10 | `5, 9, 13, 18, 22` | 26 | `1, 22, 23, 24, 25` |
| 11 | `10, 17, 18, 23, 27` | 27 | `1, 18, 19, 20, 21` |
| 12 | `5, 10, 15, 19, 24` | 28 | `1, 14, 15, 16, 17` |
| 13 | `8, 15, 21, 22, 26` | 29 | `1, 10, 11, 12, 13` |
| 14 | `4, 9, 12, 15, 27` | 30 | `1, 6, 7, 8, 9` |
| 15 | `3, 11, 16, 22, 27` | 31 | `1, 2, 3, 4, 5` |
| 16 | `9, 11, 17, 20, 25` | | |

---

## Appendix B. The 32-Block 318-Pair Configuration Near $\mathrm{AG}(2,5)$

Blocks $1$–$21$ are affine lines of $\mathrm{AG}(2,5)$ under $(x,y)\mapsto 1+x+5y$; blocks $1$–$31$ form a valid $31$-block packing; block $32$ repeats only $(3,8)$ (block $19$) and $(5,17)$ (block $16$), covering $318$ distinct pairs with degree sequence $(6^{25},5^2)$:

| # | Quintuple | Role | # | Quintuple | Role |
|---:|:---|:---|---:|:---|:---|
| 1 | `11, 12, 13, 14, 15` | `AG(2,5)` line | 17 | `1, 6, 11, 16, 21` | `AG(2,5)` line |
| 2 | `21, 22, 23, 24, 25` | `AG(2,5)` line | 18 | `2, 7, 12, 17, 22` | `AG(2,5)` line |
| 3 | `1, 7, 13, 19, 25` | `AG(2,5)` line | 19 | `3, 8, 13, 18, 23` | `AG(2,5)` line |
| 4 | `3, 9, 15, 16, 22` | `AG(2,5)` line | 20 | `4, 9, 14, 19, 24` | `AG(2,5)` line |
| 5 | `2, 8, 14, 20, 21` | `AG(2,5)` line | 21 | `5, 10, 15, 20, 25` | `AG(2,5)` line |
| 6 | `1, 9, 12, 20, 23` | `AG(2,5)` line | 22 | `3, 14, 25, 26, 27` | External pair |
| 7 | `2, 10, 13, 16, 24` | `AG(2,5)` line | 23 | `8, 10, 11, 22, 27` | External point 27 |
| 8 | `4, 7, 15, 18, 21` | `AG(2,5)` line | 24 | `1, 10, 14, 17, 18` | Non-line in `[1..25]` |
| 9 | `4, 6, 13, 20, 22` | `AG(2,5)` line | 25 | `6, 12, 18, 24, 27` | External point 27 |
| 10 | `2, 9, 11, 18, 25` | `AG(2,5)` line | 26 | `5, 18, 19, 22, 26` | External point 26 |
| 11 | `5, 7, 14, 16, 23` | `AG(2,5)` line | 27 | `1, 8, 15, 24, 26` | External point 26 |
| 12 | `3, 10, 12, 19, 21` | `AG(2,5)` line | 28 | `6, 7, 9, 10, 26` | External point 26 |
| 13 | `2, 6, 15, 19, 23` | `AG(2,5)` line | 29 | `4, 11, 17, 23, 26` | External point 26 |
| 14 | `3, 7, 11, 20, 24` | `AG(2,5)` line | 30 | `1, 2, 4, 5, 27` | External point 27 |
| 15 | `4, 8, 12, 16, 25` | `AG(2,5)` line | 31 | `16, 17, 19, 20, 27` | External point 27 |
| 16 | `5, 9, 13, 17, 21` | `AG(2,5)` line | 32 | `3, 5, 6, 8, 17` | Repeats `(3,8), (5,17)` |
