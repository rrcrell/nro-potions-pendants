/* fauna.c - benign local flora & fauna of the Megacontinent.
 * Purely cosmetic and local to each player (never networked): critters wander, flee
 * from heroes, and show their name when a hero stands close, so explorers can learn them. */
#include "pp.h"

enum { FK_BUTTERFLY, FK_CRAB, FK_FROG, FK_BIRD, FK_FIREFLY, FK_SKINK, FK_HARE, FK_BLOOM, FK_GLOWCAP, FK_MOTE };
typedef struct { const char *name; u8 kind; u32 c1, c2; } FaunaDef;
/* 3 fauna + 2 flora per biome */
static const FaunaDef g_fauna[NUM_BIOMES][5] = {
 {{"Harbour Hermit Crab",FK_CRAB,C3(235,140,90),C3(250,230,190)},{"Sandpiper Chick",FK_BIRD,C3(210,190,150),C3(120,90,60)},{"Driftwing Butterfly",FK_BUTTERFLY,C3(90,200,250),C3(250,250,255)},
  {"Sea-Thrift Bloom",FK_BLOOM,C3(250,150,190),C3(70,150,70)},{"Salt-Bell Lily",FK_BLOOM,C3(250,250,230),C3(80,160,90)}},
 {{"Emerald Tree Frog",FK_FROG,C3(80,220,90),C3(250,90,60)},{"Fernback Skink",FK_SKINK,C3(70,150,90),C3(220,240,120)},{"Canopy Swallowtail",FK_BUTTERFLY,C3(250,210,60),C3(40,40,40)},
  {"Torchlily",FK_BLOOM,C3(250,120,40),C3(50,140,50)},{"Fiddlehead Curl",FK_BLOOM,C3(140,220,90),C3(60,120,50)}},
 {{"Lagoon Fiddler Crab",FK_CRAB,C3(90,170,230),C3(250,230,90)},{"Coral Wren",FK_BIRD,C3(250,130,140),C3(250,250,250)},{"Tidepool Skipper",FK_FROG,C3(120,210,200),C3(250,250,230)},
  {"Sea Anemone Tuft",FK_BLOOM,C3(250,110,180),C3(250,200,230)},{"Brine Kelp Frond",FK_BLOOM,C3(90,170,110),C3(160,220,150)}},
 {{"Mangrove Mudskipper",FK_FROG,C3(140,130,90),C3(220,210,160)},{"Lantern Firefly",FK_FIREFLY,C3(250,240,120),C3(180,250,120)},{"Heron Fledgling",FK_BIRD,C3(220,225,230),C3(90,100,120)},
  {"Bog Lotus",FK_BLOOM,C3(250,200,220),C3(60,120,70)},{"Pitcher Cup",FK_BLOOM,C3(170,70,90),C3(100,160,80)}},
 {{"Glowmoth Larva",FK_SKINK,C3(140,240,220),C3(250,250,250)},{"Spore Sprite",FK_MOTE,C3(220,150,250),C3(250,230,255)},{"Lumen Snail Frog",FK_FROG,C3(110,200,250),C3(250,150,250)},
  {"Glowcap Cluster",FK_GLOWCAP,C3(120,240,230),C3(230,250,250)},{"Veilshroom",FK_GLOWCAP,C3(240,140,220),C3(250,230,250)}},
 {{"Dune Jerboa",FK_HARE,C3(220,180,120),C3(250,240,220)},{"Amber Gecko",FK_SKINK,C3(240,180,60),C3(150,90,40)},{"Mirage Moth",FK_BUTTERFLY,C3(240,220,170),C3(200,140,80)},
  {"Barrel Cactus Bloom",FK_BLOOM,C3(250,90,120),C3(110,160,80)},{"Desert Star",FK_BLOOM,C3(250,240,140),C3(150,160,90)}},
 {{"Cinder Skink",FK_SKINK,C3(60,50,50),C3(250,130,50)},{"Ash Finch",FK_BIRD,C3(120,110,110),C3(250,120,60)},{"Ember Mote",FK_MOTE,C3(250,170,60),C3(250,240,170)},
  {"Fireweed",FK_BLOOM,C3(230,80,140),C3(90,110,70)},{"Basalt Lichen",FK_GLOWCAP,C3(190,200,120),C3(120,120,90)}},
 {{"Snowshoe Hare",FK_HARE,C3(245,248,252),C3(160,170,190)},{"Crag Ptarmigan",FK_BIRD,C3(230,235,240),C3(120,130,150)},{"Frost Ermine",FK_SKINK,C3(250,250,250),C3(30,30,30)},
  {"Edelweiss",FK_BLOOM,C3(250,250,240),C3(140,170,140)},{"Ice-Bell Flower",FK_BLOOM,C3(150,200,250),C3(120,160,150)}},
 {{"Mesa Pika",FK_HARE,C3(190,140,110),C3(240,210,180)},{"Updraft Swift",FK_BIRD,C3(70,90,140),C3(250,250,250)},{"Cloud Skipper",FK_BUTTERFLY,C3(230,240,255),C3(150,170,240)},
  {"Sky Thistle",FK_BLOOM,C3(170,120,240),C3(110,150,100)},{"Windharp Grass",FK_BLOOM,C3(230,210,140),C3(170,150,90)}},
};

