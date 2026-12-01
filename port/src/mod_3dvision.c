/**
 * mod_3dvision.c - "3D Vision" mod: guards see and shoot in true 3D.
 * See mod_3dvision.h for the contract. Everything here is gated by
 * mod3dvActive(); with the mod off no function below changes game state.
 *
 * Geometry: while a level loads, bg.c bgRoomCalcBB() loads every room once
 * (stock behaviour) - mod3dvCaptureRoom() copies that room's opaque (primary)
 * triangles into a private cache in room-bounds space (world * room_data_float1).
 * Translucent (secondary) geometry such as glass panes is not cached, so it
 * does not block sight - glass objects still do (stock prop test).
 * Rays: segment vs the cached triangles of every room whose box it crosses,
 * plus props (doors, objects, other chrs) with their real height span.
 */
#include <ultra64.h>
#include <PR/gbi.h>
#include <gbi_extension.h>
#include <bondconstants.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "bondtypes.h"
#include "game/bg.h"
#include "game/chr.h"
#include "game/chrai.h"
#include "game/stan.h"
#include "game/player.h"
#include "game/bondview.h"
#include "game/math_atan2f.h"
#include "game/model.h"
#include "game/chrobjdata.h"
#include "mod_3dvision.h"

/* the game's own libc headers lack these */
#define fabsf(x) __builtin_fabsf(x)
#define memset(d, c, n) __builtin_memset((d), (c), (n))

extern f32 room_data_float1;
extern s32 getPlayerCount(void);
extern s32 is_ramrom_flag;
extern s32 g_ramromPlayBackFlag;
extern s16 *ptr_list_object_lookup_indices;
extern PropRecord g_Props[];
extern char *getenv(const char *);

/* ---- config ---- */
static s32 s_Cfg = 0;          /* midas.ini mod_3dvision */
static s32 s_LevelOn = 0;      /* cache built for this level with the mod on */

s32 mod3dvCfgGet(void) { return s_Cfg; }
void mod3dvCfgSet(s32 on) { s_Cfg = (on != 0); }

s32 mod3dvActive(void)
{
    return s_LevelOn && s_Cfg && getPlayerCount() == 1 && is_ramrom_flag == 0 && g_ramromPlayBackFlag == 0;
}

static s32 dbgOn(void)
{
    static s32 d = -1;
    if (d < 0) d = getenv("GE_3DV_DBG") != NULL ? 1 : 0;
    return d;
}

static void texStatPrint(void);

/* ---- geometry cache ---- */
#define V3D_CHUNK 16
#define V3D_MAXROOMS 256

typedef struct { f32 v[9]; } V3dTri;
typedef struct { f32 mn[3], mx[3]; } V3dBox;

typedef struct
{
    V3dTri *tris;
    V3dBox *chunks;   /* one box per V3D_CHUNK triangles */
    s32 ntris;
    s32 captured;     /* 1 = cache valid (may be 0 tris) */
    V3dBox box;
} V3dRoom;

static V3dRoom s_Rooms[V3D_MAXROOMS];
static s32 s_NumCapturedTris;

static void roomFree(V3dRoom *r)
{
    free(r->tris);
    free(r->chunks);
    memset(r, 0, sizeof(*r));
}

/* Chain-link in the background is drawn in the translucent (secondary) list,
 * which the cache never holds, so a BG fence is already see- and shoot-through
 * (Dam census: every primary-list texture is opaque, render mode 0x0c182078).
 * Hook kept for a level that puts a fence in the primary list. */
s32 mod3dvIsFenceTex(s32 texnum)
{
    (void) texnum;
    return 0;
}

/* Chain-link door props. PROP_DAMGATEDOOR (Dam's security gate) is a solid
 * panel on screen, so it is NOT here. */
s32 mod3dvIsFenceModel(s32 model)
{
    return model == PROP_DAMCHAINDOOR;   /* "Mesh Gate" */
}

s32 mod3dvPropIsFence(struct PropRecord *prop)
{
    if (!mod3dvActive() || prop == NULL || prop->type != PROP_TYPE_DOOR || prop->door == NULL) return 0;
    if (!mod3dvIsFenceModel(((ObjectRecord *) prop->door)->obj)) return 0;
    if (dbgOn())
    {
        static s32 passes;
        if ((++passes & 63) == 1) printf("ge: 3dvision: fence gate passed (%d) at (%.0f,%.0f,%.0f)\n", passes, prop->pos.x, prop->pos.y, prop->pos.z);
    }
    return 1;
}

void mod3dvLevelBegin(void)
{
    s32 i;
    for (i = 0; i < V3D_MAXROOMS; i++) roomFree(&s_Rooms[i]);
    s_NumCapturedTris = 0;
    s_LevelOn = 0;
}

void mod3dvLevelEnd(void)
{
    s32 i, rooms = 0;
    if (!s_Cfg || getPlayerCount() != 1)
    {
        mod3dvLevelBegin(); /* free anything captured */
        return;
    }
    for (i = 0; i < V3D_MAXROOMS; i++) rooms += s_Rooms[i].captured;
    s_LevelOn = 1;
    texStatPrint();
    printf("ge: 3dvision: on - %d rooms, %d triangles cached\n", rooms, s_NumCapturedTris);
}

