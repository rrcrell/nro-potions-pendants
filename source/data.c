/* data.c - all static game content tables */
#include "pp.h"

#define RC1(a,qa)                 {{a,0,0,0},{qa,0,0,0}}
#define RC2(a,qa,b,qb)            {{a,b,0,0},{qa,qb,0,0}}
#define RC3(a,qa,b,qb,c,qc)       {{a,b,c,0},{qa,qb,qc,0}}
#define RC4(a,qa,b,qb,c,qc,d,qd)  {{a,b,c,d},{qa,qb,qc,qd}}

const char *g_resName[R_COUNT] = {
 "Vitae","Lumen","Ichor",
 "Fernroot","Emberleaf","Frostcap","Mossbloom",
 "Amberite","Jadeite","Bloodstone","Skyquartz",
 "Bone","Hide","Flint","Obsidian","Resin","Primal Fang" };

const char *g_attrName[A_COUNT] = {"Vitality","Strength","Agility","Focus","Endurance"};
const char *g_attrDesc[A_COUNT] = {
 "Raises maximum health.",
 "Raises pressured hydraulic weapon damage & posture break.",
 "Raises move speed, max stamina and crit chance.",
 "Raises ATB charge rate and hydro-arc power.",
 "Raises stamina regen and dihydroxyferric defense." };

const char *g_statName[ST_COUNT] = {"Max HP","Damage","Max Stamina","Stamina Regen","ATB Rate",
 "Defense","Crit","Move Speed","Lifesteal","Stamina Cost","Spell Power","Posture Dmg"};

/* The 9 Inns of the 123,787,956 sq km Megacontinent (Inn 0 = Sand and Sail Inn at Sandbanks Harbour) */
const char *g_innNames[NUM_INNS] = {
 "Sand and Sail Inn",
 "Palm Canopy Inn",
 "Coral Atoll Inn",
 "Mangrove Lantern Inn",
 "Biolum Grotto Inn",
 "Mirage Oasis Inn",
 "Caldera Vent Inn",
 "High Crag Refuge Inn",
 "Cloudspire Roost Inn"
};
const char *g_innSub[NUM_INNS] = {
 "Sandbanks Harbour (Arrival Port)",
 "Emerald Fern Jungle",
 "Turquoise Lagoon",
 "Sunken Floodplain",
 "Spore-Fern Rainforest",
 "Sunbleached Dune Pocket",
 "Basalt Crater Rim",
 "Glacial Peak Pass",
 "Sky-Mesa Summit"
};

/*           name  title  desc  hub    VIT STR AGI FOC END   hp  atkSta range kind  palette: main, hair/helm, skin, accent, weapon, fx */
const CharDef g_chars[NUM_CHARS] = {
 {"Orm","the Timid Inquisitor",
  "5'6\" scaled subaquatic hominid with attentive eyes & childlike frame; flowing robes over Fe(OH)2 armour & hydraulic axe.",
  "Orm's Bathyscaphe Vault",{5,6,4,2,4},90,16,24,WK_AXE,
  {C3(215,212,232),C3(52,158,176),C3(110,198,195),C3(235,180,68),C3(178,205,218),C3(95,235,255)}},
 {"Hul","the Abyssal Piston",
  "Towering benthic diver-knight in heavy riveted dihydroxyferric carapace. Swings a high-bar hydraulic ram-maul.",
  "Hul's Pressure Chamber",{7,7,2,1,5},120,22,28,WK_MAUL,
  {C3(66,142,118),C3(92,126,138),C3(165,192,186),C3(245,185,68),C3(135,168,178),C3(255,205,95)}},
 {"Ged","the Pelagic Conduit",
  "Pelagic hydro-theurge in kelp-silk miter & vestments over alloy mail; channels superheated jets via turbine staff.",
  "Ged's Abyssal Sanctum",{3,2,4,8,3},70,12,0,WK_STAFF,
  {C3(76,92,182),C3(222,236,244),C3(145,205,205),C3(95,245,220),C3(145,175,195),C3(130,225,255)}},
 {"Don","the Reef-Lancer",
  "Lithe reef-scout with swept dorsal crest & half-cape over streamlined Fe(OH)2 mail; rapid hydraulic harpoon thrusts.",
  "Don's Sub-Reef Bell",{4,4,7,3,4},80,10,34,WK_SPEAR,
  {C3(38,170,160),C3(62,102,118),C3(140,210,198),C3(245,112,78),C3(202,222,228),C3(120,255,210)}},
};

const int g_skillCost[4] = {120, 300, 600, 1000};

