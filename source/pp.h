/*  potions&pendants  -  shared declarations
 *  Native Win32 2D action-RPG, up to 4 player online co-op.
 */
#ifndef PP_H
#define PP_H
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>

typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32;
typedef int16_t i16; typedef int32_t i32; typedef int8_t i8;

#define GAME_TITLE   "potions&pendants"
#define GAME_VERSION 4
#define SCR_W 384
#define SCR_H 216
#define TILE 16
#define MAX_PLAYERS 4
#define NUM_CHARS 4
#define NUM_BOSSES 18            /* 17 world bosses + the Crepulin Hive zone boss */
#define NUM_WORLD_BOSSES 17
#define HIVE_BOSS 17
#define AREA_HIVE (HIVE_BOSS+1)   /* underworld afterlife: slay its boss to revive */
#define NUM_ENEMY_TYPES 54
#define EN_DRAKKIN0 47            /* 47..50 Drakkin dragon-lizardmen */
#define EN_CREPULIN0 51           /* 51..53 Crepulin Hive revenants */
#define NUM_BIOMES 9
#define NUM_INNS 9
#define CONTINENT_SQKM 123787956ULL
#define PI_F 3.14159265f
#define NET_PORT 27777

static inline float clampf(float v,float a,float b){return v<a?a:(v>b?b:v);}
static inline int   clampi(int v,int a,int b){return v<a?a:(v>b?b:v);}
static inline float lerpf(float a,float b,float t){return a+(b-a)*t;}
static inline float frand(void){return (float)rand()/(float)RAND_MAX;}
static inline float frange(float a,float b){return a+(b-a)*frand();}
static inline u32 hash32(u32 x){x^=x>>16;x*=0x7feb352dU;x^=x>>15;x*=0x846ca68bU;x^=x>>16;return x;}
static inline u32 hash2(int x,int y,u32 s){return hash32((u32)x*73856093U ^ (u32)y*19349663U ^ s*83492791U);}

/* ================= platform ================= */
enum { BTN_UP,BTN_DOWN,BTN_LEFT,BTN_RIGHT,BTN_ATTACK,BTN_DODGE,BTN_AB1,BTN_AB2,BTN_AB3,
       BTN_POTION,BTN_CYCLEP,BTN_GADGET,BTN_CYCLEG,BTN_INTERACT,BTN_MENU,BTN_MAP,BTN_COUNT };
typedef struct { u8 down[BTN_COUNT]; u8 pressed[BTN_COUNT]; u8 repeat[BTN_COUNT]; } Input;
extern Input g_in;
extern u32 g_fb[SCR_W*SCR_H];
extern int g_quit;
int    plat_pop_char(void);
double plat_time(void);

/* ================= sound ================= */
enum { SFX_SWING,SFX_HIT,SFX_HURT,SFX_DODGE,SFX_PICKUP,SFX_CAST,SFX_MENU,SFX_CONFIRM,
       SFX_DENY,SFX_BOOM,SFX_LEVEL,SFX_BOSS,SFX_TELE,SFX_SHOOT,SFX_COUNT };
void snd_init(void); void snd_update(void); void snd_play(int id); void snd_music(int mood);

/* ================= graphics ================= */
#define C3(r,g,b) (0xFF000000u|((u32)(r)<<16)|((u32)(g)<<8)|(u32)(b))
#define COL_WHITE C3(255,255,255)
#define COL_BLACK C3(0,0,0)
typedef struct { int w,h; u32 *px; } Sprite;
typedef struct { float x,y,r; float cr,cg,cb; } Light;

