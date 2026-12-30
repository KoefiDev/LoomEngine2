# Notes on methods (Tove, 30 December 2026)

How sure: **[P]** read in the paper's own text or page through a web reader, **[S]** only a search summary of the source, **[K]** my general knowledge, not looked up again, **[C]** calculated by us, **[G]** a guess. Speed numbers are always the authors' own.

## 1. Stepping through time

- Backward (implicit) Euler: takes the forces at the END of the step. Very hard to blow up, but swallows energy, depending on the step [K], "dissipates energy uncontrollably" [P: 2602.08094]
- BDF2: same idea, looks back two steps, second order. Not free of loss, and a jump in the motion (impact) can disturb it. The same paper names it as a common stable choice that also loses energy uncontrolled; their "A-search" keeps energy better at about the same cost [P, abstract only: 2602.08094]. An option for later
- Same paper, its first half [P]: BDF2 is "almost always stable" with contact but loses energy in bounces (stiff ball, 1/30 s: speed 0.795 instead of 0.999). Trapezoidal and midpoint stepping exploded in their contact tests. For cloth, which hardly bounces, that loss matters less than the spin and swing [G]; to be measured. A-search was not better everywhere and cost up to 2.5x the time at equal steps
- Toy [C]: two points on a stiff spring (k = 1e6 N/m), one turn per second, empty space, spin left after 1 s:

| step | Euler | BDF2 |
|---|---|---|
| 1/60 s | 65.8% | 99.67% |
| 1/120 s | 77.7% | 99.96% |
| 1/240 s | 86.8% | 99.99% |
| 1/960 s | 96.1% | 100.00% |

- Explicit stepping: simple, but stiff cloth needs tiny steps [K]
- Many small steps with one round each (XPBD): better than one big step with many rounds [S: Macklin 2019]

## 2. Solving a step

- **Newton with energy check** on "movement + stretch + bend + contact" as one energy to be minimised. Every accepted round lowers it. Needs a big linear system per round
- **XPBD / PBD**: corrects one spring or triangle after the other. How stiff the cloth looks depends on rounds and steps when not finished [S], so "finer mesh, same result" is hard to reach
- **VBD (Vertex Block Descent, 2024)**: moves one point after the other. Always lowers the energy, cheap, parallel. Authors: slow for stiff and fine meshes, expect Newton to win when high accuracy is wanted; their own contact is a penalty with some passing through [P: 2403.06321]
- Projective Dynamics: one fixed matrix prepared ahead; contacts and friction change the matrix all the time and take the advantage away [K]

## 3. Contact

| Method | Passing through | Weak spot |
|---|---|---|
| Springs when too close (penalty) | possible | strength is a compromise [K] |
| Bridson 2002: repulsion, then impact repair, then stiff zones | usually fixed afterwards | simultaneous hits can stall and end in a fail-safe [S: Harmon 2008] |
| IPC 2020 / C-IPC 2021: a force growing without limit near contact, every path checked | never, whatever the material, if the start is clean [P] | earliest hit shortens the round for ALL points; stiff matrix; cannot go on if a body's path leaves no room [P] |
| OGC 2025: thick offset around the cloth, each point has its own safe distance | never, claimed [P] | friction/forces "not always realistic", slower with fast motion and few contacts [S]; the later 2512.12151 reports heavy artifacts and one crash in stacked cloth (N = 50) [P, by competitors] |
| Cubic barrier 2024 | aims at never [S] | hard linear systems in two hard cases [P, by competitors] |
| 2512.12151 (Dec 2025): contact as exact limits with multipliers, only for active contacts, path checked | never, by the path check | cloth "not fully optimised"; no proof that it always converges [P] |
| CCFR 2607.26901 (July 2026): allowed region per point | claimed | no numbers in the abstract [P, abstract only] |

- Geometric Contact Potential (2025): IPC pushes neighbouring points of the same surface apart when its range is longer than an edge; GCP avoids it. Cloth not treated in the part I read [P: 2402.00719, first half]. For us: range smaller than the shortest edge, checked at the start
- OGC with Newton exists too, collision search then about 3% of the time [S]. So "Newton + own safe distance per point" is not our invention. The basic bound also brakes sliding sideways; a 2026 work (Divide and Truncate) improves that [S]

## 4. Speed claims

- OGC, 50 layers, 246K points: 0.21 s per step on average, 0.55 s maximum on the CPU [P: project page]; step length, rounds and CPU not found
- 2512.12151 on RTX 4090: stacked cloth 213.8K points 1.6 s per step; twisted cloth 2.5K points 0.016 to 0.022 s per step; 2 to 23 Newton rounds per step [P]
- C-IPC on desktop CPUs: more than 10x faster than ARCSim's 87 minutes for 4 s of a hanging cloth, at 0.04 s steps [P]: at most about 5 s per step [C from that]. Table of times is a picture, not read
- Ours for 10K points: 0.5 to 3 s per frame [G]

## 5. Cloth itself

- Flat triangles with real stretch stiffness resist bending falsely ("locking"): sharp creases, stiff look on coarse meshes. C-IPC: 0.01x stretch stiffness plus a hard limit on stretch removes it, but too tight limits bring it back [P]. Nonconforming triangles (Gueidon 2025; English & Bridson 2008) avoid it but tear the surface between triangles, contact then needs a second mesh [S]. Quadratic triangles: better, contact harder [S]
- Choice: linear triangles, measure the error at three mesh sizes; soft stretch + limit as the known remedy, openly in the material
- Bending: angle between two triangles (Discrete Shells 2003), works for non-flat rest shapes. Depends somewhat on how the triangles lie [K]; cantilever test shows how much

## 6. Friction

IPC: smoothed Coulomb friction, strength and direction taken from the last known contact force ("lagged"), repeated as often as wanted; no proof that repeating converges [P]. The speed compared is the one against the moving surface. Because it is smoothed, "sticking" is a very slow creep [K]: must be measured on the slope

## 7. Pinching between body parts

Baraff 2003 "Untangling Cloth" fixes trapped points to the body's motion; no guarantee afterwards. Wong, Eberle, Kim 2018 clean the body's surface of self-crossings before the cloth runs [S]. IPC stops if there is no room [P]. Idea to test [G]: body points held by strong springs instead of fixed, so the body gives way.

## Sources

- IPC: https://ipc-sim.github.io/ , C-IPC: https://ar5iv.labs.arxiv.org/html/2012.04457
- OGC: https://graphics.cs.utah.edu/research/projects/ogc/ (paper itself too large for the reader)
- Without barriers: https://arxiv.org/html/2512.12151
- VBD: https://arxiv.org/html/2403.06321
- Geometric Contact Potential: https://arxiv.org/html/2402.00719
- Energy: https://arxiv.org/abs/2602.08094 , CCFR: https://arxiv.org/abs/2607.26901
- Small Steps: https://diglib.eg.org/handle/10.1145/3309486-3340247
- Bridson 2002: https://www.cs.ubc.ca/~rbridson/docs/cloth2002.pdf , Harmon 2008: https://www.cs.columbia.edu/cg/pdfs/RTSC.pdf
- Nonconforming: https://www.cs.ubc.ca/~rbridson/docs/english-siggraph08-cloth.pdf , https://doi.org/10.1145/3757377.3763989
- Untangling Cloth: https://graphics.pixar.com/library/UntanglingCloth/paper.pdf
