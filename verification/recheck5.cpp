// Independent second verifier for Branch B (two degree-5 points) of A(27,8,5)=31.
// Architectural differences from complete5.cpp:
//   1. Parameterized H-automorphism symmetry depth (--max-sym-depth D, default 5;
//      D=0 disables all H-automorphism pruning completely).
//   2. Exact-rational ratio pivot selection (cnt / need[i] via cross-multiplication,
//      never hardcoding pivot 33).
//   3. Independent sequential 5-class colouring checker (assign_class) instead of
//      clique-based boundedPartition.
//   4. Built-in positive-control self-test (--selftest lower31.txt) verifying both
//      recovery of a valid 31-block packing from the ACL construction and 2,000-trial
//      differential testing of assign_class against brute-force 5-colouring.
#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using u32 = uint32_t;
using u64 = uint64_t;

static inline int pop32(u32 x) { return __builtin_popcount(x); }
static inline int ctz32(u32 x) { return __builtin_ctz(x); }
static inline int ctz64(u64 x) { return __builtin_ctzll(x); }
static inline int pop64(u64 x) { return __builtin_popcountll(x); }

constexpr int MAX_WORDS = 200;
using BitVec = std::array<u64, MAX_WORDS>;

struct Recheck5 {
    int num_rows = 27;          // 27 for Branch B, 26 for --selftest
    int num_vars = 34;          // num_rows + 6 H-miss demands + extra size demands
    int max_s_points = 20;      // 20 neighbours of x
    bool is_selftest = false;
    int max_sym_depth = 5;

    std::vector<u32> h;         // H-projection masks (size num_rows)
    std::vector<int> need;      // remaining demand per constraint
    std::vector<int> occ_hist;  // bitmask of depths at which each row was used
    std::vector<u32> chosen;    // selected row masks at depths 0..depth-1
    std::vector<u32> adj_mat;   // incremental overlap adjacency bitmask among chosen[0..depth]
    std::vector<int> min_mates; // Lemma 4.1 minimum same-class mates
    std::vector<int> extra_vec; // E_s = 16 - 4*|P_s| + t_s
    std::vector<int> labels;    // assigned class 0..4 for each chosen set

    // Candidate representation: bitmask up to 36 constraints (fits in u64)
    struct Cand {
        u32 rows;
        u32 covered_h;
        u64 demand_mask;
        int len;
    };
    std::vector<Cand> cands;
    int num_words = 0;
    std::vector<BitVec> col_bits;
    std::vector<BitVec> clash;

    u64 nodes = 0;
    u64 leaves = 0;

    // Group symmetries of H (used only for depth < max_sym_depth when !h_miss_pivoted)
    using Perm = std::array<int, 27>;
    std::vector<Perm> h_row_perms;
    int exception_adj = 0;

    void build_row_perms() {
        h_row_perms.clear();
        std::array<int, 6> p{0, 1, 2, 3, 4, 5};
        do {
            if (!exception_adj && p[0] != 0) continue;
            Perm perm{};
            u32 used = 0;
            bool ok = true, moved = false;
            for (int i = 0; i < num_rows; ++i) {
                u32 img = 0;
                for (u32 s = h[i]; s; s &= s - 1) img |= 1u << p[ctz32(s)];
                int j = 0;
                while (j < num_rows && (h[j] != img || ((used >> j) & 1u))) ++j;
                if (j == num_rows) { ok = false; break; }
                perm[i] = j;
                used |= 1u << j;
                moved |= (i != j);
            }
            if (ok && moved) h_row_perms.push_back(perm);
        } while (std::next_permutation(p.begin(), p.end()));
    }

    void build_stabilizer(std::vector<Perm>& maps, u32 frozen_rows) const {
        maps.clear();
        for (const auto& perm : h_row_perms) {
            Perm q{};
            u32 used = 0;
            bool ok = true;
            for (int i = 0; i < num_rows; ++i) {
                int j = perm[i];
                if (h[j] == h[i]) {
                    j = i;
                } else {
                    if ((frozen_rows >> i) & 1u) { ok = false; break; }
                    while (j > 0 && h[j - 1] == h[perm[i]]) --j;
                    while (j < num_rows && h[j] == h[perm[i]] &&
                           (((frozen_rows >> j) & 1u) || ((used >> j) & 1u) ||
                            occ_hist[i] != occ_hist[j])) {
                        ++j;
                    }
                    if (j == num_rows || h[j] != h[perm[i]]) { ok = false; break; }
                }
                q[i] = j;
                used |= (1u << j);
            }
            if (ok) maps.push_back(q);
        }
    }