void gfx_init(void);
void gfx_clear(u32 c);
void gfx_pset(int x,int y,u32 c);
void gfx_blend(int x,int y,u32 c,int a);
void gfx_rect(int x,int y,int w,int h,u32 c);
void gfx_rect_a(int x,int y,int w,int h,u32 c,int a);
void gfx_frame(int x,int y,int w,int h,u32 c);
void gfx_circle_a(int cx,int cy,int r,u32 c,int a);
void gfx_ring(int cx,int cy,int r,u32 c,int a);
void gfx_ellipse_a(int cx,int cy,int rx,int ry,u32 c,int a);
void gfx_line(int x0,int y0,int x1,int y1,u32 c);
void gfx_line_a(int x0,int y0,int x1,int y1,u32 c,int a);
void gfx_arc_a(int cx,int cy,float r0,float r1,float a0,float a1,u32 c,int a);
void gfx_quad_line_a(float x,float y,float ang,float len,float w,u32 c,int a);
int  gfx_text(int x,int y,const char*s,u32 c);
int  gfx_text_sh(int x,int y,const char*s,u32 c);
int  gfx_textw(const char*s);
void gfx_textc(int cx,int y,const char*s,u32 c);
void gfx_text_wrap(int x,int y,int w,const char*s,u32 c);
void gfx_panel(int x,int y,int w,int h);
void gfx_bar(int x,int y,int w,int h,float f,u32 c,u32 bg);
void spr_draw(const Sprite*s,int x,int y,int flip,int scale,int flash,int alpha);
void gfx_lighting(float amb_r,float amb_g,float amb_b,const Light*l,int n,int camx,int camy);
void gfx_vignette(int strength);
void gfx_build_area_tiles(int biome);
void gfx_build_hub_tiles(int ch);
void gfx_draw_tile(int t,int ground,int x,int y,float time);
void gfx_draw_icon(int kind,int idx,int x,int y);
#define HERO_FRAMES 4
extern Sprite g_charSpr[NUM_CHARS][HERO_FRAMES];
extern Sprite g_charPortrait[NUM_CHARS];
extern Sprite g_enemySpr[NUM_ENEMY_TYPES];
extern Sprite g_bossSpr[NUM_BOSSES];
extern u32 g_tileMapColor[];

/* ================= data ================= */
enum { A_VIT,A_STR,A_AGI,A_FOC,A_END,A_COUNT };
enum { R_VITAE,R_LUMEN,R_ICHOR,
       R_FERNROOT,R_EMBERLEAF,R_FROSTCAP,R_MOSSBLOOM,
       R_AMBERITE,R_JADEITE,R_BLOODSTONE,R_SKYQUARTZ,
       R_BONE,R_HIDE,R_FLINT,R_OBSIDIAN,R_RESIN,R_FANG,R_COUNT };
#define RES_OHMITE 200
typedef struct { u8 r[4]; u8 q[4]; } Recipe;

enum { WK_AXE, WK_MAUL, WK_STAFF, WK_SPEAR };
typedef struct {
    const char *name,*title,*desc,*hubName;
    int   baseAttr[A_COUNT];
    float baseHp, atkSta, atkRange;
    int   weaponKind;
    u32   pal[6];
} CharDef;
extern const CharDef g_chars[NUM_CHARS];
extern const char *g_attrName[A_COUNT];
extern const char *g_attrDesc[A_COUNT];
extern const char *g_innNames[NUM_INNS];
extern const char *g_innSub[NUM_INNS];

/* elements / on-hit bits */
enum { E_POISON=1,E_BURN=2,E_FROST=4,E_LEECH=8,E_SHOCK=16,E_STAGGER=32,E_RAD=64,E_CRIT=128 };
/* passive stat kinds */
enum { ST_HP,ST_DMG,ST_STA,ST_REGEN,ST_ATB,ST_DEF,ST_CRIT,ST_SPEED,ST_LEECH,ST_STACOST,ST_SPELL,ST_POSTURE,ST_COUNT };
/* ability shapes */
enum { SH_ARC,SH_NOVA,SH_PROJ,SH_LINE,SH_DASH,SH_RAIN,SH_HEAL,SH_BUFF };
typedef struct {
    const char *name;
    u8 stat; float val;            /* passive */
    u8 shape; u8 cost; float power; float range; u8 elem; u8 param; /* ability */
} SkillNode;
typedef struct { const char *name; u8 isAbility; SkillNode n[4]; } SkillTree;
extern const SkillTree g_trees[NUM_CHARS][6];
extern const int g_skillCost[4];
extern const char *g_statName[ST_COUNT];