#define PS(n,s,v)              {n,s,v,0,0,0,0,0,0}
#define AB(n,sh,c,p,r,e,pa)    {n,0,0,sh,c,p,r,e,pa}
#define BF(n,s,c,p,dur)        {n,s,0,SH_BUFF,c,p,dur,0,0}
const SkillTree g_trees[NUM_CHARS][6] = {
 { /* ORM */
  {"Overpressure",0,{PS("Valve Surge",ST_DMG,.08f),PS("Cavitation Edge",ST_CRIT,.05f),PS("High-Bar Drive",ST_DMG,.12f),PS("Siphon Seal",ST_LEECH,.04f)}},
  {"Ferric Hull",0,{PS("Alloy Plating",ST_HP,.10f),PS("Hydro-Bulkhead",ST_DEF,6),PS("Recirculator",ST_STACOST,.12f),PS("Abyssal Frame",ST_HP,.15f)}},
  {"Tidecaller",0,{PS("Turbine Rhythm",ST_ATB,.12f),PS("Ballast Vent",ST_REGEN,.15f),PS("Slipstream",ST_SPEED,.08f),PS("Fleet Admiral",ST_ATB,.18f)}},
  {"Hydraulic Cleave",1,{AB("Piston Whirl",SH_NOVA,1,1.8f,34,0,0),AB("Hydro-Shear Arc",SH_ARC,1,2.6f,42,0,85),
                         AB("Pressure Breaker",SH_LINE,2,4.0f,72,E_STAGGER,0),AB("Maelstrom Spin",SH_NOVA,3,6.5f,62,E_STAGGER,0)}},
  {"Sub-Sonar",1,{BF("Sonar Pulse",ST_DMG,1,.30f,10),BF("Ferric Harden",ST_DEF,1,.50f,10),
                  AB("Pressured Mist",SH_HEAL,2,.25f,90,0,0),BF("Trench Overload",ST_DMG,2,.55f,15)}},
  {"Jet Onslaught",1,{AB("Hydro-Jet Rush",SH_DASH,1,2.0f,70,0,0),AB("Steam Riptide",SH_LINE,2,3.4f,110,E_BURN,0),
                      AB("Depth Charge",SH_PROJ,1,2.4f,180,E_STAGGER,1),AB("Abyssal Geyser",SH_RAIN,3,3.2f,55,E_BURN,6)}},
 },
 { /* HUL */
  {"Ram Hydraulics",0,{PS("Heavy Pistons",ST_DMG,.10f),PS("Shockwave Valves",ST_POSTURE,.25f),PS("Trench Bore",ST_DMG,.12f),PS("Tectonic Psi",ST_POSTURE,.40f)}},
  {"Dihydroxyferric",0,{PS("Fe(OH)2 Carapace",ST_DEF,8),PS("Benthic Core",ST_HP,.15f),PS("Rivet Lock",ST_DEF,12),PS("Leviathan Hull",ST_HP,.20f)}},
  {"Deep Diver",0,{PS("Current Stride",ST_SPEED,.06f),PS("Rebreather Tank",ST_STA,.15f),PS("Coolant Loop",ST_REGEN,.20f),PS("Apex Diver",ST_CRIT,.06f)}},
  {"Hydro-Quake",1,{AB("Piston Slam",SH_NOVA,1,2.0f,40,E_STAGGER,0),AB("Trench Fault",SH_LINE,2,3.2f,110,E_STAGGER,0),
                    AB("Depth Tremors",SH_RAIN,2,2.2f,60,E_STAGGER,4),AB("Megabar Crush",SH_NOVA,3,7.0f,78,E_STAGGER,0)}},
  {"Bastion Alloy",1,{BF("Alloy Seal",ST_DEF,1,.60f,10),AB("Anchor Hurl",SH_PROJ,1,3.0f,160,E_STAGGER,1),
                      AB("Decompression",SH_HEAL,2,.30f,60,0,0),BF("Hyperbaric Fort",ST_DEF,3,1.20f,12)}},
  {"Tidal Ram",1,{AB("Bathyscaphe Charge",SH_DASH,1,2.4f,80,E_STAGGER,0),AB("Crushing Wake",SH_ARC,1,2.8f,36,E_POISON,90),
                  BF("Sub-Horn Blast",ST_DMG,2,.40f,12),AB("Tsunami Barrage",SH_RAIN,3,3.0f,85,E_STAGGER,8)}},
 },
 { /* GED */
  {"Thermal Vents",0,{PS("Superheater",ST_SPELL,.10f),PS("Scalding Core",ST_CRIT,.05f),PS("Magma Vent",ST_SPELL,.15f),PS("Hydro-Plasma",ST_SPELL,.20f)}},
  {"Cryo & Arc",0,{PS("Cold Seep",ST_ATB,.12f),PS("Bio-Dynamo",ST_ATB,.15f),PS("Brine Ward",ST_DEF,6),PS("Abyssal Condenser",ST_ATB,.20f)}},
  {"Pelagic Rites",0,{PS("Kelp Ward",ST_HP,.12f),PS("Gill Siphon",ST_REGEN,.20f),PS("Osmotic Drain",ST_LEECH,.05f),PS("Deep Communion",ST_STA,.20f)}},
  {"Scalding Jets",1,{AB("Steam Bolt",SH_PROJ,1,2.5f,200,E_BURN,1),AB("Boiling Ring",SH_NOVA,1,2.0f,46,E_BURN,0),
                      AB("Thermal Spray",SH_PROJ,2,2.0f,170,E_BURN,5),AB("Geyser Swarm",SH_RAIN,3,3.5f,85,E_BURN,7)}},
  {"Brine & Storm",1,{AB("Rime Needles",SH_PROJ,1,1.6f,180,E_FROST,3),AB("Hadal Freeze",SH_NOVA,2,2.4f,56,E_FROST,0),
                      AB("Eel-Arc Bolt",SH_PROJ,2,3.0f,220,E_SHOCK,1|16),AB("Tempest Squall",SH_RAIN,3,3.0f,95,E_SHOCK,9)}},
  {"Tide Mending",1,{AB("Saline Surge",SH_HEAL,1,.20f,90,0,0),AB("Hydro-Hounds",SH_PROJ,2,2.6f,200,0,4|16),
                     BF("Ferric Dome",ST_DEF,2,.70f,10),AB("Tidal Revival",SH_HEAL,3,.60f,130,0,0)}},
 },
 { /* DON */
  {"Harpooner",0,{PS("Pressure Gauge",ST_CRIT,.06f),PS("Micro-Serrated",ST_DMG,.08f),PS("Pinpoint Valve",ST_CRIT,.08f),PS("Heart-Seeker",ST_DMG,.15f)}},
  {"Net & Snare",0,{PS("Weighted Cable",ST_POSTURE,.20f),PS("Barbed Flukes",ST_DMG,.06f),PS("Twin Tanks",ST_STA,.15f),PS("Silent Trim",ST_ATB,.15f)}},
  {"Undertow",0,{PS("Fin Thrusters",ST_SPEED,.10f),PS("Hydro-Slide",ST_STACOST,.15f),PS("Riptide Step",ST_SPEED,.10f),PS("Vent Recovery",ST_REGEN,.25f)}},
  {"Hydro-Lance",1,{AB("Jet Harpoon",SH_PROJ,1,2.6f,220,0,1|16),AB("Tri-Fluke Volley",SH_PROJ,1,1.8f,180,0,3),
                    AB("Hydraulic Impale",SH_LINE,2,4.0f,84,E_STAGGER,0),AB("Flechette Storm",SH_PROJ,3,2.4f,220,0,9|16)}},
  {"Trench Traps",1,{AB("Cryo-Mine",SH_RAIN,1,1.6f,30,E_FROST,2),AB("Urchin Spikes",SH_NOVA,1,1.5f,42,E_POISON,0),
                     AB("Naphtha Depthpot",SH_RAIN,2,2.2f,50,E_BURN,3),AB("Maelstrom Pit",SH_NOVA,3,5.0f,62,E_POISON,0)}},
  {"Riptide",1,{AB("Jet Lunge",SH_DASH,1,2.2f,80,0,0),BF("Ink Cloud",ST_SPEED,1,.40f,8),
                AB("Propeller Dance",SH_NOVA,2,3.0f,38,E_POISON,0),AB("Abyssal Ambush",SH_DASH,3,6.0f,125,E_STAGGER,0)}},
 },
};

