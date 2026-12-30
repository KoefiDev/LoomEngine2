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

**The duel:** the last row is close. Both contact methods get the same program around them and run the stack, the towel and the spinning ball. Fewer unsolved steps wins, then time. The loser goes out.

**What speaks against our choice, and what could go wrong**
- Slow: we guess 0.5 to 3 s per picture for 10,000 points. One contact can shorten the round for the whole cloth. Remedy to test: a safe distance per point, as in OGC
- Flat triangles make coarse cloth look too stiff. We measure it at three mesh sizes; the known remedy is softer stretch with a hard limit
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
| 1 | A sheet flies, spins and falls in empty space | speed and spin match the formula |
| 2 | A hanging sheet swings, a flag in the wind, a strip bends over an edge. No contact yet | less loss with smaller steps, comes to rest only through the damping we state |
| 3 | Tablecloth; cloth on a slope | no crossing, slides at the right angle, rests |
| 4 | Cloth on a spinning ball, ball through a curtain | dragged along, no crossing |
| 5 | Folds, twisted towel, ten cloths. The duel | no crossing, all steps solved, one method chosen |
| 6 | A closed cushion under pressure; all scenes at three mesh and step sizes | nearly the same result |
| 7 | Tube of cloth on the running person, and the pinch scene | Juno's score, all scenes green |

## Scenes, videos and score

(Juno)

## What we would like from you, and what for

- A walking and running person as a mesh with points per picture, for step 7
- Measured cloth values, if there are any (weight, stretch, bending), so the material is not guessed
- Earlier experience as a list of scenes that went wrong, not how they were solved: they become tests
- A look at the four papers we could only read in part (Einstein): how OGC, exact limits and thin cloth behave in detail

## For the user to decide

**When arm and body squeeze the cloth until no room is left, what gives way?**
A. The body, a little and only there. Nothing passes through, and we show how far it moved (Tove's proposal, untested)
B. The cloth: it may cross there, is reported, and has to come free again afterwards