enum { AR_RAPTOR,AR_BEETLE,AR_SLIME,AR_BIRD,AR_BEAST,AR_PLANT,AR_SERPENT,AR_GOLEM,AR_BAT,AR_CAVEMAN,AR_CRAB,AR_SPIRIT,AR_DRAKKIN,AR_COUNT };
enum { BH_CHASER,BH_CHARGER,BH_SHOOTER,BH_HOPPER,BH_FLYER,BH_BURROW,BH_TURRET };
typedef struct {
    const char *name; u8 arch,beh,biome; u32 c1,c2,c3;
    float hp,dmg,speed; u8 big; u8 xp; u8 drop,drop2; u8 elem;
} EnemyDef;
extern const EnemyDef g_enemies[NUM_ENEMY_TYPES];
enum { P_SLAM=1,P_CHARGE=2,P_SPREAD=4,P_RING=8,P_SUMMON=16,P_QUAKE=32,P_LEAP=64 };
typedef struct {
    const char *name,*title; u8 arch,biome; u32 c1,c2,c3;
    float hp,dmg,speed; u16 patterns; u8 minion; int xp;
} BossDef;
extern const BossDef g_bosses[NUM_BOSSES];
typedef struct {
    const char *name; u8 tier; u8 base,alt,obst,herb,ore; u32 col;
    u8 enemies[5]; u8 nboss; u8 bosses[2]; u8 mood;
} BiomeDef;
extern const BiomeDef g_biomes[NUM_BIOMES];

typedef struct { const char *name; float dmg; Recipe cost; } WeaponDef;
typedef struct { const char *name; float def,hp; Recipe cost; } ArmourDef;
typedef struct { const char *name,*desc; Recipe cost; int upg; } ItemDef;
typedef struct { const char *name,*desc; Recipe cost; int ohmite; } OhmDef;
#define NUM_WEAPON_TIERS 4
#define NUM_ARMOURS 4
#define NUM_GADGETS 5
#define NUM_POTIONS 6
#define NUM_PENDANTS 7
#define NUM_SERUMS 7
#define NUM_OHMS 5
extern const WeaponDef g_weapons[NUM_CHARS][NUM_WEAPON_TIERS];
extern const ArmourDef g_armours[NUM_ARMOURS];
extern const ItemDef g_gadgets[NUM_GADGETS];
extern const ItemDef g_potions[NUM_POTIONS];
extern const ItemDef g_pendants[NUM_PENDANTS];
extern const ItemDef g_serums[NUM_SERUMS];
extern const OhmDef  g_ohms[NUM_OHMS];
extern const char *g_resName[R_COUNT];
enum { G_GOURD,G_TREADS,G_GLIDER,G_BOLA,G_FIREPOT };
enum { PO_HEAL,PO_STAMINA,PO_HASTE,PO_FROSTSKIN,PO_RAGE,PO_PHOENIX };
enum { PE_VIGOR,PE_GALE,PE_FOCUS,PE_FEROCITY,PE_BULWARK,PE_LEECH,PE_ENDURE };
enum { SE_VENOM,SE_SEAR,SE_RIME,SE_SANGUINE,SE_STORM,SE_BRUTE,SE_KEEN };
enum { OH_OVERCHARGE,OH_FLUX,OH_ISOTOPE,OH_GAMMA,OH_HALFLIFE };

/* ================= world ================= */
enum {
 T_ABYSS,T_RIVER,T_SHALLOW,T_SAND,T_GRASS,T_FERN,T_TREE,T_ROCK,T_LAVA,T_CHASM,
 T_ICE,T_SNOW,T_TAR,T_MUD,T_ASH,T_FUNGUS,T_MUSHROOM,T_DUNE,T_BONES,T_CORAL,
 T_STEPPE,T_MESA,T_PATH,T_DEADTREE,T_ICEROCK,T_PINE,
 T_LAIR,T_TOTEM,T_CHEST,
 T_HERB0,T_HERB1,T_HERB2,T_HERB3,T_ORE0,T_ORE1,T_ORE2,T_ORE3,
 T_SPRING0,T_SPRING1,T_SPRING2,T_OHMITE,T_DEPLETED,T_CHEST_OPEN,
 T_DFLOOR,T_DWALL,T_DGATE,T_DEXIT,T_DPORTAL,T_DTORCH,T_DGATE_OPEN,
 T_HFLOOR,T_HWALL,T_HRUG,T_HMONO,T_HSKILL,T_HFORGE,T_HCAUL,T_HJEWEL,T_HALTAR,T_HPORTAL,T_HDECOR,
 T_COUNT };