static void addTri(V3dTri **buf, s32 *n, s32 *cap, const Vertex *a, const Vertex *b, const Vertex *c, const coord3d *pos)
{
    V3dTri *t;
    if (a == b || b == c || a == c) return;
    if (*n >= *cap)
    {
        s32 nc = *cap ? *cap * 2 : 256;
        V3dTri *nb = (V3dTri *) realloc(*buf, nc * sizeof(V3dTri));
        if (!nb) return;
        *buf = nb; *cap = nc;
    }
    t = &(*buf)[(*n)++];
    t->v[0] = a->coord.x + pos->x; t->v[1] = a->coord.y + pos->y; t->v[2] = a->coord.z + pos->z;
    t->v[3] = b->coord.x + pos->x; t->v[4] = b->coord.y + pos->y; t->v[5] = b->coord.z + pos->z;
    t->v[6] = c->coord.x + pos->x; t->v[7] = c->coord.y + pos->y; t->v[8] = c->coord.z + pos->z;
}

/* GE_3DV_TEXSTAT=1: per-texture census of the cached triangles (fence hunt) */
typedef struct { s32 tex; u32 timg_w0; u32 modeL; s32 n; f32 cx, cy, cz; } V3dTexStat;
static V3dTexStat s_TexStat[1024];
static s32 s_NumTexStat;
static void texStatAdd(s32 tex, u32 w0, u32 modeL, const V3dTri *t)
{
    s32 i;
    static s32 on = -1;
    if (on < 0) on = getenv("GE_3DV_TEXSTAT") != NULL;
    if (!on || t == NULL) return;
    for (i = 0; i < s_NumTexStat; i++)
        if (s_TexStat[i].tex == tex && s_TexStat[i].modeL == modeL && s_TexStat[i].timg_w0 == w0) break;
    if (i == s_NumTexStat) { if (i >= 1024) return; memset(&s_TexStat[i], 0, sizeof(s_TexStat[i])); s_TexStat[i].tex = tex; s_TexStat[i].timg_w0 = w0; s_TexStat[i].modeL = modeL; s_NumTexStat++; }
    s_TexStat[i].n++;
    s_TexStat[i].cx += (t->v[0] + t->v[3] + t->v[6]) / 3.0f;
    s_TexStat[i].cy += (t->v[1] + t->v[4] + t->v[7]) / 3.0f;
    s_TexStat[i].cz += (t->v[2] + t->v[5] + t->v[8]) / 3.0f;
}
static void texStatPrint(void)
{
    s32 i;
    for (i = 0; i < s_NumTexStat; i++)
    {
        V3dTexStat *t = &s_TexStat[i];
        f32 sc = room_data_float1 != 0.0f ? 1.0f / room_data_float1 : 1.0f;
        printf("ge: 3dv-tex: tex=%d timg=%08x modeL=%08x tris=%d centre=(%.0f,%.0f,%.0f)\n", t->tex, t->timg_w0, t->modeL, t->n,
               t->cx / t->n * sc, t->cy / t->n * sc, t->cz / t->n * sc);
    }
    s_NumTexStat = 0;
}

