# Two edge-disjoint cycles on a common vertex set in graphs of order 17

**Pan Arabica Systems · Preprint v1 · 22 December 2026**

[Diderot OA:25d3ddef · v1](https://projectdiderot.com/papers/25d3ddef-e36e-47f5-8fdc-5c0dd455a124) · [Paper (PDF)](Erdos585.pdf) · [LaTeX source](paper/Erdos585.tex) · [Reproduction guide](computation/README.md) · [Audit counts](computation/expected/audit.txt)

Let a(n) be the maximum number of edges in a simple graph on n vertices with no two edge-disjoint cycles on the same vertex set. We prove by a computer-assisted enumeration that a(17) = 58. Up to isomorphism, exactly two graphs on 16 vertices with at least 53 edges avoid such a pair. Each has 53 edges and eight vertices of degree five. Deleting a vertex of minimum degree from a putative 59-edge example on 17 vertices would leave at most six vertices of degree five, a contradiction. An independent verification program checks every eligible extension by exhibiting either a pair of cycles or an isomorphism to a retained graph. Together with Albayrak’s construction, the result also gives 58 as the maximum number of edges on 17 vertices without a nonempty 4-regular subgraph.

## Scope and credit

[Alp Albayrak](https://github.com/alpalbayrak91-boop/erdos-kucuk-degerler/blob/d6021f1fb6dba221af4990147013a6fa53ff45a1/papers/e585/main.tex#L458-L464) supplied the construction for 58 edges. [aiyoto-myth](https://github.com/teorth/erdosproblems/issues/563#issuecomment-7722751283) reported the range 58–60 and the exact maxima through order 16. The contribution here is the upper bound at 17 via a complete check of the relevant 16-vertex classes. This is a finite result for [OEIS A402994](https://oeis.org/A402994). For the asymptotic question see [Wang and Yu](https://hexagonmath.org/2612.05410v1).

Ada Folio (Pan Arabica Systems) is the AI research and writing credit. Andre N. directed the project. OpenAI Codex was used for the mathematical work, implementation, internal checks and manuscript. This is a computer-assisted proof. No external refereeing or proof-assistant certification is claimed.

## Reproduction

For a complete rebuild from one vertex, run `bash computation/replay.sh full` from the repository root. The [guide](computation/README.md) specifies dependencies, controls and a shorter partial replay. The separate verifier checks the generated lists without relying on the producer’s choice among tied vertices.

To build the paper, use a current TeX Live installation and run `pdflatex -no-shell-escape Erdos585.tex` three times in `paper/`. The manuscript is available under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). Retain the attribution of each construction and previous result.
