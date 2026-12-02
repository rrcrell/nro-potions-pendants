/* world.c - 123,787,956 sq km tropical megacontinent with scattered deserts & rare mountains,
 * Sandbanks Harbour arrival port (Sand and Sail Inn), boss lairs, and Subaquatic Sanctum hubs */
#include "pp.h"

Map  g_over, g_lair, g_hub;
Site g_lairs[NUM_BOSSES];
Site g_totems[MAX_TOTEMS]; int g_ntotems;
Site g_chests[MAX_CHESTS]; int g_nchests;
Spawn g_spawns[MAX_SPAWNS]; int g_nspawns;
u32  g_seed = 0x50503137u;
int  g_gateOpen = 0, g_bossDead = 0;

typedef struct { int x,y; float t; } Depleted;
#define MAX_DEP 128
static Depleted g_dep[MAX_DEP];

void nodes_clear(void){ memset(g_dep,0,sizeof(g_dep)); }
void nodes_update(float dt){
    for(int i=0;i<MAX_DEP;i++) if(g_dep[i].t>0){ g_dep[i].t-=dt; if(g_dep[i].t<=0) g_dep[i].t=0; }
}
int node_depleted(int x,int y){
    for(int i=0;i<MAX_DEP;i++) if(g_dep[i].t>0 && g_dep[i].x==x && g_dep[i].y==y) return 1;
    return 0;
}
void node_deplete(int x,int y,float secs){
    int slot=0;
    for(int i=0;i<MAX_DEP;i++){
        if(g_dep[i].t>0 && g_dep[i].x==x && g_dep[i].y==y){ g_dep[i].t=secs; return; }
        if(g_dep[i].t<=0) slot=i;
    }
    g_dep[slot].x=x; g_dep[slot].y=y; g_dep[slot].t=secs;
}

static void map_alloc(Map*m,int w,int h,int area,int biome){
    if(m->t) free(m->t);
    if(m->bio) free(m->bio);
    m->w=w; m->h=h; m->area=area; m->biome=biome;
    m->t=(u8*)calloc((size_t)w*h,1);
    m->bio=(u8*)calloc((size_t)w*h,1);
}
Map* area_map(int area){
    if(area==AREA_OVER) return &g_over;
    if(area>=AREA_HUB) return &g_hub;
    return &g_lair;
}
int map_get(const Map*m,int x,int y){
    if(!m || (unsigned)x>=(unsigned)m->w || (unsigned)y>=(unsigned)m->h) return T_ABYSS;
    int t = m->t[y*m->w+x];
    if(m==&g_over && (t>=T_HERB0 && t<=T_OHMITE) && node_depleted(x,y)) return T_DEPLETED;
    if(m==&g_lair && t==T_DGATE && g_gateOpen) return T_DGATE_OPEN;
    return t;
}
void map_set(Map*m,int x,int y,int t){
    if(m && (unsigned)x<(unsigned)m->w && (unsigned)y<(unsigned)m->h) m->t[y*m->w+x]=(u8)t;
}
int map_biome(const Map*m,int x,int y){
    if(!m || !m->bio || (unsigned)x>=(unsigned)m->w || (unsigned)y>=(unsigned)m->h) return m?m->biome:0;
    return m->bio[y*m->w+x];
}