#define MAX_FAUNA 28
typedef struct { u8 active, biome, idx, flee; float x, y, vx, vy, t, ph; } Critter;
static Critter g_cr[MAX_FAUNA];
static float g_lastT = 0;
static u32 g_frng = 12345;
static float fr(void){ g_frng = hash32(g_frng + 0x9e3779b9u); return (g_frng & 0xFFFF) / 65535.0f; }

static void spawn(Critter *c, const Map *m, int camx, int camy){
    for(int tries = 0; tries < 6; tries++){
        float x = camx - 40 + fr() * (SCR_W + 80), y = camy - 40 + fr() * (SCR_H + 80);
        int tx = (int)(x / TILE), ty = (int)(y / TILE);
        if(tx < 0 || ty < 0 || tx >= m->w || ty >= m->h) continue;
        if(!tile_walkable(map_get(m, tx, ty), 0)) continue;
        memset(c, 0, sizeof(*c));
        c->active = 1; c->x = x; c->y = y; c->biome = (u8)(map_biome(m, tx, ty) % NUM_BIOMES);
        c->idx = (u8)(fr() * 5) % 5; c->ph = fr() * 6.28f; c->t = fr() * 2;
        return;
    }
}

static void draw_critter(const Critter *c, int sx, int sy, float time){
    const FaunaDef *d = &g_fauna[c->biome][c->idx];
    float w = sinf(time * 14 + c->ph);
    switch(d->kind){
    case FK_BUTTERFLY: { int f = w > 0 ? 2 : 1; sy += (int)(sinf(time * 3 + c->ph) * 3) - 6;
        gfx_rect(sx - 1 - f, sy - 1, f, 2, d->c1); gfx_rect(sx + 1, sy - 1, f, 2, d->c1); gfx_pset(sx, sy, d->c2); gfx_pset(sx, sy - 1, d->c2); } break;
    case FK_CRAB: gfx_rect(sx - 2, sy - 1, 5, 2, d->c1); gfx_pset(sx - 3, sy - 2, d->c1); gfx_pset(sx + 3, sy - 2, d->c1); gfx_pset(sx - 1, sy - 2, d->c2); gfx_pset(sx + 1, sy - 2, d->c2);
        if(w > 0){ gfx_pset(sx - 3, sy + 1, d->c1); gfx_pset(sx + 3, sy + 1, d->c1); } break;
    case FK_FROG: { int hop = c->flee || fmodf(time + c->ph, 2.0f) < 0.25f ? 2 : 0;
        gfx_rect(sx - 2, sy - 2 - hop, 4, 3, d->c1); gfx_pset(sx - 2, sy - 3 - hop, d->c2); gfx_pset(sx + 1, sy - 3 - hop, d->c2); } break;
    case FK_BIRD: { int up = c->flee ? (int)(c->t * 20) : 0; gfx_rect(sx - 1, sy - 2 - up, 3, 2, d->c1); gfx_pset(sx + 2, sy - 2 - up, C3(240,180,60)); gfx_pset(sx - 1, sy - 3 - up, d->c2);
        if(c->flee){ gfx_pset(sx - 2, sy - 3 - up + (w > 0), d->c2); gfx_pset(sx + 2, sy - 3 - up + (w > 0), d->c2); } } break;
    case FK_FIREFLY: case FK_MOTE: { int a = 140 + (int)(w * 90); sy += (int)(sinf(time * 2 + c->ph) * 4) - 8;
        gfx_circle_a(sx, sy, 2, d->c2, a / 3); gfx_pset(sx, sy, d->c1); } break;
    case FK_SKINK: gfx_rect(sx - 2, sy - 1, 4, 1, d->c1); gfx_pset(sx + 2, sy - 1, d->c2); gfx_pset(sx - 3, sy, d->c1); gfx_pset(sx - 1, sy + (w > 0 ? 0 : -2), d->c1); break;
    case FK_HARE: { int hop = c->flee && w > 0 ? 2 : 0; gfx_rect(sx - 2, sy - 3 - hop, 4, 3, d->c1); gfx_pset(sx + 1, sy - 5 - hop, d->c1); gfx_pset(sx + 1, sy - 4 - hop, d->c2); gfx_pset(sx - 2, sy - 2 - hop, d->c2); } break;
    case FK_BLOOM: { int sway = (int)(sinf(time * 1.5f + c->ph) * 1.2f);
        gfx_line(sx, sy, sx + sway, sy - 5, d->c2); gfx_pset(sx - 1, sy - 2, d->c2);
        gfx_pset(sx + sway, sy - 7, d->c1); gfx_pset(sx + sway - 1, sy - 6, d->c1); gfx_pset(sx + sway + 1, sy - 6, d->c1); gfx_pset(sx + sway, sy - 5, d->c1); gfx_pset(sx + sway, sy - 6, C3(255,240,150)); } break;
    case FK_GLOWCAP: { int a = 70 + (int)((sinf(time * 1.2f + c->ph) + 1) * 40);
        gfx_circle_a(sx, sy - 3, 4, d->c1, a / 2); gfx_rect(sx - 2, sy - 4, 4, 2, d->c1); gfx_pset(sx - 1, sy - 2, d->c2); gfx_pset(sx + 2, sy - 3, d->c1); gfx_rect(sx + 2, sy - 2, 2, 1, d->c1); } break;
    }
}