/* name arch beh biome c1 c2 c3 hp dmg speed big xp drop drop2 elem */
const EnemyDef g_enemies[NUM_ENEMY_TYPES] = {
 /* 0: Sandbanks Harbour & Tropical Coast */
 {"Compsognath",AR_RAPTOR,BH_CHASER,0,C3(110,170,60),C3(70,110,40),C3(220,220,150),24,7,72,0,6,R_HIDE,R_FERNROOT,0},
 {"Fern Beetle",AR_BEETLE,BH_CHARGER,0,C3(60,140,90),C3(30,80,60),C3(150,220,150),34,9,55,0,8,R_FLINT,R_RESIN,0},
 {"Moss Slime",AR_SLIME,BH_HOPPER,0,C3(110,190,90),C3(60,130,60),C3(200,250,180),28,8,45,0,7,R_MOSSBLOOM,R_VITAE,0},
 {"Dimorphodon",AR_BIRD,BH_FLYER,0,C3(190,120,70),C3(130,70,40),C3(240,210,160),22,7,80,0,7,R_BONE,R_HIDE,0},
 {"Spitter Fern",AR_PLANT,BH_TURRET,0,C3(60,160,70),C3(200,70,90),C3(250,230,120),30,7,0,0,7,R_FERNROOT,R_RESIN,0},
 /* 1: Emerald Fern Jungle */
 {"Jungle Raptor",AR_RAPTOR,BH_CHASER,1,C3(90,185,75),C3(50,115,45),C3(240,230,160),30,9,80,0,10,R_BONE,R_HIDE,0},
 {"Dire Hyaenodon",AR_BEAST,BH_CHASER,1,C3(150,110,70),C3(90,60,40),C3(220,190,150),36,10,85,0,11,R_HIDE,R_BONE,0},
 {"Entelodont",AR_BEAST,BH_CHARGER,1,C3(120,80,70),C3(70,40,40),C3(210,170,150),46,12,60,1,13,R_HIDE,R_FLINT,0},
 {"Canopy Stalker",AR_CAVEMAN,BH_SHOOTER,1,C3(150,100,60),C3(60,40,30),C3(220,170,120),28,9,60,0,11,R_FLINT,R_AMBERITE,0},
 {"Goliath Scarab",AR_BEETLE,BH_BURROW,1,C3(80,120,50),C3(40,60,20),C3(180,210,90),34,10,55,0,11,R_RESIN,R_AMBERITE,0},
 /* 2: Turquoise Coral Atolls */
 {"Reef Crab",AR_CRAB,BH_CHASER,2,C3(230,100,80),C3(150,50,40),C3(255,200,170),34,9,60,0,10,R_JADEITE,R_HIDE,0},
 {"Ammonite Drifter",AR_SLIME,BH_SHOOTER,2,C3(230,200,150),C3(170,120,80),C3(255,240,210),26,9,40,0,10,R_LUMEN,R_JADEITE,0},
 {"Sea Scorpion",AR_SERPENT,BH_CHARGER,2,C3(70,120,170),C3(40,70,110),C3(170,210,240),36,11,65,0,11,R_HIDE,R_LUMEN,0},
 {"Tidal Slime",AR_SLIME,BH_HOPPER,2,C3(80,170,220),C3(40,110,170),C3(200,240,255),30,9,50,0,10,R_LUMEN,R_MOSSBLOOM,0},
 {"Pteranodon Diver",AR_BIRD,BH_FLYER,2,C3(220,220,200),C3(200,70,60),C3(255,250,230),28,10,90,0,11,R_BONE,R_HIDE,0},
 /* 3: Tropical Mangrove Floodplains */
 {"Tar Slime",AR_SLIME,BH_HOPPER,3,C3(50,40,50),C3(25,20,30),C3(120,110,140),36,10,45,0,18,R_RESIN,R_ICHOR,0},
 {"Sarcosuchus",AR_SERPENT,BH_CHARGER,3,C3(90,110,60),C3(50,70,30),C3(200,200,140),44,12,70,1,22,R_HIDE,R_BONE,0},
 {"Mire Leech",AR_SERPENT,BH_BURROW,3,C3(130,60,70),C3(80,30,40),C3(220,140,150),32,10,55,0,18,R_ICHOR,R_MOSSBLOOM,E_POISON},
 {"Bog Shaman",AR_CAVEMAN,BH_SHOOTER,3,C3(90,100,70),C3(40,50,30),C3(190,170,120),32,11,55,0,20,R_BLOODSTONE,R_ICHOR,E_POISON},
 {"Bloatfly",AR_BAT,BH_FLYER,3,C3(120,140,60),C3(70,80,30),C3(220,220,120),24,9,85,0,17,R_ICHOR,R_RESIN,E_POISON},
 /* 4: Bioluminescent Spore Rainforest */
 {"Spore Puffer",AR_PLANT,BH_TURRET,4,C3(180,90,180),C3(110,50,120),C3(250,200,250),34,10,0,0,18,R_MOSSBLOOM,R_LUMEN,E_POISON},
 {"Arthropleura",AR_SERPENT,BH_CHARGER,4,C3(120,70,50),C3(70,40,30),C3(230,160,90),44,12,70,1,22,R_HIDE,R_JADEITE,0},
 {"Shroom Stalker",AR_PLANT,BH_CHASER,4,C3(220,100,120),C3(140,50,70),C3(250,230,200),38,11,60,0,20,R_MOSSBLOOM,R_RESIN,0},
 {"Glow Moth",AR_BAT,BH_FLYER,4,C3(120,220,210),C3(60,120,140),C3(240,255,250),26,10,90,0,18,R_LUMEN,R_JADEITE,0},
 {"Cave Beetle",AR_BEETLE,BH_BURROW,4,C3(70,60,110),C3(40,30,70),C3(170,160,230),38,11,55,0,20,R_JADEITE,R_FLINT,0},
 /* 5: Scattered Amber Dune Pockets */
 {"Dune Raptor",AR_RAPTOR,BH_HOPPER,5,C3(220,170,90),C3(160,100,50),C3(255,230,170),34,11,85,0,30,R_HIDE,R_EMBERLEAF,0},
 {"Glyptodon",AR_BEETLE,BH_CHARGER,5,C3(160,120,70),C3(100,70,40),C3(230,200,150),52,13,55,1,36,R_BONE,R_AMBERITE,0},
 {"Amber Scorpion",AR_CRAB,BH_CHASER,5,C3(240,170,40),C3(170,100,20),C3(255,230,140),36,12,70,0,32,R_AMBERITE,R_ICHOR,E_POISON},
 {"Sand Wyrm",AR_SERPENT,BH_BURROW,5,C3(200,160,100),C3(140,100,60),C3(250,220,170),40,13,60,0,34,R_OBSIDIAN,R_AMBERITE,0},
 {"Dune Nomad",AR_CAVEMAN,BH_SHOOTER,5,C3(200,120,60),C3(110,60,30),C3(230,180,130),34,12,60,0,32,R_FLINT,R_EMBERLEAF,0},
 /* 6: Rare Volcanic Mountain Crags */
 {"Magma Slime",AR_SLIME,BH_HOPPER,6,C3(240,100,30),C3(160,40,20),C3(255,220,120),38,13,50,0,34,R_OBSIDIAN,R_ICHOR,E_BURN},
 {"Basalt Golem",AR_GOLEM,BH_CHASER,6,C3(80,70,80),C3(40,35,45),C3(250,120,40),58,15,45,1,40,R_OBSIDIAN,R_BLOODSTONE,0},
 {"Ember Pterosaur",AR_BIRD,BH_FLYER,6,C3(200,70,40),C3(110,30,20),C3(255,200,100),32,12,95,0,33,R_EMBERLEAF,R_BONE,E_BURN},
 {"Cinder Imp",AR_SPIRIT,BH_SHOOTER,6,C3(250,140,50),C3(180,60,30),C3(255,240,160),30,12,60,0,33,R_ICHOR,R_EMBERLEAF,E_BURN},
 {"Lava Salamander",AR_SERPENT,BH_CHARGER,6,C3(230,80,40),C3(120,30,20),C3(255,200,80),42,14,70,0,36,R_OBSIDIAN,R_BLOODSTONE,E_BURN},
 /* 7: Rare High-Altitude Alpine Peaks */
 {"Woolly Rhino",AR_BEAST,BH_CHARGER,7,C3(150,120,100),C3(90,70,60),C3(230,220,210),56,15,60,1,50,R_HIDE,R_FROSTCAP,0},
 {"Frost Raptor",AR_RAPTOR,BH_CHASER,7,C3(170,210,240),C3(90,130,180),C3(240,250,255),38,13,85,0,46,R_FROSTCAP,R_HIDE,E_FROST},
 {"Ice Golem",AR_GOLEM,BH_HOPPER,7,C3(160,210,240),C3(80,130,180),C3(240,255,255),54,15,45,1,50,R_SKYQUARTZ,R_LUMEN,E_FROST},
 {"Snow Wraith",AR_SPIRIT,BH_FLYER,7,C3(220,230,250),C3(130,150,200),C3(255,255,255),32,13,90,0,46,R_LUMEN,R_FROSTCAP,E_FROST},
 {"Frostfang Tiger",AR_BEAST,BH_CHASER,7,C3(230,230,240),C3(110,110,140),C3(255,255,255),42,14,95,0,48,R_HIDE,R_BONE,0},
 /* 8: Rare Cloud-Crowned Sky Mesas */
 {"Storm Pterosaur",AR_BIRD,BH_FLYER,8,C3(90,90,160),C3(50,50,100),C3(240,240,120),36,14,100,0,52,R_SKYQUARTZ,R_BONE,E_SHOCK},
 {"Mesa Golem",AR_GOLEM,BH_CHARGER,8,C3(190,100,70),C3(120,60,40),C3(250,200,150),60,16,55,1,56,R_SKYQUARTZ,R_OBSIDIAN,0},
 {"Thunder Beetle",AR_BEETLE,BH_SHOOTER,8,C3(60,80,170),C3(30,40,100),C3(250,250,120),40,14,55,0,52,R_SKYQUARTZ,R_ICHOR,E_SHOCK},
 {"Quetzal Hatchling",AR_BIRD,BH_HOPPER,8,C3(60,170,140),C3(200,80,60),C3(250,240,170),38,14,85,0,52,R_HIDE,R_LUMEN,0},
 {"Cloud Spirit",AR_SPIRIT,BH_SHOOTER,8,C3(200,220,255),C3(120,140,220),C3(255,255,255),34,14,60,0,52,R_LUMEN,R_SKYQUARTZ,E_SHOCK},
 /* Ohm-touched (lairs & radiant craters) */
 {"Ohm Wraith",AR_SPIRIT,BH_FLYER,255,C3(120,255,120),C3(40,160,60),C3(230,255,200),30,11,85,0,25,RES_OHMITE,R_ICHOR,E_RAD},
 {"Glowing Gnasher",AR_RAPTOR,BH_CHASER,255,C3(150,240,90),C3(60,140,40),C3(240,255,180),36,12,85,0,25,RES_OHMITE,R_BONE,E_RAD},
 /* Drakkin - dragon-lizardmen of the high places (volcanic, alpine, sky-mesa) */
 {"Drakkin Scaleguard",AR_DRAKKIN,BH_CHASER,6,C3(150,60,40),C3(70,30,25),C3(255,210,80),48,15,70,0,40,R_OBSIDIAN,R_FANG,0},
 {"Drakkin Emberseer",AR_DRAKKIN,BH_SHOOTER,6,C3(210,110,40),C3(90,40,60),C3(255,240,140),40,14,55,0,40,R_EMBERLEAF,R_BLOODSTONE,E_BURN},
 {"Drakkin Rimeclaw",AR_DRAKKIN,BH_CHARGER,7,C3(110,160,200),C3(50,70,110),C3(230,250,255),52,16,75,0,50,R_FROSTCAP,R_SKYQUARTZ,E_FROST},
 {"Drakkin Skywing",AR_DRAKKIN,BH_FLYER,8,C3(70,150,120),C3(40,60,110),C3(255,250,140),44,15,95,0,56,R_SKYQUARTZ,R_FANG,E_SHOCK},
 /* Crepulin Hive - chitin-cocooned revenants of the underworld */
 {"Crepulin Drone",AR_BAT,BH_FLYER,254,C3(110,70,140),C3(50,30,70),C3(255,170,80),30,11,90,0,15,R_ICHOR,R_RESIN,0},
 {"Crepulin Husk",AR_BEETLE,BH_CHASER,254,C3(90,70,110),C3(40,30,55),C3(255,130,70),44,13,60,0,15,R_BONE,R_ICHOR,0},
 {"Cocoon Weeper",AR_PLANT,BH_TURRET,254,C3(150,120,170),C3(80,40,90),C3(255,200,120),36,12,0,0,15,R_ICHOR,R_LUMEN,E_POISON},
};

