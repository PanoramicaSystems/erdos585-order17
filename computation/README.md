# Two edge-disjoint cycles on a common vertex set in graphs of order 17

Computational supplement · Pan Arabica Systems

The maximum number of edges avoiding the pair is **58**. The first forcing count is **59**. The single order-17 example here is due to Alp Albayrak. The upper bound uses the classification of graphs on 16 vertices and the deletion argument in the paper.

## Reproduce the result

Use a 64-bit Linux system with Bash, GNU coreutils, awk, cmp, GCC supporting C++17, OpenMP and unsigned 128-bit integers, and Python 3.10 or newer. Only the standard Python library is needed. GCC 14.2 was used for the computation. For the full run allow 4 GiB of free disk and preferably at least 8 GiB of available memory. No network access, solver, external graph library or precomputed intermediate catalogues are needed.

From this directory, run the following commands. Each run prints the path of a fresh working directory and leaves its outputs there.

    bash replay.sh quick
    bash replay.sh full

**Quick** regenerates layers 1–9 and verifies extensions for orders 2–9. It also verifies orders 15 and 16 using the supplied layers starting at 14, and runs the small checks described below. This skips the proof of coverage at orders 10–14.

**Full** regenerates every layer from a single vertex, verifies every extension through order 16, performs the arithmetic census through order 17, and checks the 58-edge example. It reads only the order-17 example from the supplied graph files for the mathematical checks. A checksum check covers all inputs before either run. The default is four threads. For example, use `OMP_NUM_THREADS=8 bash replay.sh full` to change it. The full run is substantially more expensive than the quick one.

The producer and verifier were run as separate stages in the research computation. A subsequent internal replay recompiled the verifier, checked the entire generated catalogue chain, and reproduced all 72 audit rows. The supplied commands assemble these stages into one workflow. These computer-assisted checks depend on the implementation and platform.

## What each check establishes

- `cutoffs.py` checks that deleting a vertex of minimum degree preserves the necessary retention conditions. This includes the exceptional 36-edge case on 13 vertices.
- `ladder.cpp`, `twins.hpp` and `sanity.hpp` generate graph6 representatives. The producer favors a minimum-degree vertex whose neighbors have largest degree sum. It keeps ties.
- `check.cpp` ignores this preference and shares no code with the producer. It considers every eligible neighborhood. Each extension must give a verified bijection onto a listed graph or an explicit pair of cycles. The checker validates degrees, connectedness, common support, containment and edge disjointness. It also checks that listed graphs avoid the pair, have no duplicates up to isomorphism and are reached. Witnesses are constructed and checked in memory.
- `census.cpp` independently counts eligible extensions using degree groups and binomial coefficients. It checks the deletion inequalities and finds no eligible extension at 17 vertices with at least 59 edges. This count relies on the prior coverage check.
- `lower.py` reconstructs Albayrak’s example from its cycle and chord description and counts subgraphs with each degree zero or four. `secondary.py` independently tests every potential support and solves the remaining degree demands. Both find no nonempty 4-regular subgraph in any of the 65 graphs at order 15, two at order 16 or one example at order 17. The latter program also checks the order-14 structural split and distinguishes the two order-16 classes by triangle counts.
- `controls.cpp` checks both cycle searches against literal enumeration through order seven, checks a connected 4-regular graph with a cut vertex, tests corrupted witnesses, and uses 2,500 relabelings. `damage.py` tests omitted, duplicated, malformed and relabeled rows on temporary copies at order 8. The full run also applies these checks at order 16, including omission of each final representative in turn.

The separate optional test of all 268,435,456 labeled graphs of order eight uses a 256 MiB truth table. From this directory run it independently in a fresh work directory.

    work=$(mktemp -d "$PWD/order8.XXXXXXXX")
    g++ -std=c++17 -O3 -march=native -fopenmp order8.cpp -o "$work/order8"
    "$work/order8" > "$work/test.txt"
    cmp expected/order8.txt "$work/test.txt"

## Reading the counts

Each row is a pair of order and edge count with nonzero eligible count. Ordering and vertex labels inside regenerated catalogues can vary with parallel scheduling. The counts are invariant.

| File | Columns after order and edges |
| --- | --- |
| `expected/search.txt` | Eligible, tested after the preference, rejected, surviving before isomorphism reduction, retained classes |
| `expected/audit.txt` | Eligible, rejected by verified pairs, matched by verified maps, retained classes |

The audit has 1,643,780,207 extensions, comprising 1,508,825,507 pairs and 134,954,700 matches. At order 15 with 47 edges the producer’s preference eliminates all candidates. The verifier nevertheless checks all 904,420 extensions and rejects each by a pair. At order 16 with 53 edges it checks 155,155 extensions, rejects 155,143 and matches 12 to two classes. Each has eight vertices of degree five. At order 17 with 59 edges, a single minimum-degree deletion could produce at most six such vertices.

## Sources

The files `input/L14.g6` through `input/L16.g6` are the final layers from this computation. `input/L17.g6` is one [58-edge example from Alp Albayrak](https://github.com/alpalbayrak91-boop/erdos-kucuk-degerler/blob/d6021f1fb6dba221af4990147013a6fa53ff45a1/adaylar/s3_e585_ayni_koseli_iki_cevrim/tanik/arama_n17_m58.g6), checked against [the construction in his paper](https://github.com/alpalbayrak91-boop/erdos-kucuk-degerler/blob/d6021f1fb6dba221af4990147013a6fa53ff45a1/papers/e585/main.tex#L458-L464). The files use one graph6 string per line. [The earlier work of aiyoto-myth](https://github.com/teorth/erdosproblems/issues/563#issuecomment-7722751283) reports the values at orders 15 and 16, the 65 classes at order 15 and the interval 58–60 at order 17. See also [OEIS A402994](https://oeis.org/A402994). The search, code and internal checks in this supplement were AI-assisted.