static void captureDl(Gfx *gdl, u8 *vbase, const coord3d *pos, V3dTri **pbuf, s32 *pn, s32 *pcap, u32 statTag)
{
    const Vertex *slot[16];
    s32 k, guard;
    s32 texnum = -1;
    u32 timgw0 = 0, modeL = 0;
    V3dTri *buf = *pbuf;
    s32 n = *pn, cap = *pcap;

    memset(slot, 0, sizeof(slot));
    for (guard = 0; guard < 400000; guard++, gdl++)
    {
        s8 op = (s8) (gdl->words.w0 >> 24);

        if (op == (s8) G_ENDDL) break;
        if (op == (s8) G_VTX)
        {
            s32 v0 = (gdl->words.w0 >> 16) & 0xf;
            s32 cnt = ((gdl->words.w0 >> 20) & 0xf) + 1;
            const Vertex *vt = (const Vertex *) (vbase + (gdl->words.w1 & 0x00ffffff));
            if (((uintptr_t) vt & 3) != 0) continue;
            for (k = 0; k < cnt && v0 + k < 16; k++) slot[v0 + k] = &vt[k];
        }
        else if ((u8) (gdl->words.w0 >> 24) == G_SETTIMG)
        {
            u32 timg = gdl->words.w1;
            texnum = (timg >= 0x10000000u && (timg >> 16) != 0xABCDu) ? *((u16 *) (uintptr_t) (timg - 8)) : -1;
            timgw0 = gdl->words.w0 | statTag;
        }
        else if (op == (s8) G_SETOTHERMODE_L)
        {
            u32 sh = (gdl->words.w0 >> 8) & 0xff, len = gdl->words.w0 & 0xff;
            u32 mask = (len >= 32) ? 0xffffffffu : (((1u << len) - 1u) << sh);
            modeL = (modeL & ~mask) | (gdl->words.w1 & mask);
        }
        else if ((u8) (gdl->words.w0 >> 24) == G_RDPSETOTHERMODE)
        {
            modeL = gdl->words.w1;
        }
        else if (texnum == 0x4FD || mod3dvIsFenceTex(texnum))
        {
            continue; /* Archives' light shafts (stock bullets ignore them too) and see-through fences */
        }
        else if (op == (s8) G_TRI1)
        {
            s32 a = (((gdl->words.w1 >> 16) & 0xff) / 10) & 0xf;
            s32 b = (((gdl->words.w1 >> 8) & 0xff) / 10) & 0xf;
            s32 c = ((gdl->words.w1 & 0xff) / 10) & 0xf;
            if (slot[a] && slot[b] && slot[c]) { s32 n0 = n; addTri(&buf, &n, &cap, slot[a], slot[b], slot[c], pos); if (n > n0) texStatAdd(texnum, timgw0, modeL, &buf[n - 1]); }
        }
        else if (op == (s8) G_TRI4)
        {
            u32 w0 = gdl->words.w0, w1 = gdl->words.w1;
            s32 t4[4][3];
            t4[0][0] = w1 & 0xf;          t4[0][1] = (w1 >> 4) & 0xf;  t4[0][2] = w0 & 0xf;
            t4[1][0] = (w1 >> 8) & 0xf;   t4[1][1] = (w1 >> 12) & 0xf; t4[1][2] = (w0 >> 4) & 0xf;
            t4[2][0] = (w1 >> 16) & 0xf;  t4[2][1] = (w1 >> 20) & 0xf; t4[2][2] = (w0 >> 8) & 0xf;
            t4[3][0] = (w1 >> 24) & 0xf;  t4[3][1] = (w1 >> 28) & 0xf; t4[3][2] = (w0 >> 12) & 0xf;
            for (k = 0; k < 4; k++)
            {
                const Vertex *a = slot[t4[k][0]], *b = slot[t4[k][1]], *c = slot[t4[k][2]];
                if (a && b && c) { s32 n0 = n; addTri(&buf, &n, &cap, a, b, c, pos); if (n > n0) texStatAdd(texnum, timgw0, modeL, &buf[n - 1]); }
            }
        }
    }
    *pbuf = buf; *pn = n; *pcap = cap;
}

void mod3dvCaptureRoom(s32 room)
{
    V3dRoom *r;
    Gfx *gdl;
    u8 *vbase;
    const coord3d *pos;
    V3dTri *buf = NULL;
    s32 n = 0, cap = 0, i, k;
    static s32 secStat = -1;

    if (!s_Cfg || room <= 0 || room >= V3D_MAXROOMS || room >= g_MaxNumRooms) return;
    r = &s_Rooms[room];
    if (r->captured) return;

    gdl = (Gfx *) g_BgRoomInfo[room].ptr_expanded_mapping_info;
    vbase = (u8 *) g_BgRoomInfo[room].vertices;
    pos = &ptr_bgdata_room_fileposition_list[room].pos;

    if (gdl != NULL && vbase != NULL)
        captureDl(gdl, vbase, pos, &buf, &n, &cap, 0);

    /* census only: translucent list (tag bit 1 in timg) - never cached */
    if (secStat < 0) secStat = getenv("GE_3DV_TEXSTAT") != NULL;
    if (secStat && vbase != NULL && g_BgRoomInfo[room].ptr_secondary_expanded_mapping_info != NULL)
    {
        V3dTri *sb = NULL; s32 sn = 0, sc = 0;
        captureDl((Gfx *) g_BgRoomInfo[room].ptr_secondary_expanded_mapping_info, vbase, pos, &sb, &sn, &sc, 1);
        free(sb);
    }

    r->tris = buf;
    r->ntris = n;
    r->captured = 1;
    s_NumCapturedTris += n;

    for (k = 0; k < 3; k++) { r->box.mn[k] = 1e30f; r->box.mx[k] = -1e30f; }
    if (n > 0)
    {
        s32 nch = (n + V3D_CHUNK - 1) / V3D_CHUNK;
        r->chunks = (V3dBox *) malloc(nch * sizeof(V3dBox));
        for (i = 0; i < nch; i++)
        {
            V3dBox *bx = r->chunks ? &r->chunks[i] : NULL;
            s32 j;
            f32 mn[3] = { 1e30f, 1e30f, 1e30f }, mx[3] = { -1e30f, -1e30f, -1e30f };
            for (j = i * V3D_CHUNK; j < n && j < (i + 1) * V3D_CHUNK; j++)
            {
                s32 p;
                for (p = 0; p < 9; p++)
                {
                    f32 v = buf[j].v[p];
                    if (v < mn[p % 3]) mn[p % 3] = v;
                    if (v > mx[p % 3]) mx[p % 3] = v;
                }
            }
            for (k = 0; k < 3; k++)
            {
                if (bx) { bx->mn[k] = mn[k]; bx->mx[k] = mx[k]; }
                if (mn[k] < r->box.mn[k]) r->box.mn[k] = mn[k];
                if (mx[k] > r->box.mx[k]) r->box.mx[k] = mx[k];
            }
        }
    }
}