void fauna_render(const Map *m, int camx, int camy, float time){
    float dt = clampf(time - g_lastT, 0, 0.1f); g_lastT = time;
    float px = g_lp.x, py = g_lp.y;
    int nearest = -1; float nd = 22 * 22;
    for(int i = 0; i < MAX_FAUNA; i++){
        Critter *c = &g_cr[i];
        if(!c->active || c->x < camx - 80 || c->x > camx + SCR_W + 80 || c->y < camy - 80 || c->y > camy + SCR_H + 80){ spawn(c, m, camx, camy); continue; }
        const FaunaDef *d = &g_fauna[c->biome][c->idx];
        int flora = d->kind >= FK_BLOOM && d->kind != FK_MOTE;
        float dx = c->x - px, dy = c->y - py, dd = dx * dx + dy * dy;
        if(!flora){
            if(dd < 34 * 34 && !c->flee){ float l = sqrtf(dd) + 0.1f; c->flee = 1; c->vx = dx / l * 60; c->vy = dy / l * 60; c->t = 0; }
            c->t += dt;
            if(c->flee){ if(c->t > 1.2f){ c->flee = 0; c->vx = c->vy = 0; } }
            else if(c->t > 1.6f){ c->t = 0; float a = fr() * 6.28f, sp = fr() < 0.4f ? 0 : 12; c->vx = cosf(a) * sp; c->vy = sinf(a) * sp; }
            float nx = c->x + c->vx * dt, ny = c->y + c->vy * dt;
            int fly = d->kind == FK_BUTTERFLY || d->kind == FK_FIREFLY || d->kind == FK_MOTE || d->kind == FK_BIRD;
            if(fly || tile_walkable(map_get(m, (int)(nx / TILE), (int)(ny / TILE)), 0)){ c->x = nx; c->y = ny; }
            else { c->vx = -c->vx; c->vy = -c->vy; }
            if(d->kind == FK_FIREFLY && g_dayTime > 0.25f && g_dayTime < 0.7f && !c->flee) { /* fireflies rest by day */ }
        }
        if(dd < nd){ nd = dd; nearest = i; }
        view_stand((int)c->x - camx, (int)c->y - camy + 1);
        draw_critter(c, (int)c->x - camx, (int)c->y - camy, time);
        view_stand_end();
    }
    if(nearest >= 0){
        const Critter *c = &g_cr[nearest];
        view_stand((int)c->x - camx, (int)c->y - camy + 1);
        gfx_textc((int)c->x - camx, (int)c->y - camy - 18, g_fauna[c->biome][c->idx].name, C3(200,255,210));
        view_stand_end();
    }
}