int tile_walkable(int t,int mask){
    switch(t){
    case T_ABYSS: case T_TREE: case T_PINE: case T_DEADTREE: case T_ROCK: case T_ICEROCK:
    case T_MUSHROOM: case T_BONES: case T_CORAL: case T_DWALL: case T_DTORCH: case T_DGATE:
    case T_HWALL: case T_HMONO: case T_HSKILL: case T_HFORGE: case T_HCAUL: case T_HJEWEL:
    case T_HALTAR: case T_HDECOR:
        return 0;
    case T_RIVER: return (mask & GM_GOURD)!=0;
    case T_LAVA:  return (mask & GM_TREADS)!=0;
    case T_CHASM: return (mask & GM_GLIDER)!=0;
    default: return 1;
    }
}
int tile_walk_enemy(int t,int flyer){
    if(flyer) return t!=T_DWALL && t!=T_HWALL && t!=T_ABYSS;
    return tile_walkable(t,0) && t!=T_LAIR && t!=T_DPORTAL && t!=T_DEXIT && t!=T_INN;
}
float tile_speed(int t){
    if(t==T_TAR || t==T_MUD) return 0.72f;
    if(t==T_SHALLOW || t==T_RIVER) return 0.85f;
    if(t==T_ICE) return 1.15f;
    if(t==T_PATH || t==T_HRUG) return 1.12f;
    return 1.0f;
}
int map_walk_px(const Map*m,float x,float y,float r,int mask){
    float pts[4][2]={{x-r,y-r},{x+r,y-r},{x-r,y+r},{x+r,y+r}};
    for(int i=0;i<4;i++){
        int tx=(int)floorf(pts[i][0]/TILE), ty=(int)floorf(pts[i][1]/TILE);
        if(!tile_walkable(map_get(m,tx,ty),mask)) return 0;
    }
    return 0==0;
}
void move_slide(const Map*m,float*x,float*y,float dx,float dy,float r,int mask){
    if(map_walk_px(m,*x+dx,*y,r,mask)) *x+=dx;
    if(map_walk_px(m,*x,*y+dy,r,mask)) *y+=dy;
}
int map_los(const Map*m,float x0,float y0,float x1,float y1){
    float dx=x1-x0, dy=y1-y0, d=sqrtf(dx*dx+dy*dy);
    int n=(int)(d/8.0f)+1;
    for(int i=1;i<n;i++){
        float f=(float)i/n;
        int t=map_get(m,(int)((x0+dx*f)/TILE),(int)((y0+dy*f)/TILE));
        if(t==T_DWALL||t==T_HWALL||t==T_ROCK||t==T_TREE||t==T_PINE||t==T_ICEROCK) return 0;
    }
    return 1;
}

static float vnoise(float x,float y,u32 s){
    int ix=(int)floorf(x), iy=(int)floorf(y);
    float fx=x-ix, fy=y-iy;
    fx=fx*fx*(3-2*fx); fy=fy*fy*(3-2*fy);
    float a=(hash2(ix,iy,s)&0xFFFF)/65535.0f;
    float b=(hash2(ix+1,iy,s)&0xFFFF)/65535.0f;
    float c=(hash2(ix,iy+1,s)&0xFFFF)/65535.0f;
    float d=(hash2(ix+1,iy+1,s)&0xFFFF)/65535.0f;
    return lerpf(lerpf(a,b,fx),lerpf(c,d,fx),fy);
}
static float fbm(float x,float y,u32 s){
    return vnoise(x,y,s)*0.55f + vnoise(x*2.1f,y*2.1f,s+17)*0.30f + vnoise(x*4.3f,y*4.3f,s+43)*0.15f;
}

/* Biome centers on the 168x168 (123,787,956 sq km) predominantly tropical megacontinent:
 * Biomes 0..4 are expansive tropical regions; Biomes 5..8 are rare scattered desert & mountain pockets */
static const int BIO_POS[NUM_BIOMES][2]={
    {84, 96},  /* 0 Sandbanks Harbour (Coastal Arrival Port - Sand and Sail Inn) */
    {50, 92},  /* 1 Emerald Fern Jungle (west tropical jungle) */
    {122,94},  /* 2 Turquoise Lagoon (east tropical atolls) */
    {52,130},  /* 3 Mangrove Floodplain (south-west tropical swamp) */
    {118,128}, /* 4 Spore-Fern Rainforest (south-east tropical jungle) */
    {42, 52},  /* 5 Sunbleached Dune Pocket (scattered desert pocket) */
    {126,52},  /* 6 Volcanic Mountain Crag (rare mountain pocket) */
    {58, 22},  /* 7 High Alpine Peak (rare high mountain peak) */
    {112,22},  /* 8 Cloudspire Mountain (rare sky-mesa mountain) */
};