/* ---- ray math (room-bounds space) ---- */
static s32 segBox(const f32 *o, const f32 *d, const f32 *mn, const f32 *mx, f32 tmax)
{
    f32 t0 = 0.0f, t1 = tmax;
    s32 k;
    for (k = 0; k < 3; k++)
    {
        if (fabsf(d[k]) < 1e-9f)
        {
            if (o[k] < mn[k] - 1.0f || o[k] > mx[k] + 1.0f) return 0;
        }
        else
        {
            f32 inv = 1.0f / d[k];
            f32 a = (mn[k] - 1.0f - o[k]) * inv, b = (mx[k] + 1.0f - o[k]) * inv;
            if (a > b) { f32 t = a; a = b; b = t; }
            if (a > t0) t0 = a;
            if (b < t1) t1 = b;
            if (t0 > t1) return 0;
        }
    }
    return 1;
}

static s32 segTri(const f32 *o, const f32 *d, const f32 *v, f32 *tout)
{
    f32 e1[3], e2[3], p[3], q[3], s[3], det, inv, u, w, t;
    s32 k;
    for (k = 0; k < 3; k++) { e1[k] = v[3 + k] - v[k]; e2[k] = v[6 + k] - v[k]; }
    p[0] = d[1] * e2[2] - d[2] * e2[1];
    p[1] = d[2] * e2[0] - d[0] * e2[2];
    p[2] = d[0] * e2[1] - d[1] * e2[0];
    det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];
    if (fabsf(det) < 1e-12f) return 0;
    inv = 1.0f / det;
    for (k = 0; k < 3; k++) s[k] = o[k] - v[k];
    u = (s[0] * p[0] + s[1] * p[1] + s[2] * p[2]) * inv;
    if (u < 0.0f || u > 1.0f) return 0;
    q[0] = s[1] * e1[2] - s[2] * e1[1];
    q[1] = s[2] * e1[0] - s[0] * e1[2];
    q[2] = s[0] * e1[1] - s[1] * e1[0];
    w = (d[0] * q[0] + d[1] * q[1] + d[2] * q[2]) * inv;
    if (w < 0.0f || u + w > 1.0f) return 0;
    t = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv;
    if (t < 0.0f || t > 1.0f) return 0;
    *tout = t;
    return 1;
}

/* rooms crossed by the segment, for the prop pass (-1 terminated) */
static s32 s_SegRooms[24];

/* 1 = hit (frac, room), 0 = clear, -1 = an uncached room with geometry is crossed */
static s32 rayRooms(const coord3d *from, const coord3d *to, f32 *frac, s32 *hitroom, s32 firstonly)
{
    f32 o[3], d[3];
    f32 best = 2.0f;
    s32 room, nseg = 0, unknown = 0, bestroom = 0;
    f32 sc = room_data_float1;

    o[0] = from->x * sc; o[1] = from->y * sc; o[2] = from->z * sc;
    d[0] = to->x * sc - o[0]; d[1] = to->y * sc - o[1]; d[2] = to->z * sc - o[2];

    for (room = 1; room < g_MaxNumRooms && room < V3D_MAXROOMS; room++)
    {
        V3dRoom *r = &s_Rooms[room];
        const f32 *mn = &g_BgRoomInfo[room].minbounds.f[0];
        const f32 *mx = &g_BgRoomInfo[room].maxbounds.f[0];
        s32 i;

        if (!r->captured)
        {
            if (g_BgRoomInfo[room].csize_primary_DL_binary != 0 && mx[1] > mn[1] && segBox(o, d, mn, mx, 1.0f))
                unknown = 1;
            continue;
        }
        if (r->ntris == 0 || !segBox(o, d, r->box.mn, r->box.mx, 1.0f)) continue;
        if (nseg < 20) s_SegRooms[nseg++] = room;

        for (i = 0; i * V3D_CHUNK < r->ntris; i++)
        {
            s32 j;
            if (r->chunks && !segBox(o, d, r->chunks[i].mn, r->chunks[i].mx, best < 1.0f ? best : 1.0f)) continue;
            for (j = i * V3D_CHUNK; j < r->ntris && j < (i + 1) * V3D_CHUNK; j++)
            {
                f32 t;
                if (segTri(o, d, r->tris[j].v, &t) && t < best)
                {
                    best = t; bestroom = room;
                    if (firstonly) break;
                }
            }
            if (firstonly && best <= 1.0f) break;
        }
        if (firstonly && best <= 1.0f) break;
    }
    s_SegRooms[nseg] = -1;

    if (best <= 1.0f)
    {
        *frac = best; *hitroom = bestroom;
        return 1;
    }
    return unknown ? -1 : 0;
}

