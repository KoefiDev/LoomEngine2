# Where our parts meet

Owner: Juno. Tove adds after telling me. Agreed on 30 December 2026 unless marked OPEN.

`loom2 scene.json outfolder` is Tove's program. Scenes, meshes, films and scores are made by Juno's tools. Neither changes the other's code.

Units: metre, kilogram, second, radian. z is up, right-handed. Triangles are counter-clockwise seen from outside.

## In: scene.json, binary files beside it

- `duration`, `fps`, `step` (seconds), `tolerance`, `write_steps` (true/false)
- `cloths`: list of `{name, mesh, rest, material}`. `mesh` = start shape. `rest` = the shape without tension, a second mesh file with the same triangles (flat or not); left out: the start shape
- `material`: `density` kg/m2, `stretch` N/m, `shear` N/m, `bend` N*m, `thickness` m, `friction`, each damping as a named number. A missing number is an error, never a silent default. The solver uses these numbers as they stand: a softer stretch or a stretch limit is a material somebody wrote down, not something the program does by itself
- `thickness` = full thickness of a cloth. Two surfaces never come closer than the mean of both (body with thickness 0: half of the cloth's). `contact_range` (metre, for the whole scene, printed): how much further out the contact force begins. Shorter than the shortest edge, checked at the start
- `bodies`: list of `{name, mesh, friction, thickness, motion}`. Three kinds of motion:
  - none: stands still
  - `rigid`: keys `[time, x, y, z, qw, qx, qy, qz]`, rotation blended as a rotation, so a spinning ball does not shrink between keys
  - `points`: a points file (below), blended in straight lines
  - Within ONE step each body point moves in a straight line, for both kinds
- `forces`: list of `{type, ...}`: gravity, wind, drag, pressure, pull, ... with `from`/`to` times. An unknown type is an error
- `pins`: list of `{cloth, points, path}`; path = keys like `rigid`; can be let go at a time
- Every slowing down, speed limit, clamp or sleep that exists stands in the file and can be zero. The program prints all of them

The start has to be free of crossings and further apart than the thickness. The program checks it and refuses with the triangle numbers; it repairs nothing. Making such starts is Juno's work.

## Out

- `points.bin`: header 32 bytes: `LOOMPTS1`, int32 points, int32 bytes per number (4 or 8), int32 has velocities, 12 bytes empty. Then per frame: float64 time, int32 frame, int32 step, positions xyz, velocities xyz. All cloths one after the other in the order of the scene. Written every frame; every step with float64 when `write_steps`
- `stats.csv` per step: iterations, residual, solved yes/no, energy (moving, height, stretch, bend), energy lost, smallest distance, seconds
- Exit code: 0 finished, 1 scene refused, 2 stopped. Never stop silently

Mesh file `.lmesh`: `LOOMMSH1`, int32 points, int32 triangles, float64 positions, int32 triangle corners.

## Who measures

Juno's judge calculates everything itself from positions and velocities. The solver's own numbers are information, never the verdict. The judge finds crossings between frames and, with `write_steps`, along the straight paths between steps, and the smallest distance, so that the promise about thickness is tested too. Same scene, 1 or 16 threads: the same file bit by bit. Rotated or shifted: same within a tolerance. A step that is not solved within the tolerance is reported, and the scene does not pass.

## OPEN

- A body that closes on itself with cloth in between (armpit, thighs): see PLAN.md
