"""Parallel runner for the independent Branch B verifier (recheck5.cpp).

Runs:
  1. Positive-control self-test (--selftest lower31.txt) and 2,000-trial
     differential 5-colouring check, writing verification/recheck5_selftest.log.
  2. Tier 1: All 216 Branch B six-point layouts with --max-sym-depth 5, writing
     verification/recheck5.log.
  3. Tier 2: All 58 Branch B six-point layouts with k >= 3 missing edges
     with --max-sym-depth 0 (zero H-automorphism pruning at any depth),
     writing verification/recheck5_nosym_k3.log.

Requires Python 3.10+ and clang++ or g++ supporting C++17.
"""
from concurrent.futures import ThreadPoolExecutor, as_completed
from pathlib import Path
import argparse
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory


def missing_edges_count(rows: list[int]) -> int:
    covered_pairs = sum(m.bit_count() * (m.bit_count() - 1) // 2 for m in rows)
    return 15 - covered_pairs


def run_batch(
    binary: Path,
    six_txt: Path,
    indices: list[int],
    sym_depth: int,
    jobs: int,
    label: str,
) -> list[str]:
    results: dict[int, str] = {}

    def work(idx: int) -> str:
        proc = subprocess.run(
            [str(binary), str(six_txt), str(idx), "--max-sym-depth", str(sym_depth)],
            text=True,
            capture_output=True,
        )
        if proc.returncode != 0 or not proc.stdout.endswith(" excluded\n"):
            raise RuntimeError(
                f"{label} case {idx} failed (rc={proc.returncode}): "
                f"stdout={proc.stdout!r} stderr={proc.stderr!r}"
            )
        parts = proc.stdout.split()
        if len(parts) != 5 or int(parts[0]) != idx or int(parts[2]) < 1 or parts[4] != "excluded":
            raise RuntimeError(f"Malformed output for case {idx}: {proc.stdout!r}")
        return proc.stdout

    # Schedule k=0 heavy cases first for better parallel load balancing
    order = sorted(indices, key=lambda i: (not (i < 17 or 177 <= i <= 185), i))
    with ThreadPoolExecutor(max_workers=jobs) as pool:
        futures = {pool.submit(work, i): i for i in order}
        done_cnt = 0
        for fut in as_completed(futures):
            try:
                line = fut.result()
            except Exception:
                for f in futures:
                    f.cancel()
                raise
            idx = futures[fut]
            results[idx] = line
            done_cnt += 1
            if done_cnt % 20 == 0 or done_cnt == len(indices):
                print(f"[{label}] completed {done_cnt}/{len(indices)}", flush=True)

    return [results[i] for i in sorted(indices)]


def main() -> None:
    if not __debug__:
        raise RuntimeError("Python assertions required; run without -O")
    ap = argparse.ArgumentParser()
    ap.add_argument("--jobs", type=int, default=8, help="Parallel worker count")
    ap.add_argument("--tier1-depth", type=int, default=5, help="Symmetry depth for Tier 1")
    args = ap.parse_args()

    root = Path(__file__).resolve().parent
    six_txt = root / "six.txt"
    lower_txt = root / "lower31.txt"
    compiler = shutil.which("clang++") or shutil.which("g++")
    if not compiler:
        raise RuntimeError("C++17 compiler (clang++ or g++) required")

    raw_lines = six_txt.read_text().splitlines()
    assert len(raw_lines) == 216
    k3_indices = []
    for line in raw_lines:
        idx, _adj, *rows = map(int, line.split())
        if missing_edges_count(rows) >= 3:
            k3_indices.append(idx)
    assert len(k3_indices) == 58, f"Expected 58 cases with k>=3, got {len(k3_indices)}"

    with TemporaryDirectory(prefix="recheck5-") as tmp:
        binary = Path(tmp) / "recheck5"
        subprocess.run(
            [compiler, "-O3", "-std=c++17", str(root / "recheck5.cpp"), "-o", str(binary)],
            check=True,
        )

        # Positive-control self-test
        selftest = subprocess.run(
            [str(binary), "--selftest", str(lower_txt)],
            text=True,
            capture_output=True,
            check=True,
        )
        print(selftest.stdout.strip(), flush=True)
        assert "DIFFERENTIAL COLOURING TEST PASSED: 2000/2000" in selftest.stdout
        assert "SELFTEST PASSED:" in selftest.stdout
        (root / "recheck5_selftest.log").write_text(selftest.stdout)

        # Tier 2 first (fast, zero H-automorphism pruning across all 58 k>=3 cases)
        tier2 = run_batch(
            binary, six_txt, k3_indices, sym_depth=0, jobs=args.jobs, label="Tier2(k>=3,sym=0)"
        )
        (root / "recheck5_nosym_k3.log").write_text("".join(tier2))
        t2_nodes = sum(int(line.split()[2]) for line in tier2)
        print(f"Tier 2 passed: {len(tier2)}/58 cases excluded (total {t2_nodes:,} nodes)", flush=True)

        # Tier 1: all 216 cases with --max-sym-depth 5
        tier1 = run_batch(
            binary,
            six_txt,
            list(range(216)),
            sym_depth=args.tier1_depth,
            jobs=args.jobs,
            label=f"Tier1(all216,sym={args.tier1_depth})",
        )
        (root / "recheck5.log").write_text("".join(tier1))
        t1_nodes = sum(int(line.split()[2]) for line in tier1)
        print(f"Tier 1 passed: {len(tier1)}/216 cases excluded (total {t1_nodes:,} nodes)", flush=True)


if __name__ == "__main__":
    main()
