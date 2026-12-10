# Exact Determination of $A(27, 8, 5) = 31$

Computer-assisted proof, bilingual proof PDFs (Chinese & English), full mathematical manuscript, and reproducible C++17 / Python verification package establishing **$A(27, 8, 5) = D(27, 5, 2) = 31$**.

> **Theorem.** Let $V$ be a $27$-element set and let $\mathcal{B}$ be a family of $5$-element subsets of $V$. If $|B \cap B'| \le 1$ for all distinct $B, B' \in \mathcal{B}$, then $|\mathcal{B}| \le 31$, and equality is achieved by the 31-block Aw–Chee–Ling (2003) construction. Equivalently,
> $$A(27, 8, 5) = D(27, 5, 2) = 31.$$

> **Corollary (Johnson-Bound Cascade).** By single-coordinate shortening,
> $$A(28, 8, 6) \le \left\lfloor\frac{28}{6} A(27, 8, 5)\right\rfloor = \left\lfloor\frac{28 \cdot 31}{6}\right\rfloor = 144,$$
> tightening Brouwer's table entry for $A(28, 8, 6)$ from `132–149` to **`132–144`**, and lowering the induced bound for $A(29, 8, 7)$ from `617` to **`596`**.

---

## Mathematical Significance

1. **Closes a 23-year-old open parameter:** Aw, Chee, and Ling (*Ars Combinatoria* 67, 2003) established $A(27, 8, 5) \ge 31$ (improving BSSS 1990's $\ge 30$), while the Johnson–Schönheim bound gives $\lfloor \frac{27}{5} \lfloor \frac{26}{4} \rfloor \rfloor = 32$.
2. **Last unresolved entry for $n \le 28, d = 8, w = 5$:** In [Brouwer's constant-weight code tables](https://aeb.win.tue.nl/codes/Andw.html#d8), $A(n, 8, 5)$ is exact for all $n \le 26$ and for $n = 28$ ($A(28, 8, 5) = 33$). Thus $n = 27$ (`31^ACL–32`) was the sole remaining open entry for $n \le 28$ and the smallest open length for packing pairs by quintuples ($D(n, 5, 2)$).
3. **Symmetry-free projection–completion proof:** Rather than assuming any automorphism group, projecting from a low-degree point $x$ ($d(x) \in \{4, 5\}$) onto its non-neighbours $H$ ($|H| \in \{10, 6\}$) yields a complete classification of all possible residual layouts, followed by exact zero-floating-point search with sound partial-partition pruning and dynamic symmetry breaking.

---

## Repository Structure

| Path | Description |
|---|---|
| [`paper/A27_8_5_Paper.pdf`](paper/A27_8_5_Paper.pdf) | Full submission-ready English mathematical manuscript (14 pages), including Theorems 1.1, 6.1, 6.2, Corollary 1.2, and full soundness proofs |
| [`paper/A27_8_5_Paper.tex`](paper/A27_8_5_Paper.tex) | Portable LaTeX source for the paper (`tectonic` / `pdflatex`) |
| [`paper/A27_8_5_Paper.md`](paper/A27_8_5_Paper.md) | Markdown text edition of the full mathematical paper |
| [`proof/A27_8_5_Proof_ZH.pdf`](proof/A27_8_5_Proof_ZH.pdf) | 中文版完整证明文件（10 页，含下界构造、投影补全引理、两分支排除、完备性证明与复算指南） |
| [`proof/A27_8_5_Proof_EN.pdf`](proof/A27_8_5_Proof_EN.pdf) | English Proof Document (10 pages, complete counterpart of the Chinese proof) |
| [`proof/A27_8_5_Proof_ZH.tex`](proof/A27_8_5_Proof_ZH.tex) / [`A27_8_5_Proof_EN.tex`](proof/A27_8_5_Proof_EN.tex) | LaTeX sources for the Chinese (`xeCJK`) and English proof PDFs |
| [`proof/27点五元组装填数为31-计算机辅助证明.md`](proof/27点五元组装填数为31-计算机辅助证明.md) | Original single-file Chinese Markdown proof with all 14 embedded verification files and SHA-256 extractor |
| [`verification/`](verification/) | Self-contained 14-file C++17 + Python 3.10+ core suite (`check.py`, `complete4.cpp`, `recheck.cpp`, `complete5.cpp`, `six.py`, `cover_check.py`, etc.) + 6-file independent Branch B & CNF suite (`recheck5.cpp`, `recheck5_all.py`, `export_cnf.py`, logs) |
| [`research_archive/`](research_archive/) | Exploratory research logs and scripts (trivial automorphism group proof, `AG(2,5)` pair-coverage bound `318`, overlap exclusions, local search) |

---

## Proof Summary & Trust Boundary

| Component | Scope | Method & Cross-Check | Result |
|---|---|---|---|
| Lower bound ($A \ge 31$) | 31 codewords | Direct pair uniqueness check (`check.py --lower`) | **310** distinct pairs |
| Branch A ($d(x)=4$, $|H|=10$) | 66,254 canonical layouts | Dual generators (`ten.cpp`, `matching_first.cpp`) & dual solvers (`complete4.cpp`, `recheck.cpp`) | **1,221** terminal selections, **0** $4+4+4+4$ partitions |
| Branch B classification ($d(x)=5$, $|H|=6$) | 216 orbits ($177 + 39$) | `six.py` verified against full $K_6$ edge-partition (`cover_check.py`) | **16,085** labelled layouts ($9{,}403 + 6{,}682$) |
| Branch B search | All 216 layouts | `complete5.cpp` (matches `complete5.log` bit-for-bit) **&** independent second solver `recheck5.cpp` (`recheck5.log`) + zero-symmetry Tier 2 on all 58 $k\ge 3$ cases (`recheck5_nosym_k3.log`) | **1,545,363,867** nodes (`complete5`) / **2,088,803,376** nodes (`recheck5` Tier 1) / **19,171,753** nodes (`recheck5` Tier 2, `sym=0`), **0** survivors |
| Branch B solver sanity & SAT export | Self-test + CNF bridge | `recheck5 --selftest lower31.txt` (differential 5-colouring + positive-control 31-block recovery) & `export_cnf.py` (symmetry-free DIMACS CNF) | **2,000/2,000** colouring matches; valid **31-block** recovery in **13** nodes; pure CNF exported (e.g. Case 176: 568,657 vars, 1,237,069 clauses) |

> **Trust Boundary:** Every mathematical and computational stage now has dual independent C++/Python implementations: lower bound (`check.py --lower`), Branch A (`ten.cpp` vs `matching_first.cpp`; `complete4.cpp` vs `recheck.cpp`), Branch B classification (`six.py` vs `cover_check.py`), and Branch B exhaustive search (`complete5.cpp` vs `recheck5.cpp`, plus zero-symmetry exhaustion on all $k\ge 3$ cases and a positive-control 31-block recovery self-test). Both Branch B solvers are author-written C++17 implementations sharing Lemma 2.2's reduction, so external SAT/DRAT certification (via `export_cnf.py`) or formalization in Lean 4 / Coq remains welcome.

---

## Reproducing the Verification

Requires **Python 3.10+** (for `int.bit_count()`; run without `-O` so assertions remain active) and a **C++17 compiler** (`clang++` or `g++`):

```bash
cd verification
python3.13 check.py --lower       # Verify 31-block code and 310 distinct pairs (< 1s)
python3.13 check.py --classify    # Run both Branch A solvers + Branch B cover check (~20s)
python3.13 check.py --case 174    # Fast single Branch B case (3,280 nodes, < 1s)
python3.13 check.py --case 179    # Largest single Branch B case (106,442,862 nodes)
python3.13 check.py --jobs 4      # Full parallel replay of all 216 Branch B cases (complete5.cpp)
python3.13 recheck5_all.py --jobs 8  # Compile & run recheck5 --selftest + Tier 2 (k>=3, sym=0) + Tier 1 (all 216)
python3.13 export_cnf.py 176 -o case176.cnf  # Export symmetry-free DIMACS CNF for external SAT/DRAT
```

---

## SHA-256 Manifest (`verification/`)

| File | SHA-256 |
|---|---|
| `check.py` | `5d64ffc38c7fa8d7d320966ba60d46ccee3d77d48aa91187b64fd8d4043c7bab` |
| `exhaust.py` | `7ef49f3b92010ba307418f3036e3b6ec5d932384011c3f09f94bf6461015eb7d` |
| `lower31.txt` | `3cb820fb6ee49e077a10a1de771dc2653a700c8b0727b679471e8918183cfd68` |
| `ten.cpp` | `20ee28fb836bdb05ae82926105ee78efe8496794cc5705d34b072ff48940d7c6` |
| `matching_first.cpp` | `84e35a768c1707cae10c2ecf1af7666294f0a930ae94c0d98f003608d605ee68` |
| `canonical.hpp` | `f6da2d8f8a37bd1baedf9450778f7b6aaaa2bd2a45f316f2a20087801917ed1e` |
| `complete4.cpp` | `db47a4c07667e2075788f62f62a1a8c08b19ef50f3e33377a4e05196493d0420` |
| `recheck.cpp` | `2100762a44dbb2f908ef5f07285a800bdd630894ddc098a0a2fbe4d1678fda78` |
| `six.py` | `07281f30129458bd2e11e896deb23e06577d20973fd118187fb61fb6e65e0ee6` |
| `cover_check.py` | `cc0cfadfa9914d837b3cdbbc9b3dbbb06cf59e0b1c81c0b0593bda57d0d772ca` |
| `complete5.cpp` | `7fd1ab5c8687d00e534bdef288a8dd0282e5f521d3a00008c226a7c02d21a22a` |
| `six.txt` | `a49aed3ce701a442d29f6030de91a4ef5656767ec27d147e4356a7963726b4c1` |
| `complete5.log` | `cf58db290958eccc2d125031bfb67990228ea701e72a1f8a4c78e7ef9fca50e6` |
| `replay.log` | `b6c83569b382358712c0fc41b77fd71423e0c461f4e556db6d75c675f5ac0aff` |

### Supplementary Independent Branch B & SAT-Export Files (`verification/`)

| File | SHA-256 |
|---|---|
| `recheck5.cpp` | `b17dcbc4a5b5461a4370f61eec71cd1385c04db0da8f8aa5c8a18d17bbd8d0ef` |
| `recheck5_all.py` | `3cc7faa9897a65d19ad8778cdd97a4c0ead846b2a51cc13619cd7b1623b89700` |
| `recheck5.log` | `bbeb91ebafa96f877d4e192e21c07929da8321b2febe2046fc970a71f6ab0f69` |
| `recheck5_nosym_k3.log` | `d95c5c213d432ec91b924f5d9a13a3ba3a04b07fe7d87a32f942abaef974fb63` |
| `recheck5_selftest.log` | `ca3647318533b552a4df72b4fb3e5e53e0f692d97755e65a3e0b46732a2ea126` |
| `export_cnf.py` | `a76bbf022037988b950a4416548b6aa9f2a1e3e116d8e514f9072240566742f2` |

## License

MIT License — see [`LICENSE`](LICENSE).
