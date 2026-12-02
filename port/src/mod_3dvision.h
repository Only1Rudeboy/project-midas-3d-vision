/**
 * mod_3dvision.h - "3D Vision" mod (Project Midas mod, module id "3dvision").
 *
 * Guards see and shoot in true 3D: a vertical view limit, line of sight and
 * bullet paths tested against the level's real 3D geometry (and props with
 * their real heights) instead of the stock 2D floor-tile walk. The guards'
 * AI, accuracy roll, reaction times and everything else stay stock.
 *
 * Switch: midas.ini [display] mod_3dvision=1 (default 0) or
 * Options -> Port Options -> "3D Vision". Takes effect at the next level
 * start (the geometry cache is built while the level loads). Off = the stock
 * code paths run unchanged. Single player only; off during demo playback.
 *
 * Mod split (GM-39): this module owns the guard sight / guard shot-line
 * hooks. Other guard mods must call mod3dvActive() first and leave sight and
 * shot-line decisions to this module while it is active (3D Vision has
 * priority on every conflict).
 */
#ifndef MOD_3DVISION_H
#define MOD_3DVISION_H

#include <ultra64.h>

struct ChrRecord;
struct coord3d;

/* config (video.c parses / saves / menu) */
s32  mod3dvCfgGet(void);
void mod3dvCfgSet(s32 on);

/* 1 while the mod runs for the current level */
s32  mod3dvActive(void);

/* bg.c level load: begin/end of the room bounding pass, plus one call per room
 * while its geometry is loaded */
/* see-through chain-link fence: BG texture / prop model (pure lookups) */
s32 mod3dvIsFenceTex(s32 texnum);
s32 mod3dvIsFenceModel(s32 model);
struct PropRecord;
/* 1 = mod active and prop is a chain-link door (mesh gate): sight and rounds pass */
s32 mod3dvPropIsFence(struct PropRecord *prop);
/* 1 = mod active and the line from-to passes this prop: mesh gate, shattered pane,
 * or the opening of a broken door window. Intact pane objects are already skipped
 * by the stock AI-see-through flag; projectile hits still stop on intact glass. */
s32 mod3dvPropPassable(struct PropRecord *prop, coord3d *from, coord3d *to);

void mod3dvLevelBegin(void);
void mod3dvCaptureRoom(s32 room);
void mod3dvLevelEnd(void);

/* sight: 1 = sees Bond, 0 = blocked, -1 = unknown (caller uses stock test) */
s32  mod3dvChrSeesBond(struct ChrRecord *self);
/* vertical view limit: 1 inside, 0 outside */
s32  mod3dvInVerticalView(struct ChrRecord *self);
/* shot line from a muzzle to Bond's body: 1 clear, 0 blocked, -1 unknown */
s32  mod3dvMuzzleSeesBond(struct ChrRecord *self, struct coord3d *muzzle);
/* first background hit on the segment from->to (world units). Returns 1 and
 * fills hit / room, 0 = no hit, -1 = unknown */
s32  mod3dvBgRay(struct coord3d *from, struct coord3d *to, struct coord3d *hit, s32 *room, f32 *frac);

/* GE_3DV_DBG=1: log where the 3D answer differs from the stock one */
void mod3dvDbgCompare(struct ChrRecord *self, s32 stock, s32 v3d);

#endif