const BossDef g_bosses[NUM_BOSSES] = {
 {"Rexmaw","Tyrant of Ferns",AR_RAPTOR,0,C3(90,150,60),C3(50,90,40),C3(240,220,160),520,14,60,P_SLAM|P_CHARGE|P_SUMMON,0,300},
 {"Mammotholl","the Tusked King",AR_BEAST,1,C3(140,100,70),C3(80,55,40),C3(250,240,220),950,18,45,P_CHARGE|P_QUAKE|P_SLAM,7,500},
 {"Smilodread","the Sabre Shade",AR_BEAST,1,C3(190,140,80),C3(70,50,30),C3(255,250,230),850,20,75,P_LEAP|P_CHARGE|P_SPREAD,6,500},
 {"Carcinox","the Shell Titan",AR_CRAB,2,C3(220,80,60),C3(120,40,30),C3(255,210,180),1000,18,45,P_SLAM|P_SPREAD|P_SUMMON,10,520},
 {"Dunkleos","the Armored Maw",AR_SERPENT,2,C3(70,90,120),C3(40,50,70),C3(200,210,230),950,20,60,P_CHARGE|P_RING|P_LEAP,12,520},
 {"Glurra","the Bogmother",AR_SLIME,3,C3(70,60,70),C3(30,25,35),C3(180,240,120),1800,24,45,P_LEAP|P_SUMMON|P_SPREAD,15,900},
 {"Tarsk","the Drowned Saurian",AR_RAPTOR,3,C3(60,80,60),C3(25,40,25),C3(200,220,150),1750,26,65,P_CHARGE|P_QUAKE|P_SLAM,16,900},
 {"Myco","the Sporelord",AR_PLANT,4,C3(200,90,200),C3(110,40,120),C3(255,220,255),1800,22,0,P_RING|P_SPREAD|P_SUMMON|P_QUAKE,20,950},
 {"Pleura","the Thousand-Legged Queen",AR_SERPENT,4,C3(140,70,40),C3(70,30,20),C3(255,180,100),1900,26,70,P_CHARGE|P_SUMMON|P_RING,21,950},
 {"Meganeura","the Amberwing",AR_BAT,5,C3(240,180,60),C3(150,90,30),C3(255,250,200),3000,30,80,P_SPREAD|P_CHARGE|P_RING,25,1500},
 {"Glyptodor","the Sandshell",AR_BEETLE,5,C3(170,130,80),C3(100,70,40),C3(250,220,170),3300,32,45,P_CHARGE|P_QUAKE|P_LEAP,26,1500},
 {"Pyroclast","the Walking Caldera",AR_GOLEM,6,C3(70,50,50),C3(30,20,20),C3(255,140,40),3400,34,40,P_SLAM|P_QUAKE|P_RING,30,1600},
 {"Ignis","the Ashwyrm",AR_SERPENT,6,C3(220,70,30),C3(110,20,10),C3(255,220,90),3200,34,70,P_CHARGE|P_SPREAD|P_RING,34,1600},
 {"Yrr","the Woolly Colossus",AR_BEAST,7,C3(160,130,110),C3(90,70,60),C3(255,255,255),5000,40,50,P_CHARGE|P_QUAKE|P_SLAM|P_SUMMON,35,2200},
 {"Oog","the Frostcaller",AR_CAVEMAN,7,C3(120,170,220),C3(60,90,140),C3(240,250,255),4600,38,50,P_SPREAD|P_RING|P_QUAKE|P_SUMMON,37,2200},
 {"Quetzalstorm","Sky-Serpent of the Mesas",AR_BIRD,8,C3(50,170,140),C3(220,80,60),C3(255,240,120),5000,40,90,P_CHARGE|P_SPREAD|P_RING|P_LEAP,40,2600},
 {"The Ohm Sovereign","Heart of the Radiant Ore",AR_SPIRIT,8,C3(120,255,120),C3(30,140,50),C3(255,255,200),8000,45,55,0x7F,45,4000},
 /* Crepulin Hive zone boss (underworld afterlife; never placed on the overworld) */
 {"Vesperra","the Crepulin Matriarch",AR_DRAKKIN,4,C3(120,70,150),C3(45,30,70),C3(255,160,70),700,16,60,P_SLAM|P_SUMMON|P_SPREAD,52,150},
};