int nearest_inn_at(float x,float y){
    int tx=(int)(x/TILE), ty=(int)(y/TILE);
    int best=0, bestD=9999999;
    for(int i=0;i<g_ntotems;i++){
        int dx=g_totems[i].x-tx, dy=g_totems[i].y-ty;
        int d=dx*dx+dy*dy;
        if(d<bestD){ bestD=d; best=i; }
    }
    return best;
}

const char* region_name_at(const Map*m,float x,float y){
    if(m==&g_hub) return g_chars[g_prof.charId%NUM_CHARS].hubName;
    if(m==&g_lair){
        int b=clampi(g_area-1,0,NUM_BOSSES-1);
        if(b==HIVE_BOSS) return "The Crepulin Hive";
        return g_bosses[b].name;
    }
    int tx=clampi((int)(x/TILE),0,m->w-1), ty=clampi((int)(y/TILE),0,m->h-1);
    return g_biomes[map_biome(m,tx,ty)%NUM_BIOMES].name;
}

static void carve_road(Map*m,int x0,int y0,int x1,int y1){
    int steps=abs(x1-x0)+abs(y1-y0)+1;
    for(int i=0;i<=steps;i++){
        float f=(float)i/steps;
        int x=(int)(x0+(x1-x0)*f + sinf(f*PI_F*2)*1.5f);
        int y=(int)(y0+(y1-y0)*f + cosf(f*PI_F*2)*1.5f);
        for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
            int tx=x+dx, ty=y+dy;
            int cur=map_get(m,tx,ty);
            if(cur==T_RIVER||cur==T_LAVA||cur==T_CHASM||cur==T_ABYSS) continue;
            map_set(m,tx,ty,T_PATH);
        }
    }
}