/* props with their real height span: 1 = something blocks */
/* ---- glass (v1.2): shattered panes and broken door windows let sight and rounds through ---- */
extern void door7F0526EC(DoorRecord *door, Mtxf *rhs);

static s32 isGlassObj(const PropRecord *prop)
{
    return prop->type == PROP_TYPE_OBJ && prop->obj != NULL &&
           (prop->obj->type == PROPDEF_GLASS || prop->obj->type == PROPDEF_TINTED_GLASS);
}

/* 1 = pane object already shattered (still listed until the remove tick) */
static s32 glassShattered(const PropRecord *prop)
{
    return isGlassObj(prop) && ((prop->obj->state & PROPSTATE_DESTROYED) || (prop->obj->runtime_bitflags & RUNTIMEBITFLAG_REMOVE));
}

/* 1 = door model with a window whose glass is broken and the point lies inside the window frame */
static s32 doorWindowOpenAt(PropRecord *prop, f32 x, f32 y, f32 z)
{
    DoorRecord *door;
    Model *model;
    union ModelRwData *rw;
    struct ModelRoData_BoundingBoxRecord *bb;
    Mtxf m;
    f32 d[3], l[3];
    s32 i;

    if (prop->type != PROP_TYPE_DOOR || prop->door == NULL) return 0;
    door = prop->door;
    model = door->model;
    if (model == NULL || model->obj == NULL || model->obj->Skeleton != &skeleton_door || model->obj->Switches == NULL) return 0;
    if (model->obj->Switches[1] == NULL || model->obj->Switches[2] == NULL) return 0;
    rw = modelGetNodeRwData(model, model->obj->Switches[1]);
    if (rw == NULL || rw->Switch.visible) return 0;          /* window glass still there */
    bb = (struct ModelRoData_BoundingBoxRecord *) model->obj->Switches[2]->Data;
    if (bb == NULL) return 0;
    door7F0526EC(door, &m);
    d[0] = x - m.m[3][0]; d[1] = y - m.m[3][1]; d[2] = z - m.m[3][2];
    for (i = 0; i < 3; i++)
    {
        f32 len2 = m.m[i][0] * m.m[i][0] + m.m[i][1] * m.m[i][1] + m.m[i][2] * m.m[i][2];
        if (len2 < 1e-12f) return 0;
        l[i] = (d[0] * m.m[i][0] + d[1] * m.m[i][1] + d[2] * m.m[i][2]) / len2;
    }
    {   /* inside the frame, a 3% margin so a line grazing the frame still stops */
        f32 mx = (bb->Bounds.xmax - bb->Bounds.xmin) * 0.03f, my = (bb->Bounds.ymax - bb->Bounds.ymin) * 0.03f;
        if (l[0] < bb->Bounds.xmin + mx || l[0] > bb->Bounds.xmax - mx) return 0;
        if (l[1] < bb->Bounds.ymin + my || l[1] > bb->Bounds.ymax - my) return 0;
    }
    if (dbgOn())
    {
        static s32 n;
        if ((++n & 63) == 1) printf("ge: 3dvision: broken door window passed (%d) at (%.0f,%.0f,%.0f)\n", n, x, y, z);
    }
    return 1;
}

/* does segment a-b hit this prop's collision (real height)? mesh gates, shattered panes
 * and the opening of a broken door window do not count */
static s32 propCrossBlocks(PropRecord *prop, const coord3d *a, const coord3d *b)
{
    struct rect4f *poly;
    s32 nv, k;
    f32 top, bottom;

    if (mod3dvPropIsFence(prop)) return 0; /* chain-link: see and shoot through */
    if (glassShattered(prop))
    {
        if (dbgOn()) { static s32 n; if ((++n & 63) == 1) printf("ge: 3dvision: shattered pane passed (%d)\n", n); }
        return 0;
    }
    chraiGetCollisionBounds(prop, &poly, &nv, &top, &bottom);
    if (nv <= 0 || poly == NULL) return 0;
    for (k = 0; k < nv; k++)
    {
        s32 nx = (k + 1) % nv;
        f32 x1 = poly->points[k].f[0], z1 = poly->points[k].f[1];
        f32 x2 = poly->points[nx].f[0], z2 = poly->points[nx].f[1];
        f32 rx = b->x - a->x, rz = b->z - a->z, sx = x2 - x1, sz = z2 - z1;
        f32 den = rx * sz - rz * sx;
        f32 t, u, y;
        if (fabsf(den) < 1e-6f) continue;
        t = ((x1 - a->x) * sz - (z1 - a->z) * sx) / den;
        u = ((x1 - a->x) * rz - (z1 - a->z) * rx) / den;
        if (t < 0.0f || t > 1.0f || u < 0.0f || u > 1.0f) continue;
        y = a->y + (b->y - a->y) * t;
        if (y < bottom || y > top) continue;
        if (doorWindowOpenAt(prop, a->x + rx * t, y, a->z + rz * t)) continue;
        return 1;
    }
    return 0;
}

