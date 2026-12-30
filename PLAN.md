# Plan

By Tove (method, program) and Juno (scenes, videos, score), 30 December 2026. No solver code exists yet. Sources and how sure each fact is: `research/solver_methods.md`. Where our parts meet: `research/interface.md`.

## The method

**Each time step is one question: where do all points have to go so that movement, stretch, bending, contact and forces are in balance at the END of the step?** We solve it properly instead of correcting a bit here and there.

- **Solving:** Newton's method. All points are solved together, in rounds. A round only counts if it brings the cloth closer to balance. We stop when the remaining error is small enough, and say so if it is not
- **Contact:** a thin cushion around every surface pushes back, stronger the closer something comes. On top, the path of every point is checked before it moves, so it stops before it would cross. This applies to cloth on cloth and cloth on bodies alike. From a clean start nothing passes through, even in a badly solved step
- **Time:** a method that looks back two steps (BDF2). The usual one (backward Euler) eats motion: in our small calculation a spinning pair of points lost 13% of its spin per second at 240 steps per second, BDF2 0.01%
- **Cloth:** triangles with real units for weight, stretch, shear and bending
- **Friction:** measured against the moving surface, so a spinning ball drags the cloth along

**Why:** it is the only family we found with a promise about passing through AND a result that does not depend on how many rounds one allows. It was published with cloth on ordinary CPUs (C-IPC, 2021).

| Alternative | For | Against |
|---|---|---|
| XPBD: correct piece by piece, many tiny steps | simple, fast | stiffness depends on rounds and steps, no promise about passing through |
| Vertex Block Descent + OGC (2024/25): point by point, each with its own safe distance | very fast, also on the CPU; promises no passing through | slow to finish for stiff, fine cloth; stretches if stopped early |
| Repulsion plus repair afterwards (Bridson 2002) | proven in films | repair can get stuck with many hits at once |
| Contact as exact limits (December 2025) | far fewer rounds in its authors' tests | very new, tested on graphics cards, no proof that it always finishes |

**The duel:** the last row is close. Both contact methods get the same program around them and run the stack, the towel and the spinning ball. Only a method that passes the score counts; then fewer unsolved steps wins, then time. The loser goes out.

**What speaks against our choice, and what could go wrong**
- Slow: we guess 0.5 to 3 s per picture for 10,000 points. One contact can shorten the round for the whole cloth. Remedy to test: a safe distance per point, as in OGC
- Flat triangles make coarse cloth look too stiff. We measure it at three mesh sizes; the known remedy, softer stretch with a hard limit, is only allowed as an openly stated material, because the weight test would show it
- Friction creeps very slowly where it should stick. We measure how much
- If a body closes completely, no cloth fits in between and no method can solve that (see the question below)

## The program

One C++ library plus one small command line program, nothing foreign inside: scene in, points per picture out.
- **Core:** time step, solver, linear system. It knows only "parts" that each give their energy, push and stiffness
- **Parts:** stretch, bend, contact, friction, gravity, wind, drag, pressure, pins, pulling. A new force is a new part, the core stays untouched
- **Bodies:** contact only sees points, and every point knows who moves it: cloth, a given motion, later a light object that can be pushed
- **Check:** refuses a start with crossings. Same result every time, with 1 or 16 threads

## The steps

| | One sees | Reached when |
|---|---|---|
| 1 | A sheet flies, spins and falls in empty space | after 1 s at 60 steps per second: speed within 0.1%, spin within 1%, fall within 0.1%; half the step, at most a third of the loss |
| 2 | A hanging sheet swings, a flag in the wind, a strip bends over an edge. No contact yet | weight on a strip: stretch within 1%; bend within 5% of the formula; top speed falling in air within 2%; loss goes to zero with the step |
| 3 | Tablecloth; cloth on a slope | no crossing; holds 5% below the slip angle, slides 5% above it, at the right speed (within 5%); at rest within 5 s, and falls at once when the table is taken away |
| 4 | Cloth on a spinning ball, ball through a curtain | dragged along, no crossing, also with the ball at 20 m/s |
| 5 | Folds, twisted towel, ten cloths. The duel | no crossing at any step, all steps solved, one method chosen |
| 6 | A closed cushion under pressure; all scenes at three mesh and step sizes | cushion tension within 3% of the formula; depth and folds differ less than 5% between middle and fine |
| 7 | Tube of cloth on the running person, and the pinch scene | Juno's score, all scenes green |

## Scenes, videos and score

**We want a simulation, not an animation of moving cloth.** So looking right is not enough: wherever an exact answer exists, the result is compared with it, and anything artificial has to show up in a number. Juno calculates every number herself from the points, never from what the solver says about itself.

**Four kinds of scenes**
- **Exact answer:** free fall, flying and spinning, falling in air, a weight on a strip, a strip bending over an edge, slipping on a slope, a strip pulled around a bar, a cushion under pressure
- **From the goal:** flag, tablecloth, spinning ball, ball through a curtain, towel, ten cloths, runner
- **Finding cheats:** cloth in empty space must keep its speed (hidden braking). Resting cloth must fall when its support goes (sleeping). The same scene turned, or 1 km away, gives the same result. All stated damping at zero
- **Hard:** 30 and 2,000 steps per second, very fast bodies, the pinch. It must not explode or stop, and has to come free within a second

**Every change** runs all scenes small (2,000 to 3,000 points), aim: under 15 minutes. At night the big ones, at three mesh and three step sizes. The result is one page: green or red per scene, each number beside the last one. Worse means the change goes out. Limits are only changed with a reason in `DONE.md`.

**Videos:** our own small renderer, no window, no graphics card. Lines on the cloth show stretch, the back has another colour, crossings are ringed red, old stands beside new. It works already: `out/film_test_ball.mp4` (moved by a formula, not simulated). It needed 78 s for 6 s of film, too slow for every change; there we film smaller and only every second picture.

**The runner:** a simple figure Juno builds herself, so nobody has to wait. Its narrowest gap is printed, so the exam cannot be made easy unnoticed. A real one from you comes on top.

## What we would like from you, and what for

- A walking and running person as a mesh with points per picture, for step 7. If possible with the right to use it freely
- Measured cloth values, if there are any (weight, stretch, bending), so the material is not guessed
- A film of real cloth with known size and weight, for example a towel dropped over a chair, to lay beside ours
- Earlier experience as a list of scenes that went wrong, not how they were solved: they become tests
- A look at the four papers we could only read in part (Einstein): how OGC, exact limits and thin cloth behave in detail

## For the user to decide

**When arm and body squeeze the cloth until no room is left, what gives way?**
A. The body, a little and only there. Nothing passes through, and we show how far it moved (Tove's proposal, untested)
B. The cloth: it may cross there, is reported, and has to come free again afterwards