void world_gen_overworld(Map*m,u32 seed){
    g_seed=seed;
    int W=168, H=168;
    map_alloc(m,W,H,AREA_OVER,0);
    g_ntotems=0; g_nchests=0; g_nspawns=0;
    nodes_clear();

    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        float nx=(x-W*0.5f)/(W*0.46f), ny=(y-H*0.5f)/(H*0.46f);
        float d=sqrtf(nx*nx+ny*ny);
        float coast=fbm(x*0.045f,y*0.045f,seed);
        if(d > 0.90f + (coast-0.5f)*0.22f){
            m->t[y*W+x]=T_ABYSS; m->bio[y*W+x]=2; continue;
        }
        /* Predominantly tropical landmass:
         * Default to nearest tropical biome (0..4), and only assign desert (5) or mountain (6..8)
         * within tight, rare radii around their pocket centers! */
        float wx=x+(fbm(x*0.06f,y*0.06f,seed+9)-0.5f)*16.0f;
        float wy=y+(fbm(x*0.06f,y*0.06f,seed+21)-0.5f)*16.0f;
        int best=1; float bestD=1e9f;
        for(int b=0;b<=4;b++){
            float dx=wx-BIO_POS[b][0], dy=wy-BIO_POS[b][1];
            float dd=dx*dx+dy*dy;
            if(dd<bestD){ bestD=dd; best=b; }
        }
        /* Check rare desert & mountain pockets (radius ~16 tiles each so continent stays ~78% tropical) */
        for(int b=5;b<NUM_BIOMES;b++){
            float dx=wx-BIO_POS[b][0], dy=wy-BIO_POS[b][1];
            float dd=dx*dx+dy*dy;
            if(dd < 17.5f*17.5f && dd < bestD){ bestD=dd; best=b; }
        }
        m->bio[y*W+x]=(u8)best;
        const BiomeDef*bd=&g_biomes[best];
        float detail=fbm(x*0.14f,y*0.14f,seed+77);
        u8 tile = (detail>0.52f)? bd->alt : bd->base;
        /* Tropical beaches & turquoise shallows along the coast */
        if(d > 0.83f + (coast-0.5f)*0.20f) tile = (best==7)?T_ICE:((detail>0.45f)?T_SHALLOW:T_SAND);
        m->t[y*W+x]=tile;

        /* Zelda-style progression barriers dividing the continent tiers:
         * - Southern Tropical River (requires Hydro-Ballast Gourd)
         * - Northern Volcanic Rift around desert/crag pockets (requires Dihydroxyferric Treads)
         * - Far-North High-Mountain Chasm (requires Hydro-Foil Glider)
         */
        float rivy = 113.0f + sinf(x*0.09f)*3.5f;
        if(fabsf(y-rivy)<1.45f) m->t[y*W+x]=T_RIVER;
        float lavy = 71.0f + cosf(x*0.08f)*3.0f;
        if(fabsf(y-lavy)<1.35f) m->t[y*W+x]=T_LAVA;
        float chay = 35.0f + sinf(x*0.10f+1.0f)*2.5f;
        if(fabsf(y-chay)<1.35f) m->t[y*W+x]=T_CHASM;
    }

    /* Roads linking Inns across the megacontinent */
    int links[][2]={{0,1},{0,2},{0,3},{0,4},{1,5},{2,6},{5,7},{6,8},{7,8},{5,6},{3,4}};
    for(unsigned i=0;i<sizeof(links)/sizeof(links[0]);i++){
        int a=links[i][0], b=links[i][1];
        carve_road(m,BIO_POS[a][0],BIO_POS[a][1],BIO_POS[b][0],BIO_POS[b][1]);
    }

    /* Scatter obstacles, herbs, ores, fluid springs, ohmite craters */
    for(int y=8;y<H-8;y++)for(int x=8;x<W-8;x++){
        int t=m->t[y*W+x];
        int b=m->bio[y*W+x];
        const BiomeDef*bd=&g_biomes[b];
        if(t!=bd->base && t!=bd->alt) continue;
        u32 h=hash2(x,y,seed+303);
        int r=h%1000;
        if(r<65) m->t[y*W+x]=bd->obst;
        else if(r<78) m->t[y*W+x]=(u8)(T_HERB0 + bd->herb);
        else if(r<90) m->t[y*W+x]=(u8)(T_ORE0  + bd->ore);
        else if(r<94) m->t[y*W+x]=(u8)(T_SPRING0 + (h/1000)%3);
        else if(r<97 && bd->tier>=1) m->t[y*W+x]=T_OHMITE;
    }

    /* Place 9 Inns (one per region; Inn 0 is Sand and Sail Inn at Sandbanks Harbour) + 17 Boss Lairs */
    for(int b=0;b<NUM_BIOMES;b++){
        int tx=BIO_POS[b][0], ty=BIO_POS[b][1]-2;
        for(int dy=-2;dy<=5;dy++)for(int dx=-3;dx<=3;dx++) map_set(m,tx+dx,ty+dy,b==0?T_SAND:T_PATH);
        map_set(m,tx,ty,T_INN);
        if(g_ntotems<MAX_TOTEMS){ g_totems[g_ntotems].x=tx; g_totems[g_ntotems].y=ty; g_totems[g_ntotems].region=b; g_ntotems++; }

        const BiomeDef*bd=&g_biomes[b];
        for(int k=0;k<bd->nboss;k++){
            int bossIdx=bd->bosses[k];
            int lx=BIO_POS[b][0] + (k==0?-10:10);
            int ly=BIO_POS[b][1] + (b>=7?-4:6);
            lx=clampi(lx,12,W-12); ly=clampi(ly,12,H-12);
            for(int dy=-2;dy<=2;dy++)for(int dx=-2;dx<=2;dx++) map_set(m,lx+dx,ly+dy,g_biomes[b].base);
            map_set(m,lx,ly,T_LAIR);
            map_set(m,lx,ly+1,T_PATH);
            g_lairs[bossIdx].x=lx; g_lairs[bossIdx].y=ly; g_lairs[bossIdx].region=b;
        }
    }

    /* Sandbanks Harbour (Inn 0: Sand and Sail Inn) - Subaquatic arrival lagoon, wooden pier, starter resources */
    m->spawnX = g_totems[0].x;
    m->spawnY = g_totems[0].y + 1;
    for(int dy=-5;dy<=6;dy++)for(int dx=-6;dx<=6;dx++){
        int sx=m->spawnX+dx, sy=m->spawnY+dy;
        if(dy>=3) map_set(m,sx,sy,(abs(dx)<=1)?T_PATH:T_SHALLOW); /* Harbour lagoon & landing pier */
        else if(dx!=0 || dy!=-1) map_set(m,sx,sy,(abs(dx)<=1||abs(dy)<=1)?T_PATH:T_SAND);
    }
    map_set(m,g_totems[0].x,g_totems[0].y,T_INN);
    map_set(m,m->spawnX+4,m->spawnY-2,T_SPRING0);
    map_set(m,m->spawnX+5,m->spawnY-2,T_SPRING1);
    map_set(m,m->spawnX+6,m->spawnY-2,T_SPRING2);
    map_set(m,m->spawnX-4,m->spawnY-2,T_OHMITE);
    map_set(m,m->spawnX-5,m->spawnY-2,T_HERB0);
    map_set(m,m->spawnX-6,m->spawnY-2,T_ORE0);
    /* Widen the landing pier beneath the waterfront residents. */
    for(int dy=3;dy<=4;dy++)for(int dx=-2;dx<=2;dx++)
        map_set(m,g_totems[0].x+dx,g_totems[0].y+dy,T_PATH);

    /* Treasure chests across the megacontinent */
    for(int i=0;i<MAX_CHESTS;i++){
        int b=i%NUM_BIOMES;
        u32 h=hash2(i,b,seed+999);
        int cx=clampi(BIO_POS[b][0]+(int)(h%29)-14,10,W-10);
        int cy=clampi(BIO_POS[b][1]+(int)((h>>8)%25)-12,10,H-10);
        int town=0;
        for(int j=0;j<g_ntotems;j++)
            if(abs(cx-g_totems[j].x)<=3 && cy>=g_totems[j].y && cy<=g_totems[j].y+5) town=1;
        if(town) continue;
        int cur=map_get(m,cx,cy);
        if(cur==T_LAIR||cur==T_INN||cur==T_RIVER||cur==T_LAVA||cur==T_CHASM||cur==T_ABYSS) continue;
        map_set(m,cx,cy,T_CHEST);
        g_chests[g_nchests].x=cx; g_chests[g_nchests].y=cy; g_chests[g_nchests].region=b;
        g_nchests++;
    }

    /* Enemy spawn points across all 9 regions (covers all 47 varieties) */
    for(int y=10;y<H-10 && g_nspawns<MAX_SPAWNS;y+=4){
        for(int x=10;x<W-10 && g_nspawns<MAX_SPAWNS;x+=4){
            if(abs(x-m->spawnX)<9 && abs(y-m->spawnY)<9) continue;
            int t=map_get(m,x,y);
            if(!tile_walk_enemy(t,0)) continue;
            u32 h=hash2(x,y,seed+555);
            if((h%100) >= 28) continue;
            int b=map_biome(m,x,y);
            u8 et = g_biomes[b].enemies[(h>>8)%5];
            if((h%100)==0) et = (u8)(45 + ((h>>16)&1));
            /* Drakkin war-bands roam the high places */
            if(b>=6 && ((h>>20)%5)==0) et = (u8)(b==6 ? EN_DRAKKIN0 + ((h>>24)&1) : EN_DRAKKIN0 + b-5);
            g_spawns[g_nspawns].x=(i16)x;
            g_spawns[g_nspawns].y=(i16)y;
            g_spawns[g_nspawns].type=et;
            g_nspawns++;
        }
    }
}