    bool is_canon_stabilizer(u32 r, const std::vector<Perm>& maps) const {
        for (const auto& q : maps) {
            u32 img = 0;
            for (u32 s = r; s; s &= s - 1) img |= 1u << q[ctz32(s)];
            u32 diff = r ^ img;
            if (diff && ((diff & -diff) & img)) return false;
        }
        return true;
    }

    // Generate all valid row-subsets of size `len`
    void gen_cands(int start, int rem_len, u32 rows, u32 covered, u32 must_h,
                   int min_t, int extra_id, int fixed_len) {
        if (rem_len == 0) {
            if ((covered & must_h) != must_h) return;
            if (pop32(covered) < min_t) return;
            u64 dm = static_cast<u64>(rows) | (static_cast<u64>(63u ^ covered) << num_rows);
            if (extra_id >= 0) dm |= (1ULL << extra_id);
            cands.push_back({rows, covered, dm, fixed_len});
            return;
        }
        for (int i = start; i + rem_len <= num_rows; ++i) {
            if (need[i] > 0 && !(h[i] & covered)) {
                gen_cands(i + 1, rem_len - 1, rows | (1u << i), covered | h[i],
                          must_h, min_t, extra_id, fixed_len);
            }
        }
    }

    // Independent sequential 5-class partition checker.
    // Assigns vertices in order `order[0..n-1]` into <= 5 pairwise-disjoint classes
    // of size <= 4, verifying every vertex i has at least min_mates[i] class-mates.
    std::array<int, 20> order{};
    int ord_n = 0;
    u32 grp_rows[5]{};
    int grp_size[5]{};
    u32 grp_members[5]{};
    int cls_of[20]{};

    bool assign_class(int step, int opened) {
        if (step == ord_n) {
            for (int c = 0; c < opened; ++c) {
                for (u32 m = grp_members[c]; m; m &= m - 1) {
                    if (grp_size[c] - 1 < min_mates[ctz32(m)]) return false;
                }
            }
            for (int i = 0; i < ord_n; ++i) labels[i] = cls_of[i];
            return true;
        }
        // Check that every already-open class can still reach its required mate count
        for (int c = 0; c < opened; ++c) {
            int req = 1;
            for (u32 m = grp_members[c]; m; m &= m - 1) {
                req = std::max(req, 1 + min_mates[ctz32(m)]);
            }
            if (grp_size[c] < req) {
                int avail = 0;
                for (int s = step; s < ord_n; ++s) {
                    if ((grp_rows[c] & chosen[order[s]]) == 0) ++avail;
                }
                if (grp_size[c] + avail < req) return false;
            }
        }
        int v = order[step];
        u32 rv = chosen[v];
        for (int c = 0; c < opened; ++c) {
            if (grp_size[c] >= 4 || (grp_rows[c] & rv) != 0) continue;
            u32 old_rows = grp_rows[c];
            u32 old_mem = grp_members[c];
            grp_rows[c] |= rv;
            grp_members[c] |= (1u << v);
            ++grp_size[c];
            cls_of[v] = c;
            if (assign_class(step + 1, opened)) return true;
            grp_rows[c] = old_rows;
            grp_members[c] = old_mem;
            --grp_size[c];
        }
        if (opened < 5) {
            grp_rows[opened] = rv;
            grp_members[opened] = (1u << v);
            grp_size[opened] = 1;
            cls_of[v] = opened;
            if (assign_class(step + 1, opened + 1)) return true;
            grp_rows[opened] = 0;
            grp_members[opened] = 0;
            grp_size[opened] = 0;
        }
        return false;
    }