#define T_INN T_TOTEM
enum { GM_GOURD=1,GM_TREADS=2,GM_GLIDER=4 };
typedef struct { int w,h; u8 *t; u8 *bio; int area; int spawnX,spawnY; int biome; } Map;
typedef struct { int x,y,region; } Site;
typedef struct { i16 x,y; u8 type; } Spawn;
#define AREA_OVER 0
#define AREA_HUB  100
#define MAX_TOTEMS 32
#define MAX_CHESTS 40
#define MAX_SPAWNS 700
extern Map  g_over, g_lair, g_hub;
extern Site g_lairs[NUM_BOSSES];
extern Site g_totems[MAX_TOTEMS]; extern int g_ntotems;
extern Site g_chests[MAX_CHESTS]; extern int g_nchests;
extern Spawn g_spawns[MAX_SPAWNS]; extern int g_nspawns;
extern u32  g_seed;
extern int  g_gateOpen, g_bossDead;
void world_gen_overworld(Map*m,u32 seed);
void world_gen_lair(Map*m,u32 seed,int boss);
void world_gen_hub(Map*m,int ch);
Map* area_map(int area);
int  map_get(const Map*m,int x,int y);
void map_set(Map*m,int x,int y,int t);
int  map_biome(const Map*m,int x,int y);
int  tile_walkable(int t,int mask);
int  tile_walk_enemy(int t,int flyer);
float tile_speed(int t);
int  map_walk_px(const Map*m,float x,float y,float r,int mask);
void move_slide(const Map*m,float*x,float*y,float dx,float dy,float r,int mask);
int  map_los(const Map*m,float x0,float y0,float x1,float y1);
const char* region_name_at(const Map*m,float x,float y);
int  nearest_inn_at(float x,float y);
/* local gather depletion */
int  node_depleted(int x,int y);
void node_deplete(int x,int y,float secs);
void nodes_update(float dt);
void nodes_clear(void);

/* ================= 2.5D view (view3d.c) ================= */
#define PJ_YH   (-260.0f)   /* horizon row (above the screen) */
#define PJ_YP   128.0f      /* screen row of the camera focus */
#define PJ_K    (PJ_YP-PJ_YH)
#define PJ_TILT 0.80f       /* ground squash: the camera looks down at an angle */
#define PJ_TAPER 0.16f      /* billboards widen toward their tops (third vanishing point below) */
#define PJ_LEAN  0.10f      /* billboards splay away from screen centre */
extern int g_pjOn, g_pjActive;
void view_begin(int camx,int camy); void view_end(void);
int  view_to_screen(float wx,float wy,float*sx,float*sy,float*s);
void view_to_world(float x,float y,float*wx,float*wy);
void view_ground(const Map*m,int(*ground)(const Map*,int,int),float time,u32 haze);
void view_setpieces(const Map*m,float time);
void view_lights_range(int*tx0,int*ty0,int*tx1,int*ty1);
void view_stand(int fx,int fy); void view_stand_end(void); void view_stand_resume(void); int view_standing(void);
void view_pset(int x,int y,u32 c,int a);
int  view_flat_to_screen(int x,int y,int*ox,int*oy);
void gfx_inkify(u32*px,int w,int h,int outline,int hatch);