/* Predominantly tropical megacontinent with scattered desert pockets (5) and rare mountain ranges (6,7,8) */
const BiomeDef g_biomes[NUM_BIOMES] = {
 {"Sandbanks Harbour",0,T_SAND,T_GRASS,T_TREE,0,0,C3(90,180,85),{0,1,2,3,4},1,{0,0},0},
 {"Emerald Fern Jungle",1,T_GRASS,T_FERN,T_TREE,0,0,C3(65,165,65),{5,6,7,8,9},2,{1,2},0},
 {"Turquoise Lagoon",1,T_SAND,T_SHALLOW,T_CORAL,3,1,C3(120,210,185),{10,11,12,13,14},2,{3,4},0},
 {"Mangrove Floodplain",2,T_FERN,T_MUD,T_TREE,3,2,C3(75,140,75),{15,16,17,18,19},2,{5,6},1},
 {"Spore-Fern Rainforest",2,T_FERN,T_FUNGUS,T_MUSHROOM,3,1,C3(90,150,110),{20,21,22,23,24},2,{7,8},1},
 {"Sunbleached Dune Pocket",3,T_DUNE,T_SAND,T_ROCK,1,0,C3(230,185,95),{25,26,27,28,29},2,{9,10},2},
 {"Volcanic Mountain Crag",3,T_ASH,T_ROCK,T_ROCK,1,2,C3(95,75,75),{30,31,32,33,34},2,{11,12},2},
 {"High Alpine Peak",4,T_SNOW,T_ICE,T_PINE,2,3,C3(220,235,250),{35,36,37,38,39},2,{13,14},3},
 {"Cloudspire Mountain",4,T_MESA,T_STEPPE,T_ROCK,2,3,C3(195,115,85),{40,41,42,43,44},2,{15,16},3},
};

