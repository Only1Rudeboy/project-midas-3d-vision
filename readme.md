# 3D Vision (v1.0) - guards see and shoot in true 3D

A GoldenEye 007 mod by **Rudeboy**.

![3D Vision: a guard fires at Bond along a clear 3D line](mods/3d_vision/images/3dvision_2_shot_line_in_3d.jpg)

*Built on [Project Midas](https://github.com/murkantor/Project-Midas), the GoldenEye 007 PC port.*

> Repository: https://github.com/Only1Rudeboy/project-midas-3d-vision (branch `main`) - mod by **Rudeboy**
>
> **Install:** players -> [INSTALL.md](mods/3d_vision/INSTALL.md) (step by step) | AI agent -> [AI_INSTALL_PROMPT.md](mods/3d_vision/AI_INSTALL_PROMPT.md) (copy-paste prompt, builds and starts everything for you) | changes -> [CHANGELOG.md](mods/3d_vision/CHANGELOG.md)

**3D Vision** is a small gameplay mod for the GoldenEye 007 (N64) PC port. It is built on the
unmodified Project Midas **1.0.2b** release and changes one thing only:

**Guards see and shoot in true 3D.**

| | |
|---|---|
| ![A guard spots Bond down the Dam tunnel](mods/3d_vision/images/3dvision_1_guard_sees_down_the_tunnel.jpg) | ![The guard opens fire along a clear 3D line](mods/3d_vision/images/3dvision_2_shot_line_in_3d.jpg) |
| *A guard at the end of a Dam tunnel: his sight line is tested in 3D* | *He fires only along a clear 3D line to Bond's body* |
| ![Guards outside on the Dam](mods/3d_vision/images/3dvision_3_dam_guards_outside.jpg) | ![A chain-link mesh gate](mods/3d_vision/images/3dvision_4_chain_link_gate.jpg) |
| *Outside on the Dam: walls, crates and height decide who sees whom* | *Chain-link mesh gates: guards see and shoot through, so can you* |

*Screenshots: Dam, 007, 3D Vision on (own renders from the box test harness).*

In the original game a guard's sight line and shot line are checked on the flat floor
map (a 2D walk over the walkable floor tiles). Height barely matters: a guard on a lower
floor often cannot see you on a balcony right above him, and walls are only "walls" where
the floor map ends. With 3D Vision:

- **Sight in 3D.** A guard looks from his eye height to your head, chest and legs. The line
  is tested against the level's real 3D geometry (walls, floors, ceilings, crates, railings)
  and against doors, objects and other characters with their real height. Height
  differences count: guards can spot you on a walkway above them or below them, and you
  can hide behind low cover or below a ledge.
- **Vertical view limit.** On top of the original 220-degree horizontal view, a guard looks
  about 60 degrees up and 70 degrees down. If you are straight above him, he does not see you.
- **Shots in 3D.** A guard can only hit you if his muzzle has a clear 3D line to some part of
  your body. His rounds fly along their real 3D path, pitch included, and spark where they
  really hit a wall, floor or ceiling.
- **Chain-link fences.** Guards see through chain-link fences and mesh gates, and rounds
  pass through them, both the guards' and yours (only while the mod is on).
- **Glass.** Guards see through glass panes and door windows, as in the original game. The
  solid part of a door still blocks. Gunshot hearing is unchanged from the original.
- **Fair.** No wallhack and no aimbot. Guards do not get better accuracy, faster reactions or
  new behaviour. The original AI, the original hit chance per difficulty and the original
  reaction rules are untouched; only the "can he see / can the bullet get there" question is
  answered in 3D.

Everything else is the original Project Midas 1.0.2b: no HQ models, no new weapons,
no other AI changes, no new assets.

- Single player only (multiplayer and demo playback always use the original rules).
- The mod is **off by default** and can be switched on and off in the in-mission watch menu
  (Game Options -> Gameplay -> Port Options -> 3D Vision), in the file select Port Options or in
  `midas.ini`. With it off, the game runs the original code.
- Translucent level geometry that is part of the level itself (not a breakable pane) does
  not block sight.

## Requirements

- Your own **GoldenEye 007 (USA)** ROM (12,582,912 bytes, `.z64`/`.v64`/`.n64`). No game data is included, never upload it.
- Windows 10/11 or Linux, a GPU with OpenGL 3.x.
- A Project Midas build from this repository (build it yourself or let an AI agent do it, see the guides).

## Install

- **Players:** [INSTALL.md](mods/3d_vision/INSTALL.md) - manual step-by-step guide (folder layout, switch on/off, checks, troubleshooting, build from source).
- **AI agent:** [AI_INSTALL_PROMPT.md](mods/3d_vision/AI_INSTALL_PROMPT.md) - paste it into an AI coding agent; it builds, installs and starts the game. You only give it the path to your own ROM.

## Credits

- Project Midas by murkantor and contributors (MIT, see LICENSE).
- GoldenEye 007 decompilation by the n64decomp / KholdFuzion contributors.
- 3D Vision mod by Rudeboy.

GoldenEye 007 is owned by Rare, Nintendo and the Bond rights holders. This mod contains
no game data. You need your own legally obtained GoldenEye 007 (USA) cartridge image.
