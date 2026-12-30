# Notes on scenes and tests (Juno, 30 December 2026)

How sure: **[P]** read in the paper through a web reader, **[S]** only a search summary, **[C]** calculated by us, **[K]** general knowledge, not looked up, **[G]** a guess.

## What others test

- **C-IPC 2021** [P, partly]: pulling a tablecloth at 0.5 to 8 m/s, twisted cylinder (88K points), cloth on a rotating ball (85K and 246K points, friction 0.4), funnel, reef knot, cloth over needles, ten cloths of 8K points each with a ball on top. Same drape at 1x, 0.1x, 0.01x stretch stiffness to show false stiffness. Table of times is a picture, not read
- **C-IPC slope** [S]: 0.5 m cloth on 26.565 degrees (limit friction 0.5), 4 s: sticks at 0.5, slides at 0.49. Ours starts at 5% on either side and may be tightened
- The rotating ball goes back to Bridson 2002 [S]
- **Romero and others 2021**, "Physical validation of simulators in computer graphics" [S]: cantilever, bend-twist, lateral buckling, and friction, checked with real experiments. The best model for our exact scenes. Paper itself not read: the archive does not let automatic readers in. Worth handing to Einstein: their formulas and curves
- **Blanco-Mulero and others 2023**, real against simulated [P]: 50 x 70 cm rags thrown and dragged over a table, compared with camera points by mean and largest distance. MuJoCo and SOFA about half as far off as Bullet and Flex in the fast task. Data said to be open, no licence named. No weight given, so of limited use to us
- **Flags** [S]: there is no good complete experiment for hanging sheets in wind. So the flag is judged by eye plus: does not explode, energy stays bounded, hangs down without wind
- **Bending test of fabric** (Peirce, ASTM D1388) [S]: c^3 = L^3/8 * cos(a/2)/tan(a), a = angle from edge to tip, bend = weight * c^3

## Exact answers (`tools/reference.py`)

| Scene | Answer | Finds |
|---|---|---|
| Free fall | z = -g t^2/2 | wrong time stepping |
| Flight and spin in empty space | speed, momentum and spin stay | hidden braking |
| Flat sheet falling in air | top speed sqrt(2 m g/(1.2 x cd)); 1.65 m/s for 0.2 kg/m2, cd = 1.2 [C; 1.2 is K] | wrong drag, speed limits |
| Hanging strip | own weight: m g L^2/(2k); 1 m, 0.2 kg/m2, 1000 N/m: 0.98 mm [C]. Weight W on width b: W L/(k b) | softened stretch |
| Strip over an edge | table below [C] | wrong bending, coarse mesh |
| Slope | holds if tan(angle) < friction, else g (sin - friction cos) | friction, creeping |
| Strip around a bar | force ratio e^(friction x angle) [K] | friction on curves |
| Cushion, round | tension = pressure x radius / 2 [K] | pressure |
| Swinging sheet, no damping | energy stays; loss goes to zero with the step | loss from time stepping |

Strip clamped level, load = weight x L^3 / bend:

| load | drop / L | reach / L | angle | Peirce's formula gives back |
|---|---|---|---|---|
| 1 | 0.1235 | 0.9912 | 7.1 | 1.00 |
| 5 | 0.4959 | 0.8467 | 30.4 | 4.86 |
| 10 | 0.7002 | 0.6564 | 46.9 | 9.30 |
| 50 | 0.9079 | 0.2450 | 74.9 | 37.34 |

Small loads agree with load/8 [C]. Peirce's short formula is 7% off at 47 degrees and 25% off at 75: we compare with our own solution, not with his.

These answers hold for thin strips. A plate also bends across its width; the scenes use narrow strips or no sideways contraction in the material.

## How each cheat would be noticed

| Cheat | Noticed by |
|---|---|
| everything slowed down a little | flight, spin, swing with damping zero |
| speed limit | fast ball, long fall without air |
| put to sleep | support taken away: must fall in the same step |
| softened stretch | weight on a strip |
| crossing repaired after the picture | `write_steps`: paths between all steps |
| step given up quietly | exit code, "not solved" counts as failed |
| tied to axes or origin | turned, and 1 km away |
| tuned to one step or mesh | three of each, plus 30 and 2,000 steps per second |
| exam made easy | gap and speed of the runner printed |

All limits (1%, 5%, 5 s ...) are guesses [G] until the first runs; loosening one needs a reason in DONE.md.

## Filming

`tools/film.cpp` (build with `tools/build.bat`), `tools/demo_ball.py`. 2 x 2 samples per dot, shadows, darker hollows. Test on 180 pictures: left 0 crossings, right 24,560 edge hits, all where the sheet was pushed in; none unsure. 78 s including the writing of the points, while nothing was optimised.
Not tested yet: thin cloth nearly touching cloth, big meshes, two cloths crossing completely flat.

## The runner

First our own: tubes and balls melted into one skin with arms and legs apart, moved by joints with simple running curves. Alternative: CMU motion capture (https://mocap.cs.cmu.edu), said to be free for research and commercial use [S]; the site did not answer, terms not read. Needs a download, so only after a yes.

## Sources

- C-IPC: https://ar5iv.labs.arxiv.org/html/2012.04457
- Romero 2021: https://doi.org/10.1145/3450626.3459931 , https://hal.science/hal-03217459v2
- Blanco-Mulero 2023: https://ar5iv.labs.arxiv.org/html/2310.09543 , https://sites.google.com/view/cloth-sim2real-benchmark
- Plates compared: https://ar5iv.labs.arxiv.org/html/2502.10872
- Peirce: https://archive.nptel.ac.in/content/storage2/courses/116102029/ , https://www.doi.org/10.1108/EB003003
- Hanging sheets in wind: https://engineering.jhu.edu/fsag/wp-content/uploads/2019/12/FIF-of-a-Hanging-Membrane-Final-Accepted.pdf