void world_gen_lair(Map*m,u32 seed,int boss){
    boss=clampi(boss,0,NUM_BOSSES-1);
    int bio=g_bosses[boss].biome;
    int W=40, H=44;
    map_alloc(m,W,H,boss+1,bio);
    gfx_build_area_tiles(boss==HIVE_BOSS ? HIVE_BOSS : bio);
    g_gateOpen=0; g_bossDead=0;

    for(int y=0;y<H;y++)for(int x=0;x<W;x++){ m->t[y*W+x]=T_DWALL; m->bio[y*W+x]=(u8)bio; }
    for(int y=4;y<=20;y++)for(int x=6;x<=33;x++) map_set(m,x,y,T_DFLOOR);
    for(int y=21;y<=25;y++)for(int x=18;x<=21;x++) map_set(m,x,y,T_DFLOOR);
    for(int x=18;x<=21;x++) map_set(m,x,22,T_DGATE);
    for(int y=26;y<=39;y++)for(int x=12;x<=27;x++) map_set(m,x,y,T_DFLOOR);
    for(int y=28;y<=36;y++)for(int x=4;x<=11;x++)  map_set(m,x,y,T_DFLOOR);
    for(int y=28;y<=36;y++)for(int x=28;x<=35;x++) map_set(m,x,y,T_DFLOOR);

    int tx[]={7,14,25,32,13,26};
    for(int i=0;i<6;i++){ map_set(m,tx[i],4,T_DTORCH); map_set(m,tx[i],26,T_DTORCH); }
    map_set(m,11,10,T_DWALL); map_set(m,28,10,T_DWALL);
    map_set(m,11,15,T_DWALL); map_set(m,28,15,T_DWALL);

    map_set(m,5,30,T_OHMITE);
    map_set(m,34,30,(u8)(T_SPRING0+(boss%3)));
    map_set(m,5,34,(u8)(T_HERB0+g_biomes[bio].herb));
    map_set(m,34,34,(u8)(T_ORE0+g_biomes[bio].ore));

    m->spawnX=20; m->spawnY=37;
    if(boss!=HIVE_BOSS){ /* no way out of the Hive but through its Matriarch */
        map_set(m,20,39,T_DEXIT);
        map_set(m,19,39,T_DEXIT);
    }
    (void)seed;
}

