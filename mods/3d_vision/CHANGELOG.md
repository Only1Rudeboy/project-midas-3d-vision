# Changelog - 3D Vision mod

## v1 (2026-12-01)

First release. Based on the unmodified Project Midas 1.0.2b (upstream commit 9062f9f).

- Guards' line of sight is tested in 3D against the level geometry (walls, floors,
  ceilings, solid level objects) and against doors, objects and characters with their
  real height, from the guard's eye height to Bond's head, chest and legs.
- Guards get a vertical view limit (about 60 degrees up, 70 degrees down) on top of the
  original horizontal view cone.
- A guard can only hit Bond when the muzzle has a clear 3D line to Bond's body; rounds
  follow their real 3D path (with pitch) and spark where they hit the level.
- Original AI, accuracy roll, reaction times and difficulty settings are unchanged.
- New setting `mod_3dvision` in `midas.ini` (`[display]`, default 0) and a
  "3D Vision" switch on the Port Options page. Takes effect at the next level start.
  Single player only; multiplayer and demo playback always use the original rules.
- Build fix: the asset C flags accept GCC 14 (Linux builds only, no game change).
