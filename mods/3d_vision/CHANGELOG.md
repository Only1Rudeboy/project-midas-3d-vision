# 3D Vision mod v1.0

A small single-player gameplay mod for Project Midas 1.0.2b. Guards see and shoot
in true 3D; everything else is unchanged.

- Guards' line of sight is tested in 3D against the level geometry (walls, floors,
  ceilings) and against doors, objects and characters at their real height, from the
  guard's eye height to Bond's head, chest and legs.
- Guards get a vertical view limit (about 60 degrees up, 70 degrees down) on top of the
  original 220-degree horizontal view.
- A guard can only hit Bond when the muzzle has a clear 3D line to Bond's body; rounds
  follow their real 3D path and spark where they hit.
- Chain-link fences: guards see through chain-link fences and mesh gates (Dam's
  "Mesh Gate" doors), and rounds pass through them - the guards' and Bond's. Only while
  the mod is on.
- Glass: guards see through glass panes and door windows, as in the original game. The
  solid part of a door still blocks. Gunshot hearing is unchanged from the original.
- No change to accuracy, reaction times or AI behaviour.
- Single player only; off during multiplayer and demo playback.
- Off by default. Switch it on or off from the in-mission watch menu
  (Game Options -> Gameplay -> Port Options -> 3D Vision), from the file select
  Port Options page, or with `mod_3dvision=1` in `midas.ini`. Switching on takes
  effect at the next level start; switching off takes effect at once.
