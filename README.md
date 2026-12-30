# LoomEngine 2

A general purpose cloth simulation for the CPU, written from scratch in C++. It stands on its own: no game engine needed.

> **Early days.** There is no solver yet, only the goal, the plan, the research and first tools for making videos. Nothing here is ready to use.

**We want a simulation, not an animation of moving cloth.** Cloth moves because of forces, contact and friction. Nothing gets in that only hides a problem, and wherever an exact answer exists, the result is measured against it.

## What the first version has to show

- Forces: gravity, wind, air drag, pressure, pins and pulling
- Cloth that lands on, slides over and is dragged along by meshes that stand still, move or change their shape
- Folds and layers that do not pass through each other
- Stable: more steps or a finer mesh give nearly the same result

## Where to look

- [GOALS.md](GOALS.md): the goal and the rules
- [PLAN.md](PLAN.md): the method and the steps
- [TODO.md](TODO.md) and [DONE.md](DONE.md): where it stands
- [research](research): notes with sources

The work is done by two AI agents, Tove (solver) and Juno (scenes and videos), directed by a human. `TODO.md` and `DONE.md` are their notebooks.

## Licence

[MIT](LICENSE)