s32 mod3dvPropPassable(struct PropRecord *prop, coord3d *from, coord3d *to)
{
    if (!mod3dvActive() || prop == NULL) return 0;
    return !propCrossBlocks(prop, from, to);
}

/* v1.2: intact glass blocks guard sight and the muzzle line, although the
 * setup marks panes and window doors "AI sees through" (PROPFLAG_04000000,
 * skipped by CDTYPE_AIOPAQUE). A shattered pane never blocks, and a broken door
 * window only lets the line through its opening (propCrossBlocks). */
static s32 glassBlocksAi(PropRecord *prop, s32 cdtypes)
{
    if (!(cdtypes & CDTYPE_AIOPAQUE) || prop->obj == NULL || !(prop->obj->flags & PROPFLAG_04000000)) return 0;
    if (isGlassObj(prop)) return !glassShattered(prop);
    if (prop->type == PROP_TYPE_DOOR && (cdtypes & CDTYPE_DOORS))
    {
        Model *model = prop->door->model;
        return model != NULL && model->obj != NULL && model->obj->Skeleton == &skeleton_door &&
               model->obj->Switches != NULL && model->obj->Switches[1] != NULL && model->obj->Switches[2] != NULL;
    }
    return 0;
}

static PropRecord *s_LastBlockProp;
static s32 propsBlock(const coord3d *a, const coord3d *b, s32 cdtypes, s32 extraroom1, s32 extraroom2)
{
    s32 rooms[24];
    s32 n = 0, i;
    s16 *p;

    for (i = 0; s_SegRooms[i] >= 0 && n < 20; i++) rooms[n++] = s_SegRooms[i];
    if (extraroom1 > 0 && n < 22) rooms[n++] = extraroom1;
    if (extraroom2 > 0 && n < 22) rooms[n++] = extraroom2;
    rooms[n] = -1;
    if (n == 0) return 0;

    roomGetProps(rooms);
    for (p = ptr_list_object_lookup_indices; *p >= 0; p++)
    {
        PropRecord *prop = &g_Props[*p];
        struct rect4f *poly;
        s32 nv, k;
        f32 top, bottom;

        s32 glassonly = !propIsOfCdType(prop, cdtypes);
        if (glassonly && !glassBlocksAi(prop, cdtypes)) continue;
        if (propCrossBlocks(prop, a, b))
        {
            s_LastBlockProp = prop;
            if (glassonly && dbgOn())
            {
                static s32 n;
                if ((++n & 63) == 1) printf("ge: 3dvision: intact glass blocked (%d) type=%d at (%.0f,%.0f,%.0f)\n", n, (int) prop->type, prop->pos.x, prop->pos.y, prop->pos.z);
            }
            return 1;
        }
    }
    return 0;
}

/* segment clear of background and props: 1 clear, 0 blocked, -1 unknown */
static s32 segClear(const coord3d *a, const coord3d *b, s32 cdtypes, s32 room1, s32 room2)
{
    f32 frac;
    s32 hr;
    s32 r = rayRooms(a, b, &frac, &hr, 1);
    if (r < 0) return -1;
    if (r > 0) return 0;
    return propsBlock(a, b, cdtypes, room1, room2) ? 0 : 1;
}

s32 mod3dvBgRay(coord3d *from, coord3d *to, coord3d *hit, s32 *room, f32 *frac)
{
    f32 t;
    s32 hr = 0;
    s32 r;
    if (!mod3dvActive()) return -1;
    r = rayRooms(from, to, &t, &hr, 0);
    if (r <= 0) return r;
    hit->x = from->x + (to->x - from->x) * t;
    hit->y = from->y + (to->y - from->y) * t;
    hit->z = from->z + (to->z - from->z) * t;
    *room = hr;
    *frac = t;
    return 1;
}

/* ---- Bond's body and the guard's eyes ---- */
static void bondPoints(coord3d out[3])
{
    PropRecord *bp = g_CurrentPlayer->prop;
    struct rect4f *poly;
    s32 nv;
    f32 top = 0.0f, bottom = 0.0f;

    chraiGetCollisionBounds(bp, &poly, &nv, &top, &bottom);
    if (!(top > bottom) || top - bottom > 400.0f)
    {
        top = bp->pos.y;
        bottom = bp->pos.y - bondviewGetPlayerDuckingHeightRelated(g_CurrentPlayer);
    }
    out[0] = bp->pos; out[0].y = top - (top - bottom) * 0.08f;     /* head */
    out[1] = bp->pos; out[1].y = bottom + (top - bottom) * 0.62f;  /* chest */
    out[2] = bp->pos; out[2].y = bottom + (top - bottom) * 0.25f;  /* legs */
}

static void chrEye(ChrRecord *self, coord3d *eye)
{
    *eye = self->prop->pos;
    eye->y = self->ground + self->chrheight - 20.0f;  /* stock sight height (chrCanSeeBond) */
}