    bool check_partial_partition(int depth) {
        int n = depth + 1;
        u32 all_mask = (1u << n) - 1u;
        bool any_mm = false;
        for (int i = 0; i < n; ++i) {
            u32 mates = all_mask & ~adj_mat[i] & ~(1u << i);
            int mm = std::max(0, pop32(mates) - extra_vec[i]);
            if (mm > 3) return false;
            min_mates[i] = mm;
            if (mm) any_mm = true;
            // If E_i == 0, every disjoint chosen set must be in i's class,
            // hence all such sets must be pairwise disjoint.
            if (extra_vec[i] == 0) {
                for (u32 s = mates; s; s &= s - 1) {
                    if (adj_mat[ctz32(s)] & mates) return false;
                }
            }
        }
        if (!any_mm && n <= 5) return true;
        ord_n = n;
        for (int i = 0; i < n; ++i) {
            order[i] = i;
            int j = i;
            while (j > 0 && min_mates[order[j]] > min_mates[order[j - 1]]) {
                std::swap(order[j], order[j - 1]);
                --j;
            }
        }
        for (int c = 0; c < 5; ++c) { grp_rows[c] = 0; grp_size[c] = 0; grp_members[c] = 0; }
        return assign_class(0, 0);
    }

    bool dfs(BitVec& active, int depth, int cont, u32 frozen_rows, bool h_miss_pivoted) {
        ++nodes;
        if (depth == max_s_points) {
            for (int v = 0; v < num_vars; ++v) {
                if (need[v] != 0) throw std::logic_error("unsatisfied demand at leaf");
            }
            ++leaves;
            return check_partial_partition(depth - 1);
        }

        // Different pivot heuristic from complete5.cpp:
        // Exact rational ratio minimization (cnt / need[i]) via cross-multiplication,
        // tie-breaking on larger need[i] (never hardcoding pivot 33).
        int pivot = cont;
        int pivot_cnt = 999999;
        int pivot_need = 1;
        for (int i = 0; i < num_vars; ++i) {
            if (need[i] <= 0) continue;
            int cnt = 0;
            for (int w = 0; w < num_words; ++w) cnt += pop64(active[w] & col_bits[i][w]);
            if (cnt < need[i]) return false;
            if (cont >= 0) {
                if (i == cont) { pivot_cnt = cnt; pivot_need = need[i]; }
            } else {
                long long lhs = 1LL * cnt * pivot_need;
                long long rhs = 1LL * pivot_cnt * need[i];
                if (pivot < 0 || lhs < rhs || (lhs == rhs && need[i] > pivot_need)) {
                    pivot = i;
                    pivot_cnt = cnt;
                    pivot_need = need[i];
                }
            }
        }
        if (pivot < 0) throw std::logic_error("missing pivot");
        if (pivot < num_rows) frozen_rows |= (1u << pivot);
        else if (pivot < num_rows + 6) h_miss_pivoted = true;

        std::vector<Perm> maps;
        if (depth < max_sym_depth && !h_miss_pivoted) build_stabilizer(maps, frozen_rows);

        // Rule 1 (identical unpivoted rows with identical incidence history)
        std::array<u32, 27> earlier{};
        for (int i = 1; i < num_rows; ++i) {
            if ((frozen_rows >> i) & 1u) continue;
            for (int j = i - 1; j >= 0 && h[j] == h[i]; --j) {
                if (!((frozen_rows >> j) & 1u) && occ_hist[i] == occ_hist[j]) {
                    earlier[i] = 1u << j;
                    break;
                }
            }
        }

        for (int w = 0; w < num_words; ++w) {
            u64 opts = active[w] & col_bits[pivot][w];
            while (opts) {
                if (pivot_cnt-- < need[pivot]) return false;
                int b = ctz64(opts);
                opts &= opts - 1;
                int cid = 64 * w + b;
                active[w] ^= (1ULL << b);

                const Cand& cd = cands[cid];
                u32 r = cd.rows;

                bool ok_row = true;
                for (u32 m = r; m; m &= m - 1) {
                    if (earlier[ctz32(m)] & ~r) { ok_row = false; break; }
                }
                if (!ok_row) continue;

                if (!maps.empty() && !is_canon_stabilizer(r, maps)) continue;

                u32 nb = 0;
                for (u32 m = r; m; m &= m - 1) nb |= static_cast<u32>(occ_hist[ctz32(m)]);
                adj_mat[depth] = nb;
                for (int p = 0; p < depth; ++p) {
                    adj_mat[p] = (adj_mat[p] & ~(1u << depth)) | (((nb >> p) & 1u) << depth);
                }

                chosen[depth] = r;
                extra_vec[depth] = 16 - 4 * cd.len + pop32(cd.covered_h);

                if (depth >= 4 && !check_partial_partition(depth)) continue;

                u64 banned = 0;
                for (u64 dm = cd.demand_mask; dm; dm &= dm - 1) {
                    int idx = ctz64(dm);
                    if (--need[idx] == 0) banned |= (1ULL << idx);
                }
                for (u32 m = r; m; m &= m - 1) occ_hist[ctz32(m)] |= (1 << depth);

                BitVec next;
                for (int v = 0; v < num_words; ++v) next[v] = active[v] & ~clash[cid][v];
                for (u64 bm = banned; bm; bm &= bm - 1) {
                    int idx = ctz64(bm);
                    for (int v = 0; v < num_words; ++v) next[v] &= ~col_bits[idx][v];
                }

                if (dfs(next, depth + 1, need[pivot] ? pivot : -1, frozen_rows, h_miss_pivoted)) return true;

                for (u32 m = r; m; m &= m - 1) occ_hist[ctz32(m)] ^= (1 << depth);
                for (u64 dm = cd.demand_mask; dm; dm &= dm - 1) ++need[ctz64(dm)];
            }
        }
        return false;
    }

