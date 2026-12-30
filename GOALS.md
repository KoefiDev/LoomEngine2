# Goal

A stable, general purpose cloth simulation that runs on the CPU. Written from scratch in C++, standing on its own: no game engine, no program around it that it needs.

## The proof of concept has to show

- **Forces:** gravity, wind, air drag, pressure, pins and pulling. New ones can be added without touching the core
- **Other meshes in the scene:** cloth lands on, slides over and is dragged along by meshes that stand still, move or change their shape. Later cloth can also push light objects, so do not build that way shut
- **Cloth against itself:** folds, and several layers on each other. Nothing passes through anything
- **Stable:** never explodes, falls at the right speed, comes to rest by itself. More steps or a finer mesh give nearly the same result

Scenes: a flag in the wind, a tablecloth, a cloth on a spinning ball, a ball pushed through a curtain, a twisted towel, ten cloths stacked on each other. The final exam is a simple tube of cloth on a running person.

Not now: sewing, garments, a user interface, the graphics card.

## Rules

1. Nothing gets in that only hides a problem. The cause is repaired, or it goes on a list of open problems
2. Every change runs all scenes. If one gets worse, the change goes out again
3. Who writes the solver does not judge it. The other one builds the scenes, films them and keeps score
4. Results are pictures and short videos that somebody without knowledge of simulation understands

There is no time limit. Stable comes before fast, and fast before many features.

## Look up when needed, no need to read it every time

- `PLAN.md`: the method, the steps and when each one counts as reached
- `research/`: notes with sources