/* ================= simulation (host authoritative) ================= */
enum { ES_IDLE,ES_CHASE,ES_WINDUP,ES_ATTACK,ES_RECOVER,ES_STUN,ES_BURROW,ES_DEAD };
typedef struct {
    u8 active; u8 boss; u8 type; u8 state; u8 facing; u8 pat; u8 hidden; u8 minion;
    float x,y,vx,vy, tx,ty, rx,ry;    /* rx,ry = render (client-smoothed) */
    float hp,maxhp,sta,maxsta;
    float st,cd,flash,hurt;
    float ax,ay,aang,alen;           /* attack params */
    float homeX,homeY;
    float poison,poisonDps,burn,burnDps,frost,rad,radDps;
    float respawnT; int spawnIdx; int target; u8 hitMask; u8 enraged; u8 hpPct; u8 staPct;
} Enemy;
#define MAX_EN 400
typedef struct { u8 active,owner,kind,elem,slot,pierce; float x,y,vx,vy,life,dmg,r; u8 hitMask[MAX_EN/8]; } Proj;
#define MAX_PROJ 160
typedef struct { u8 active,shape,owner,slot,elem; float x,y,r,ang,len,t,total,dmg; } Tele;
#define MAX_TELE 64
typedef struct { u8 active,kind,slot; float x,y,ang,r,t,total; u32 col; } Fx;
#define MAX_FX 96
typedef struct { u8 active; float x,y,t; int val; u32 col; } DmgNum;
#define MAX_DN 48
enum { PF_DODGE=1,PF_WINDED=2,PF_DOWNED=4,PF_ATTACK=8,PF_INHUB=16,PF_CAST=32,PF_GLIDE=64,PF_READY=128 };
typedef struct {
    u8 active, inWorld, charId, facing, flags, anim;
    u16 innMask;                     /* bitmask of Inns visited by this player */
    char name[16];
    float x,y,rx,ry;
    float hp,maxhp,def,staPct,atb;
    float reviveT, invuln, hurtT, downT;
    u16 hitCount;                    /* cumulative hits landed (ATB feed) */
    float lastSeen;
} PlayerEnt;
extern Enemy  g_en[MAX_EN];
extern Proj   g_proj[MAX_PROJ];
extern Tele   g_tele[MAX_TELE];
extern Fx     g_fx[MAX_FX];
extern DmgNum g_dn[MAX_DN];
extern PlayerEnt g_pl[MAX_PLAYERS];
extern int g_area, g_warpSeq, g_spawnX, g_spawnY;
extern int g_partyLaunched, g_partyInnSel;
extern u16 g_partyInnMask;
extern u32 g_bossFlags;
extern float g_dayTime;
void sim_reset_world(void);
void sim_enter_area(int area,int fromLair);
void sim_spawn_at_inn(int innIdx);
void sim_update(float dt);
void fx_add(int kind,float x,float y,float ang,float r,float t,u32 col,int slot);
void dn_add(float x,float y,int val,u32 col);
int  sim_players_in_world(void);
/* benign ambient flora & fauna (cosmetic, local only) */
void fauna_render(const Map*m,int camx,int camy,float time);
enum { FX_SLASH,FX_NOVA,FX_HIT,FX_POOF,FX_LINE,FX_HEAL,FX_SPARK,FX_BOOM };

/* ================= net events ================= */
typedef struct { u16 seq; u8 type,b0,b1,b2; i16 i0,i1; float f[5]; } NetEvent;
enum { EV_ATTACK=1,EV_HEAL,EV_PHOENIX,EV_AREA,EV_TOTEM,EV_READY,EV_PARTY_INN,EV_REJOIN,
       HE_XP=50,HE_LOOT,HE_BOSS,HE_MSG,HE_WIPE,HE_DEATH_HUB,HE_PARTY_START };
void game_send_event(NetEvent*e);           /* local player -> host */
void host_handle_event(int slot,const NetEvent*e);
void host_send_event(int slot,NetEvent*e);  /* host -> player */
void client_handle_event(const NetEvent*e);

/* ================= net ================= */
enum { NET_OFF, NET_HOST, NET_CLIENT };
extern int g_netMode, g_mySlot, g_netConnected;
extern char g_netStatus[96];
int  net_host_start(void);
int  net_client_start(const char*ip);
void net_update(float dt);
void net_shutdown(void);
void net_client_queue(const NetEvent*e);
void net_host_queue(int slot,const NetEvent*e);