    bool solve_branch_b(const std::array<u32, 27>& input_h, int adj) {
        num_rows = 27;
        num_vars = 34;
        max_s_points = 20;
        exception_adj = adj;
        h.assign(input_h.begin(), input_h.end());
        need.assign(num_vars, 0);
        occ_hist.assign(num_rows, 0);
        chosen.assign(max_s_points, 0);
        adj_mat.assign(max_s_points, 0);
        min_mates.assign(max_s_points, 0);
        extra_vec.assign(max_s_points, 0);
        labels.assign(max_s_points, 0);
        cands.clear();
        nodes = 0;
        leaves = 0;

        for (int i = 0; i < 27; ++i) need[i] = 5 - pop32(h[i]);
        u32 must_h = 0;
        for (int z = 0; z < 6; ++z) {
            int contacts = 0;
            for (int i = 0; i < 27; ++i) {
                if ((h[i] >> z) & 1u) contacts += need[i];
            }
            need[27 + z] = 20 - contacts;
            if (need[27 + z] < 0) return false;
            if (need[27 + z] == 0) must_h |= (1u << z);
        }
        need[33] = adj;

        if (adj) gen_cands(0, 4, 0, 0, must_h, 0, 33, 4);
        gen_cands(0, 5, 0, 0, must_h, 4, -1, 5);

        if (max_sym_depth > 0) build_row_perms();
        return init_and_run();
    }

    bool init_and_run() {
        num_words = (static_cast<int>(cands.size()) + 63) / 64;
        if (num_words > MAX_WORDS) throw std::logic_error("MAX_WORDS exceeded");

        col_bits.assign(num_vars, BitVec{});
        BitVec active{};
        for (int i = 0; i < static_cast<int>(cands.size()); ++i) {
            u64 bit = 1ULL << (i % 64);
            active[i / 64] |= bit;
            for (u64 dm = cands[i].demand_mask; dm; dm &= dm - 1) {
                col_bits[ctz64(dm)][i / 64] |= bit;
            }
        }

        // Build conflict bitsets directly via pairwise row mask intersection
        clash.assign(cands.size(), BitVec{});
        for (int i = 0; i < static_cast<int>(cands.size()); ++i) {
            for (int j = 0; j < i; ++j) {
                if (pop32(cands[i].rows & cands[j].rows) >= 2) {
                    clash[i][j / 64] |= (1ULL << (j % 64));
                    clash[j][i / 64] |= (1ULL << (i % 64));
                }
            }
        }

        return dfs(active, 0, -1, 0, false);
    }

    // Independent brute-force 5-colouring reference for differential testing of assign_class
    static bool brute_5colour(int k, int n, int opened, int size[5], u32 adj[20],
                              int mm[20], int grp_mem[5]) {
        if (k == n) {
            for (int c = 0; c < opened; ++c) {
                for (int i = 0; i < n; ++i) {
                    if (((grp_mem[c] >> i) & 1) && size[c] - 1 < mm[i]) return false;
                }
            }
            return true;
        }
        for (int c = 0; c < std::min(opened + 1, 5); ++c) {
            if (size[c] == 4 || (grp_mem[c] & adj[k])) continue;
            grp_mem[c] |= (1 << k);
            ++size[c];
            if (brute_5colour(k + 1, n, std::max(opened, c + 1), size, adj, mm, grp_mem)) {
                return true;
            }
            grp_mem[c] ^= (1 << k);
            --size[c];
        }
        return false;
    }