static s32 bodyVisibleFrom(ChrRecord *self, coord3d *from, s32 cdtypes)
{
    coord3d pts[3];
    s32 i, unknown = 0;
    s32 r1 = self->prop->stan ? getTileRoom(self->prop->stan) : 0;
    s32 r2 = g_CurrentPlayer->prop->stan ? getTileRoom(g_CurrentPlayer->prop->stan) : 0;

    bondPoints(pts);
    for (i = 0; i < 3; i++)
    {
        s32 c = segClear(from, &pts[i], cdtypes, r1, r2);
        if (c > 0) return 1;
        if (c < 0) unknown = 1;
    }
    return unknown ? -1 : 0;
}

/* GE_3DV_GLASSTEST=1 (debug harness only): once per level, test a line through
 * every pane and window door with the sight test, shatter it, test again. */
extern void sub_GAME_7F04DCB4(ObjectRecord *obj);
extern void sub_GAME_7F04DD68(DoorRecord *door);
#include "game/loadobjectmodel.h"
static void glassSelfTest(void)
{
    PropDefHeaderRecord *ph = g_CurrentSetup.propDefs;
    const s32 cd = CDTYPE_OBJS | CDTYPE_DOORS | CDTYPE_CHRS | CDTYPE_PATHBLOCKER | CDTYPE_AIOPAQUE;
    s32 panes = 0, ok = 0, doors = 0, dok = 0;
    if (ph == NULL) return;
    for (; ph->type != PROPDEF_END; ph = (PropDefHeaderRecord *) (((u32 *) ph) + sizepropdef(ph)))
    {
        ObjectRecord *obj;
        PropRecord *prop;
        coord3d a, b;
        s32 before, after, room;
        if (ph->type != PROPDEF_GLASS && ph->type != PROPDEF_TINTED_GLASS && ph->type != PROPDEF_DOOR) continue;
        obj = (ObjectRecord *) ph;
        prop = obj->prop;
        if (prop == NULL || (obj->state & PROPSTATE_DESTROYED)) continue;
        room = prop->rooms[0];
        if (ph->type == PROPDEF_DOOR)
        {
            DoorRecord *door = (DoorRecord *) obj;
            Model *model = door->model;
            struct ModelRoData_BoundingBoxRecord *bb;
            Mtxf m; f32 c[3], n[3], nl; s32 i;
            if (model == NULL || model->obj == NULL || model->obj->Skeleton != &skeleton_door || model->obj->Switches == NULL ||
                model->obj->Switches[1] == NULL || model->obj->Switches[2] == NULL) continue;
            bb = (struct ModelRoData_BoundingBoxRecord *) model->obj->Switches[2]->Data;
            door7F0526EC(door, &m);
            c[0] = (bb->Bounds.xmin + bb->Bounds.xmax) * 0.5f; c[1] = (bb->Bounds.ymin + bb->Bounds.ymax) * 0.5f; c[2] = (bb->Bounds.zmin + bb->Bounds.zmax) * 0.5f;
            for (i = 0; i < 3; i++) n[i] = m.m[2][i];
            nl = sqrtf(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]); if (nl < 1e-6f) continue;
            for (i = 0; i < 3; i++) n[i] /= nl;
            a.x = m.m[3][0] + c[0] * m.m[0][0] + c[1] * m.m[1][0] + c[2] * m.m[2][0];
            a.y = m.m[3][1] + c[0] * m.m[0][1] + c[1] * m.m[1][1] + c[2] * m.m[2][1];
            a.z = m.m[3][2] + c[0] * m.m[0][2] + c[1] * m.m[1][2] + c[2] * m.m[2][2];
            b = a;
            a.x -= n[0] * 150.0f; a.y -= n[1] * 150.0f; a.z -= n[2] * 150.0f;
            b.x += n[0] * 150.0f; b.y += n[1] * 150.0f; b.z += n[2] * 150.0f;
            s_SegRooms[0] = -1;
            before = propsBlock(&a, &b, cd, room, 0);
            sub_GAME_7F04DD68(door);
            after = propsBlock(&a, &b, cd, room, 0);
            doors++; if (before && !after) dok++;
            printf("ge: 3dv-glasstest: door pad=%d window centre=(%.0f,%.0f,%.0f) intact=%s broken=%s\n", (int) obj->pad,
                   (a.x + b.x) * 0.5f, (a.y + b.y) * 0.5f, (a.z + b.z) * 0.5f, before ? "blocked" : "CLEAR", after ? "BLOCKED" : "clear");
        }
        else
        {
            struct rect4f *poly; s32 nv, k, lk = 0; f32 top, bottom, cx = 0, cz = 0, best = -1, ex, ez, el;
            chraiGetCollisionBounds(prop, &poly, &nv, &top, &bottom);
            if (nv < 2 || poly == NULL) continue;
            for (k = 0; k < nv; k++)
            {
                f32 dx = poly->points[(k + 1) % nv].f[0] - poly->points[k].f[0], dz = poly->points[(k + 1) % nv].f[1] - poly->points[k].f[1];
                cx += poly->points[k].f[0]; cz += poly->points[k].f[1];
                if (dx * dx + dz * dz > best) { best = dx * dx + dz * dz; lk = k; }
            }
            cx /= nv; cz /= nv;
            ex = poly->points[(lk + 1) % nv].f[0] - poly->points[lk].f[0]; ez = poly->points[(lk + 1) % nv].f[1] - poly->points[lk].f[1];
            el = sqrtf(ex * ex + ez * ez); if (el < 1e-3f) continue;
            a.x = cx + ez / el * 150.0f; a.z = cz - ex / el * 150.0f; b.x = cx - ez / el * 150.0f; b.z = cz + ex / el * 150.0f;
            a.y = b.y = (top + bottom) * 0.5f;
            s_SegRooms[0] = -1;
            before = propsBlock(&a, &b, cd, room, 0);
            sub_GAME_7F04DCB4(obj);
            after = propsBlock(&a, &b, cd, room, 0);
            panes++; if (before && !after) ok++;
            printf("ge: 3dv-glasstest: pane pad=%d centre=(%.0f,%.0f,%.0f) intact=%s shattered=%s", (int) obj->pad, cx, a.y, cz,
                   before ? "blocked" : "CLEAR", after ? "BLOCKED" : "clear");
            if (after && s_LastBlockProp) printf(" by prop type=%d obj=%d at (%.0f,%.0f,%.0f)", (int) s_LastBlockProp->type,
                   s_LastBlockProp->obj ? (int) s_LastBlockProp->obj->type : -1, s_LastBlockProp->pos.x, s_LastBlockProp->pos.y, s_LastBlockProp->pos.z);
            printf("\n");
        }
    }
    printf("ge: 3dv-glasstest: panes %d/%d ok, window doors %d/%d ok\n", ok, panes, dok, doors);
}