/* Pressured Hydraulic Technology Weaponry */
const WeaponDef g_weapons[NUM_CHARS][NUM_WEAPON_TIERS] = {
 {{"Hydro-Piston Hatchet",10,RC2(R_FLINT,3,R_RESIN,1)},
  {"Pressured Bone Cleaver",18,RC3(R_BONE,6,R_HIDE,3,R_FLINT,4)},
  {"Cavitation Greataxe",30,RC3(R_OBSIDIAN,6,R_BONE,6,R_FANG,2)},
  {"Megabar Hydraulic Brand",46,RC4(R_AMBERITE,5,R_OBSIDIAN,8,R_FANG,5,R_BLOODSTONE,3)}},
 {{"Pneumatic Trench Club",14,RC2(R_RESIN,3,R_FLINT,1)},
  {"Hydro-Ram Maul",25,RC3(R_BONE,8,R_HIDE,2,R_RESIN,3)},
  {"High-Bar Basalt Driver",42,RC3(R_OBSIDIAN,8,R_BONE,4,R_FANG,2)},
  {"Abyssal Piston Hammer",64,RC4(R_SKYQUARTZ,3,R_OBSIDIAN,10,R_FANG,5,R_BLOODSTONE,3)}},
 {{"Pelagic Valve Wand",9,RC2(R_RESIN,2,R_FERNROOT,2)},
  {"Hydro-Turbine Staff",16,RC3(R_BONE,5,R_LUMEN,2,R_RESIN,3)},
  {"Thermal Vent Scepter",27,RC3(R_OBSIDIAN,4,R_EMBERLEAF,4,R_FANG,2)},
  {"Benthic Surge Conduit",42,RC4(R_SKYQUARTZ,5,R_LUMEN,6,R_FANG,5,R_JADEITE,3)}},
 {{"Hydro-Jet Harpoon",8,RC2(R_FLINT,3,R_RESIN,1)},
  {"Pressured Reef Lance",14,RC3(R_BONE,6,R_HIDE,2,R_FLINT,3)},
  {"Cavitation Glaive",24,RC3(R_OBSIDIAN,6,R_HIDE,4,R_FANG,2)},
  {"Hadal Hydraulic Pike",37,RC4(R_SKYQUARTZ,3,R_OBSIDIAN,6,R_FANG,5,R_JADEITE,3)}},
};