    void differential_test_assign_class() {
        std::mt19937 rng(20261210);
        int feasible_cnt = 0;
        for (int t = 0; t < 2000; ++t) {
            int n = 5 + static_cast<int>(rng() % 16); // 5..20
            u32 adj[20]{};
            int mm[20]{};
            std::vector<std::pair<int, int>> edges;
            for (int i = 0; i < n; ++i) {
                for (int j = i + 1; j < n; ++j) {
                    if (rng() % 100 < 35) edges.push_back({i, j});
                }
            }
            if (edges.size() > 31) edges.resize(31);
            chosen.assign(n, 0);
            for (int e = 0; e < static_cast<int>(edges.size()); ++e) {
                int a = edges[e].first, b = edges[e].second;
                adj[a] |= (1u << b);
                adj[b] |= (1u << a);
                chosen[a] |= (1u << e);
                chosen[b] |= (1u << e);
            }
            min_mates.assign(n, 0);
            labels.assign(n, 0);
            for (int i = 0; i < n; ++i) {
                mm[i] = static_cast<int>(rng() % 3); // 0..2
                min_mates[i] = mm[i];
                order[i] = i;
            }
            ord_n = n;
            for (int i = 0; i < n; ++i) {
                int j = i;
                while (j > 0 && min_mates[order[j]] > min_mates[order[j - 1]]) {
                    std::swap(order[j], order[j - 1]);
                    --j;
                }
            }
            for (int c = 0; c < 5; ++c) { grp_rows[c] = 0; grp_size[c] = 0; grp_members[c] = 0; }
            bool got = assign_class(0, 0);

            int bsize[5]{}, bmem[5]{};
            bool expected = brute_5colour(0, n, 0, bsize, adj, mm, bmem);
            if (got != expected) {
                throw std::logic_error("assign_class mismatch vs brute_5colour");
            }
            feasible_cnt += static_cast<int>(got);
        }
        std::cout << "DIFFERENTIAL COLOURING TEST PASSED: 2000/2000 cases matched ("
                  << feasible_cnt << " feasible, " << 2000 - feasible_cnt << " infeasible)\n";
    }