void world_gen_hub(Map*m,int ch){
    ch=clampi(ch,0,NUM_CHARS-1);
    int W=26, H=20;
    map_alloc(m,W,H,AREA_HUB+ch,0);
    gfx_build_hub_tiles(ch);
    for(int y=0;y<H;y++)for(int x=0;x<W;x++){
        int wall = (x<=1||x>=W-2||y<=1||y>=H-2);
        m->t[y*W+x]=wall?T_HWALL:T_HFLOOR;
    }
    for(int y=6;y<=13;y++)for(int x=6;x<=19;x++) map_set(m,x,y,T_HRUG);

    /* The 6 Subaquatic Sanctum Stations + Return/Escape Hatch Portal */
    map_set(m, 6, 4, T_HMONO);   /* Attribute Monolith */
    map_set(m,10, 4, T_HSKILL);  /* Skill & Ability Totem */
    map_set(m,15, 4, T_HFORGE);  /* Hydraulic & Dihydroxyferric Forge */
    map_set(m,19, 4, T_HCAUL);   /* Alchemy Cauldron (Potions: Vitae + Herbs) */
    map_set(m, 6,15, T_HJEWEL);  /* Jeweler Bench (Pendants: Lumen + Ores) */
    map_set(m,19,15, T_HALTAR);  /* Infusion Altar (Serums: Ichor + Socket Ohms: Ohmite) */
    map_set(m,13,10, T_HPORTAL); /* Wake / Rejoin Party Hatch (triggers Sliding Block Escape Puzzle on co-op death!) */

    map_set(m,3,3,T_HDECOR); map_set(m,W-4,3,T_HDECOR);
    map_set(m,3,H-4,T_HDECOR); map_set(m,W-4,H-4,T_HDECOR);
    m->spawnX=13; m->spawnY=12;
}