/* Dihydroxyferric Alloy Armour (Fe(OH)2 subaquatic metallurgy) */
const ArmourDef g_armours[NUM_ARMOURS] = {
 {"Dihydroxyferric Mesh",4,10,RC2(R_HIDE,5,R_RESIN,1)},
 {"Tempered Fe(OH)2 Plate",10,25,RC2(R_BONE,8,R_HIDE,4)},
 {"Benthic Dihydroxyferric Rig",18,45,RC3(R_HIDE,10,R_JADEITE,3,R_FANG,2)},
 {"Hyperbaric Fe(OH)2 Carapace",28,70,RC3(R_OBSIDIAN,10,R_BONE,8,R_FANG,5)},
};

const ItemDef g_gadgets[NUM_GADGETS] = {
 {"Hydro-Ballast Gourd","Cross deep tropical rivers & floodplains.",RC3(R_RESIN,4,R_HIDE,2,R_FANG,2),0},
 {"Dihydroxyferric Treads","Walk unharmed over volcanic magma vents.",RC3(R_OBSIDIAN,4,R_HIDE,4,R_FANG,6),0},
 {"Hydro-Foil Glider","Glide across high mountain chasms.",RC3(R_BONE,8,R_HIDE,8,R_FANG,10),0},
 {"Hydraulic Bola","Fires a pressured snare that crushes enemy posture.",RC2(R_HIDE,2,R_FLINT,3),1},
 {"Thermal Depth-Pot","Hurls a superheated brine canister.",RC2(R_RESIN,3,R_EMBERLEAF,2),1},
};