    // Positive-control self-test: extract projection from a degree-5 point of lower31.txt,
    // pre-seed 8 of the 20 S-points, and solve the remaining 12 S-points via dfs + assign_class
    // to recover a valid 31-block packing.
    bool run_selftest(const std::string& lower_path) {
        differential_test_assign_class();

        is_selftest = true;
        max_sym_depth = 0;
        std::ifstream fin(lower_path);
        if (!fin) throw std::runtime_error("cannot open " + lower_path);
        std::vector<u32> orig;
        std::string line;
        while (fin >> line) {
            if (line.size() != 27) throw std::runtime_error("bad line length");
            u32 m = 0;
            for (int j = 0; j < 27; ++j) {
                if (line[j] == '1') m |= (1u << j);
            }
            if (pop32(m) != 5) throw std::runtime_error("bad weight");
            orig.push_back(m);
        }
        if (orig.size() != 31) throw std::runtime_error("expected 31 blocks");

        // Pick degree-5 point x = 11 (0-based)
        int x = 11;
        int x_deg = 0;
        for (u32 b : orig) x_deg += (b >> x) & 1u;
        if (x_deg != 5) throw std::runtime_error("point 11 does not have degree 5");

        std::vector<int> s_pts;
        std::array<int, 27> s_deg{};
        for (u32 b : orig) {
            if ((b >> x) & 1u) {
                for (int p = 0; p < 27; ++p) {
                    if (p != x && ((b >> p) & 1u)) s_pts.push_back(p);
                }
            }
        }
        if (s_pts.size() != 20) throw std::runtime_error("expected 20 neighbours");

        std::array<bool, 27> in_s{};
        for (int p : s_pts) {
            in_s[p] = true;
            for (u32 b : orig) s_deg[p] += (b >> p) & 1u;
        }
        std::vector<int> h_pts;
        for (int p = 0; p < 27; ++p) {
            if (p != x && !in_s[p]) h_pts.push_back(p);
        }
        if (h_pts.size() != 6) throw std::runtime_error("expected 6 non-neighbours");

        std::vector<std::pair<u32, u32>> rem_info;
        for (u32 b : orig) {
            if ((b >> x) & 1u) continue;
            u32 rm = 0;
            for (int j = 0; j < 6; ++j) {
                if ((b >> h_pts[j]) & 1u) rm |= (1u << j);
            }
            rem_info.push_back({rm, b});
        }
        std::sort(rem_info.begin(), rem_info.end(),
                  [](const auto& a, const auto& b) { return a.first < b.first; });
        if (rem_info.size() != 26) throw std::runtime_error("expected 26 rows");

        num_rows = 26;
        num_vars = 35; // 0..25 rows, 26..31 H-miss demands, 32..34 S-point len 3,4,5 counts
        max_s_points = 20;
        h.resize(26);
        for (int i = 0; i < 26; ++i) h[i] = rem_info[i].first;
        need.assign(num_vars, 0);
        occ_hist.assign(num_rows, 0);
        chosen.assign(max_s_points, 0);
        adj_mat.assign(max_s_points, 0);
        min_mates.assign(max_s_points, 0);
        extra_vec.assign(max_s_points, 0);
        labels.assign(max_s_points, 0);
        cands.clear();
        nodes = 0;
        leaves = 0;

        for (int i = 0; i < 26; ++i) need[i] = 5 - pop32(h[i]);
        u32 must_h = 0;
        for (int z = 0; z < 6; ++z) {
            int contacts = 0;
            for (int i = 0; i < 26; ++i) {
                if ((h[i] >> z) & 1u) contacts += need[i];
            }
            need[26 + z] = 20 - contacts;
            if (need[26 + z] < 0) return false;
            if (need[26 + z] == 0) must_h |= (1u << z);
        }
        int cnt_len[6]{};
        for (int p : s_pts) ++cnt_len[s_deg[p] - 1];
        need[32] = cnt_len[3];
        need[33] = cnt_len[4];
        need[34] = cnt_len[5];

        if (need[32] > 0) gen_cands(0, 3, 0, 0, must_h, 0, 32, 3);
        if (need[33] > 0) gen_cands(0, 4, 0, 0, must_h, 0, 33, 4);
        if (need[34] > 0) gen_cands(0, 5, 0, 0, must_h, 4, 34, 5);

        num_words = (static_cast<int>(cands.size()) + 63) / 64;
        if (num_words > MAX_WORDS) throw std::logic_error("MAX_WORDS exceeded");

        col_bits.assign(num_vars, BitVec{});
        BitVec active{};
        for (int i = 0; i < static_cast<int>(cands.size()); ++i) {
            u64 bit = 1ULL << (i % 64);
            active[i / 64] |= bit;
            for (u64 dm = cands[i].demand_mask; dm; dm &= dm - 1) {
                col_bits[ctz64(dm)][i / 64] |= bit;
            }
        }

        clash.assign(cands.size(), BitVec{});
        for (int i = 0; i < static_cast<int>(cands.size()); ++i) {
            for (int j = 0; j < i; ++j) {
                if (pop32(cands[i].rows & cands[j].rows) >= 2) {
                    clash[i][j / 64] |= (1ULL << (j % 64));
                    clash[j][i / 64] |= (1ULL << (i % 64));
                }
            }
        }

        // Pre-seed the first 8 S-points from lower31.txt, leaving 12 S-points for dfs()
        const int seed_n = 8;
        for (int d = 0; d < seed_n; ++d) {
            int sp = s_pts[d];
            u32 r_mask = 0;
            for (int i = 0; i < 26; ++i) {
                if ((rem_info[i].second >> sp) & 1u) r_mask |= (1u << i);
            }
            int cid = -1;
            for (int i = 0; i < static_cast<int>(cands.size()); ++i) {
                if (cands[i].rows == r_mask && cands[i].len == pop32(r_mask)) { cid = i; break; }
            }
            if (cid < 0) throw std::logic_error("selftest seed candidate missing");
            if (!((active[cid / 64] >> (cid % 64)) & 1ULL)) {
                throw std::logic_error("selftest seed candidate unexpectedly pruned");
            }
            active[cid / 64] ^= (1ULL << (cid % 64));
            const Cand& cd = cands[cid];
            u32 nb = 0;
            for (u32 m = r_mask; m; m &= m - 1) nb |= static_cast<u32>(occ_hist[ctz32(m)]);
            adj_mat[d] = nb;
            for (int p = 0; p < d; ++p) {
                adj_mat[p] = (adj_mat[p] & ~(1u << d)) | (((nb >> p) & 1u) << d);
            }
            chosen[d] = r_mask;
            extra_vec[d] = 16 - 4 * cd.len + pop32(cd.covered_h);
            u64 banned = 0;
            for (u64 dm = cd.demand_mask; dm; dm &= dm - 1) {
                int idx = ctz64(dm);
                if (--need[idx] == 0) banned |= (1ULL << idx);
            }
            for (u32 m = r_mask; m; m &= m - 1) occ_hist[ctz32(m)] |= (1 << d);
            for (int v = 0; v < num_words; ++v) active[v] &= ~clash[cid][v];
            for (u64 bm = banned; bm; bm &= bm - 1) {
                int idx = ctz64(bm);
                for (int v = 0; v < num_words; ++v) active[v] &= ~col_bits[idx][v];
            }
        }

        bool found = dfs(active, seed_n, -1, 0, false);
        if (!found) return false;

        // Reconstruct the 31 blocks and verify every size & pair-uniqueness condition
        u32 blocks[31]{};
        for (int i = 0; i < 26; ++i) blocks[i] = h[i];
        for (int i = 0; i < 20; ++i) {
            u32 bit = 1u << (6 + i);
            blocks[26 + labels[i]] |= bit | (1u << 26);
            for (u32 s = chosen[i]; s; s &= s - 1) blocks[ctz32(s)] |= bit;
        }
        std::array<bool, 27 * 27> seen_pair{};
        int pair_count = 0;
        for (int i = 0; i < 31; ++i) {
            if (pop32(blocks[i]) != 5) throw std::logic_error("selftest bad block size");
            for (int j = 0; j < i; ++j) {
                if (pop32(blocks[i] & blocks[j]) > 1) throw std::logic_error("selftest overlap > 1");
            }
            for (int a = 0; a < 27; ++a) {
                if (!((blocks[i] >> a) & 1u)) continue;
                for (int b = a + 1; b < 27; ++b) {
                    if (!((blocks[i] >> b) & 1u)) continue;
                    int id = a * 27 + b;
                    if (seen_pair[id]) throw std::logic_error("selftest duplicate pair");
                    seen_pair[id] = true;
                    ++pair_count;
                }
            }
        }
        if (pair_count != 310) throw std::logic_error("selftest pair count != 310");
        std::cout << "SELFTEST PASSED: solved remaining 12/20 S-points to recover valid 31-block packing ("
                  << pair_count << " distinct pairs, " << nodes << " search nodes, " << cands.size()
                  << " candidates)\n";
        return true;
    }
};

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage:\n  " << argv[0] << " --selftest <lower31.txt>\n  "
                  << argv[0] << " <six.txt> <index> [--max-sym-depth D]\n";
        return 2;
    }
    std::string arg1 = argv[1];
    if (arg1 == "--selftest") {
        auto job = std::make_unique<Recheck5>();
        return job->run_selftest(argv[2]) ? 0 : 1;
    }

    int requested = std::stoi(argv[2]);
    int sym_depth = 5;
    for (int i = 3; i + 1 < argc; ++i) {
        if (std::string(argv[i]) == "--max-sym-depth") sym_depth = std::stoi(argv[i + 1]);
    }
    std::ifstream in(arg1);
    if (!in) return 2;
    int index, adj;
    while (in >> index >> adj) {
        std::array<u32, 27> input{};
        for (auto& v : input) {
            if (!(in >> v) || v >= 64 || pop32(v) > 5) return 2;
        }
        if (index != requested) continue;
        if ((adj != 0 && adj != 1) || !std::is_sorted(input.begin(), input.end())) return 2;
        auto job = std::make_unique<Recheck5>();
        job->max_sym_depth = sym_depth;
        if (job->solve_branch_b(input, adj)) {
            std::cout << index << " SURVIVOR\n";
            return 1;
        }
        std::cout << index << ' ' << job->cands.size() << ' ' << job->nodes << ' '
                  << job->leaves << " excluded\n";
        return 0;
    }
    return 2;
}