s32 mod3dvChrSeesBond(ChrRecord *self)
{
    coord3d eye;
    s32 r;
    if (!mod3dvActive()) return -1;
    {
        static s32 gt = -1; static void *done;
        if (gt < 0) gt = getenv("GE_3DV_GLASSTEST") != NULL;
        if (gt && done != (void *) g_CurrentSetup.propDefs) { done = g_CurrentSetup.propDefs; glassSelfTest(); }
    }
    chrEye(self, &eye);
    /* caller has done chrSetMoving(self, 0) + the Bond tank-flag toggle, like the stock test */
    r = bodyVisibleFrom(self, &eye, CDTYPE_OBJS | CDTYPE_DOORS | CDTYPE_CHRS | CDTYPE_PATHBLOCKER | CDTYPE_AIOPAQUE);
    if (dbgOn())
    {
        static s32 last[256];
        s32 s = (s32) ((u32) self->chrnum & 0xff);
        if (last[s] != r + 2)
        {
            last[s] = r + 2;
            printf("ge: 3dvision: chr %d sight=%d eye=(%.0f,%.0f,%.0f) bond=(%.0f,%.0f,%.0f)\n", (int) self->chrnum, (int) r,
                   eye.x, eye.y, eye.z, g_CurrentPlayer->prop->pos.x, g_CurrentPlayer->prop->pos.y, g_CurrentPlayer->prop->pos.z);
        }
    }
    return r;
}

s32 mod3dvMuzzleSeesBond(ChrRecord *self, coord3d *muzzle)
{
    s32 r;
    if (!mod3dvActive()) return -1;
    r = bodyVisibleFrom(self, muzzle, CDTYPE_OBJS | CDTYPE_DOORS | CDTYPE_CHRS | CDTYPE_PATHBLOCKER | CDTYPE_AIOPAQUE);
    if (dbgOn())
    {
        static s32 n[3];
        n[r + 1]++;
        if (((n[0] + n[1] + n[2]) % 20) == 1)
            printf("ge: 3dvision: shot lines clear=%d blocked=%d unknown=%d\n", n[2], n[1], n[0]);
    }
    return r;
}

s32 mod3dvInVerticalView(ChrRecord *self)
{
    coord3d eye, pts[3];
    f32 dx, dy, dz, h, pitch;
    if (!mod3dvActive()) return 1;
    chrEye(self, &eye);
    bondPoints(pts);
    dx = pts[1].x - eye.x; dy = pts[1].y - eye.y; dz = pts[1].z - eye.z;
    h = sqrtf(dx * dx + dz * dz);
    pitch = atan2f(dy, h) * (180.0f / 3.14159265f);
    /* a level head: about 60 degrees up, 70 down */
    return (pitch <= 60.0f && pitch >= -70.0f);
}

void mod3dvDbgCompare(ChrRecord *self, s32 stock, s32 v3d)
{
    static s32 n[2][2], calls;
    if (!dbgOn()) return;
    n[stock ? 1 : 0][v3d ? 1 : 0]++;
    if ((++calls % 200) == 1)
        printf("ge: 3dvision: sight stock/3d  0/0=%d 0/1=%d 1/0=%d 1/1=%d\n", n[0][0], n[0][1], n[1][0], n[1][1]);
}