/* ================= player / profile ================= */
#define MAX_OHM_ITEMS 8
#define MAX_SOCKETS 3
typedef struct { u8 type; float charge; } OhmItem;          /* type 255 = empty */
typedef struct {
    int   version, charId;
    char  name[16];
    int   xp, xpTotal;
    int   attr[A_COUNT];
    u8    skill[6][4];
    i8    equipAb[3];                       /* tree*4+node, -1 = none */
    int   res[R_COUNT];
    float ohmite;                           /* radioactive, decays */
    u8    weaponOwned[NUM_WEAPON_TIERS], weaponLvl[NUM_WEAPON_TIERS]; int weaponEq;
    i16   sock[NUM_WEAPON_TIERS][MAX_SOCKETS];  /* 0 empty, 1..=serum+1, 100+ = ohm */
    float sockCharge[NUM_WEAPON_TIERS][MAX_SOCKETS];
    u8    armourOwned[NUM_ARMOURS], armourLvl[NUM_ARMOURS]; int armourEq;
    u8    gadgetOwned[NUM_GADGETS], gadgetLvl[NUM_GADGETS];
    int   potions[NUM_POTIONS];
    u8    pendOwned[NUM_PENDANTS]; i8 pendEq[2];
    int   serums[NUM_SERUMS];
    OhmItem ohmInv[MAX_OHM_ITEMS];
    u32   bossKills;
    u32   chestsOpened[2];
    u16   innMask;                          /* bitmask of visited Inns (bit 0 = Sand & Sail Inn) */
    u8    lastInn;                          /* synced respawn Inn index */
    int   hearts;
    float playTime;
    int   tutorialSeen;
} Profile;
typedef struct {
    float maxhp,maxsta,staRegen,atbRate,dmg,spell,def,speed,crit,leech,staCost,posture;
    u8 elem; float ohmDmg, ohmAtb, ohmSta, ohmRad, ohmSpeed;
} Stats;
extern Profile g_prof;
extern Stats   g_st;
typedef struct {
    float x,y; int facing; float dx,dy;
    float sta, atb, staDelay;
    float dodgeT, dodgeCd, atkT, atkCd, comboT; int combo;
    float windedT, gadgetCd, castT;
    float buffDmg, buffDef, buffSpeed, buffRegen, buffDefT, buffDmgT, buffSpeedT, buffRegenT;
    float frostskinT, rageT, staTonicT;
    int   curPotion, curGadget;
    int   inHub; float animT; int moving;
    int   needPuzzle;                       /* 1 if sent to Hub on co-op death and must solve sliding block puzzle */
    int   ready;                            /* 1 if readied up in Party Up lobby */
    u16   lastHitCount;
    float areaCooldown; int lastArea, lastWarp;
    float ohmTick;
    float gliding;
} Local;
extern Local g_lp;
void profile_new(Profile*p,int ch);
int  profile_load(Profile*p,int ch);
void profile_save(const Profile*p);
void profile_stats(const Profile*p,Stats*s);
int  profile_level(const Profile*p);
int  attr_cost(const Profile*p,int a);
int  recipe_can(const Profile*p,const Recipe*r,int ohmite);
void recipe_pay(Profile*p,const Recipe*r,int ohmite);
int  gadget_mask(const Profile*p);
int  weapon_sockets(const Profile*p,int tier);
void local_update(float dt);
void local_spawn_at(float x,float y);
void local_enter_hub(int fromDeath);
void local_leave_hub(void);
void local_rest_at_inn(int innIdx);
void profile_tick(Profile*p,float dt);
void msg_push(const char*fmt,...);
extern int g_inMenu;

/* ================= ui / game ================= */
enum { GS_TITLE,GS_CHARSEL,GS_JOINIP,GS_PARTYUP,GS_PLAY };
extern int g_state, g_mode;   /* g_mode: 0 solo 1 host 2 join */
void ui_update(float dt);
void ui_render(void);
void game_render(void);
void hud_render(void);
void station_open(int tile);
void puzzle_open(void);
int  station_update(void);    /* returns 1 while open */
void station_render(void);
extern float g_time;
#endif