const ItemDef g_potions[NUM_POTIONS] = {
 {"Healing Draught","Restores 45% health.",RC2(R_VITAE,1,R_FERNROOT,2),0},
 {"Stamina Tonic","Refills stamina, +60% regen 12s.",RC2(R_VITAE,1,R_MOSSBLOOM,2),0},
 {"Haste Elixir","Instantly grants 1 ATB segment.",RC2(R_VITAE,2,R_EMBERLEAF,2),0},
 {"Frostskin Brew","+50% defense for 20s.",RC2(R_VITAE,2,R_FROSTCAP,2),0},
 {"Rage Philter","+40% damage for 20s.",RC3(R_VITAE,2,R_EMBERLEAF,1,R_BONE,2),0},
 {"Phoenix Draught","Rise again when downed in solo/lair.",RC4(R_VITAE,4,R_FERNROOT,1,R_EMBERLEAF,1,R_FROSTCAP,1),0},
};

const ItemDef g_pendants[NUM_PENDANTS] = {
 {"Pendant of Vigor","+25% max health.",RC2(R_LUMEN,2,R_AMBERITE,3),0},
 {"Pendant of the Gale","+35% stamina regen.",RC2(R_LUMEN,2,R_SKYQUARTZ,3),0},
 {"Pendant of Focus","+30% ATB charge rate.",RC2(R_LUMEN,2,R_JADEITE,3),0},
 {"Pendant of Ferocity","+15% crit chance.",RC2(R_LUMEN,2,R_BLOODSTONE,3),0},
 {"Pendant of the Bulwark","+12 defense.",RC3(R_LUMEN,3,R_AMBERITE,2,R_JADEITE,2),0},
 {"Pendant of Leeching","5% lifesteal.",RC3(R_LUMEN,3,R_BLOODSTONE,2,R_AMBERITE,2),0},
 {"Pendant of Endurance","Actions cost 25% less stamina.",RC3(R_LUMEN,3,R_JADEITE,2,R_AMBERITE,2),0},
};

const ItemDef g_serums[NUM_SERUMS] = {
 {"Venom Serum","Hits poison foes. Permanent.",RC2(R_ICHOR,2,R_MOSSBLOOM,2),0},
 {"Searing Serum","Hits set foes ablaze. Permanent.",RC2(R_ICHOR,2,R_EMBERLEAF,2),0},
 {"Rime Serum","Hits chill and slow foes. Permanent.",RC2(R_ICHOR,2,R_FROSTCAP,2),0},
 {"Sanguine Serum","Hits drain life. Permanent.",RC2(R_ICHOR,3,R_BLOODSTONE,1),0},
 {"Storm Serum","Hits arc lightning to nearby foes. Permanent.",RC2(R_ICHOR,3,R_SKYQUARTZ,1),0},
 {"Brute Serum","Hits crush posture. Permanent.",RC2(R_ICHOR,3,R_BONE,4),0},
 {"Keen Serum","+10% crit chance. Permanent.",RC3(R_ICHOR,2,R_FLINT,4,R_JADEITE,1),0},
};

const OhmDef g_ohms[NUM_OHMS] = {
 {"Overcharge Ohm","Up to +35% damage while it glows.",RC1(R_VITAE,0),3},
 {"Flux Ohm","Hits feed extra ATB.",RC1(R_LUMEN,1),3},
 {"Isotope Ohm","Up to -40% stamina costs.",RC1(R_VITAE,1),3},
 {"Gamma Ohm","Hits irradiate foes (damage over time).",RC1(R_ICHOR,1),4},
 {"Halflife Ohm","Up to +20% move speed.",RC1(R_VITAE,0),5},
};
