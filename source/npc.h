/* Local conversations: stable roster IDs also index the per-hero save. */
#ifndef NPC_H
#define NPC_H
#include "pp.h"
#define NUM_NPCS (NUM_INNS*6)
typedef struct { const char *name, *role; } NpcDef;
typedef struct { i8 affinity[NUM_NPCS]; u32 choices[NUM_NPCS]; } NpcRelations;
extern const NpcDef g_npcs[NUM_NPCS];
extern NpcRelations g_relations;
const char *npc_relationship(int score);
int npc_choose(NpcRelations *relations,int npc,int node,int option);
void npc_load(int ch);
void npc_save(int ch);
void npc_reset(int ch);
int npc_interact(void);
int npc_update(void);
void npc_render_world(const Map *m,int camx,int camy);
void npc_render_dialogue(void);
#endif