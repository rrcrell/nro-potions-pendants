#include "npc.h"

const NpcDef g_npcs[NUM_NPCS]={
 {"Nessa Quay","dock gossip"},{"Bram Rivet","weapon mender"},{"Tavi Salt","ferry keeper"},{"Orren Bell","innkeeper"},{"Mira Reed","herbalist"},{"Ssil Vane","Drakkin visitor"},
 {"Pella Fern","trail gossip"},{"Ivo Coil","springwright"},{"Linn Moss","guide"},{"Dara Green","innkeeper"},{"Fenn Seed","botanist"},{"Kresh Frill","Drakkin pilgrim"},
 {"Corra Shell","pearl gossip"},{"Jory Valve","harpoon mender"},{"Nima Tide","diver"},{"Etta Foam","innkeeper"},{"Ludo Coral","naturalist"},{"Vesh Azure","Drakkin envoy"},
 {"Hesta Mud","marsh gossip"},{"Rook Sump","pumpwright"},{"Sela Root","boatwoman"},{"Marn Fen","innkeeper"},{"Yula Bloom","healer"},{"Thess Mire","Drakkin wanderer"},
 {"Bibi Spore","market gossip"},{"Dax Brass","alloy smith"},{"Una Cap","forager"},{"Toll Mycel","innkeeper"},{"Vera Gill","mycologist"},{"Isska Veil","Drakkin scholar"},
 {"Zara Dune","caravan gossip"},{"Perr Flint","gunsmith"},{"Amon Shade","water scout"},{"Kira Well","innkeeper"},{"Suri Glass","relic reader"},{"Rhask Sun","Drakkin trader"},
 {"Cella Ash","crag gossip"},{"Garr Vent","pressure smith"},{"Neri Cinder","climber"},{"Bora Coal","innkeeper"},{"Ossa Scale","armour scholar"},{"Kav Ember","Drakkin exile"},
 {"Willa Rime","peak gossip"},{"Hobb Frost","seal mender"},{"Tess Pine","rope guide"},{"Eren Snow","innkeeper"},{"Alba Lichen","naturalist"},{"Srek White","Drakkin elder"},
 {"Fia Cloud","spire gossip"},{"Noll Wing","gliderwright"},{"Ari Gale","courier"},{"Lessa Sky","innkeeper"},{"Orla Star","lore keeper"},{"Zheel Crest","Drakkin skyfarer"}
};
NpcRelations g_relations;
static int speaker=-1,node=0,selection=0,opened=0;
static const char *greetings[9]={
 "Every ship brings a new story. Some passengers deserve better than the stories told about them.",
 "The fern trails carry voices farther than footsteps. Have you come to listen or to judge?",
 "Pearls are easier to weigh than rumours. The lagoon has plenty of both today.",
 "In this marsh, a whispered lie can travel farther than a boat. Mind what you carry.",
 "Spores thrive in damp rooms. So does gossip. Which have you brought into my inn?",
 "Caravans bring strange tools and stranger tales. I prefer to meet their owners first.",
 "The crag is loud enough without us shouting over strangers. Sit a moment.",
 "Cold air makes every word sound sharp. You need not make yours sharper.",
 "The sky roads brought newcomers again. Everyone below seems to know their lives better than they do."
};
static const char *secrets[9]={
 "A newcomer left a scorched family token on the quay. The blast took their home, not their courage. Ask before you judge.",
 "The refugees plant fernroot beside each camp. It marks people they lost, not a claim on our forest.",
 "The diver rescued a child carrying a broken pressure lance. The child called it Father's, not a weapon.",
 "Our boatwoman ferries newcomers quietly. The empty seats are for family who never reached the shore.",
 "The armour sheds green flakes like a moulting shell. Oxidation locks the alloy into a chitinous carapace; it is not a curse.",
 "A caravan ledger lists replacement seals beside burial cloth. They survived a factory accident, not some glorious ritual.",
 "A Drakkin smith warned the foundry before the blast. The warning was ignored. Their frills are still singed.",
 "Cold stiffens the weapon seals. A hunter lowered a jammed lance to save a stranger rather than risk firing again.",
 "The newcomers fled a shattered sky dock. Their weapons came from its rescue crews. Fear has rewritten the story below."
};

const char *npc_relationship(int score){
 return score<=-3?"Wary":score>=6?"Confidant":score>=3?"Friendly":"Acquaintance";
}
/* Every consequential response changes affinity once per resident, not per visit. */
int npc_choose(NpcRelations *r,int id,int n,int option){
 if(!r||id<0||id>=NUM_NPCS||option<0||option>2) return -1;
 int next=-1,delta=0;
 if(n==0) next=option==0?1:option==1?5:-1;
 else if(n==1){next=option==0?2:option==1?3:4; delta=option==0?2:option==1?-2:1;}
 else if(n==2){next=6;delta=option==0?2:option==1?-3:0;}
 else if(n==3){next=option==0?2:option==1?7:0;delta=option==0?1:option==1?-2:0;}
 else if(n==4){next=option==0?2:option==1?3:0;delta=option==0?1:option==1?-1:0;}
 else if(n==5) next=option==0?(r->affinity[id]>=3?8:9):option==1?1:-1;
 else if(n>=6&&n<=9) next=option==0?0:option==1?1:-1;
 if(delta){
  u32 bit=1u<<(n*3+option);
  if(!(r->choices[id]&bit)){
   r->choices[id]|=bit;
   r->affinity[id]=(i8)clampi(r->affinity[id]+delta,-10,10);
  }
 }
 return next;
}
static void path_for(int ch,char *path){snprintf(path,64,"relations_%d.dat",ch);}
void npc_save(int ch){
 char path[64];path_for(ch,path);FILE *f=fopen(path,"wb");
 if(f){u32 magic=0x4e504301u;fwrite(&magic,sizeof(magic),1,f);fwrite(&g_relations,sizeof(g_relations),1,f);fclose(f);}
}
void npc_load(int ch){
 memset(&g_relations,0,sizeof(g_relations));speaker=-1;
 char path[64];path_for(ch,path);FILE *f=fopen(path,"rb");
 if(f){u32 magic=0;NpcRelations r;
  if(fread(&magic,sizeof(magic),1,f)==1&&magic==0x4e504301u&&fread(&r,sizeof(r),1,f)==1){
   g_relations=r;for(int i=0;i<NUM_NPCS;i++)g_relations.affinity[i]=(i8)clampi(r.affinity[i],-10,10);
  }fclose(f);
 }
}
void npc_reset(int ch){memset(&g_relations,0,sizeof(g_relations));speaker=-1;npc_save(ch);}
static int position(int id,float *x,float *y){
 int inn=id/6,slot=id%6;
 if(inn>=g_ntotems)return 0;
 *x=(g_totems[inn].x+(slot%3-1)*2)*TILE+8;
 *y=(g_totems[inn].y+2+(slot/3)*2)*TILE+8;
 return 1;
}
static int nearby(void){
 if(g_lp.inHub||g_area!=AREA_OVER)return -1;
 int best=-1;float dist=21*21;
 for(int i=0;i<NUM_NPCS;i++){float x,y;if(!position(i,&x,&y))continue;
  float dx=x-g_lp.x,dy=y-g_lp.y,d=dx*dx+dy*dy;
  if(d<dist){best=i;dist=d;}
 }return best;
}
int npc_interact(void){
 int id=nearby();if(id<0)return 0;
 speaker=id;node=selection=0;opened=1;g_inMenu=1;snd_play(SFX_MENU);return 1;
}
int npc_update(void){
 if(speaker<0)return 0;
 if(g_area!=AREA_OVER||g_lp.inHub||(g_pl[g_mySlot].flags&PF_DOWNED)){speaker=-1;return 0;}
 if(opened){opened=0;return 1;}
 if(g_in.pressed[BTN_MENU]||g_in.pressed[BTN_DODGE]){speaker=-1;npc_save(g_prof.charId);return 1;}
 if(g_in.repeat[BTN_UP])selection=(selection+2)%3;
 if(g_in.repeat[BTN_DOWN])selection=(selection+1)%3;
 if(g_in.pressed[BTN_ATTACK]||g_in.pressed[BTN_INTERACT]){
  node=npc_choose(&g_relations,speaker,node,selection);selection=0;
  npc_save(g_prof.charId);snd_play(SFX_CONFIRM);
  if(node<0)speaker=-1;
 }return 1;
}
void npc_render_world(const Map *m,int camx,int camy){
 if(m!=&g_over||g_lp.inHub)return;
 int near=nearby();
 for(int i=0;i<NUM_NPCS;i++){
  float x,y;if(!position(i,&x,&y))continue;
  int sx=(int)x-camx,sy=(int)y-camy;if(sx<-200||sy<-160||sx>SCR_W+200||sy>SCR_H+40)continue;
  u32 coat=C3(80+(i*37)%130,110+(i*19)%120,100+(i*53)%140);
  gfx_ellipse_a(sx,sy+7,6,2,COL_BLACK,100);
  view_stand(sx,sy+9);
  gfx_rect(sx-4,sy-4,8,10,coat);gfx_rect(sx-3,sy-10,6,6,C3(218,183,139));
  gfx_rect(sx-4,sy-12,8,3,coat);gfx_rect(sx-3,sy+6,2,3,C3(65,64,76));gfx_rect(sx+1,sy+6,2,3,C3(65,64,76));
  if(i%6==5){gfx_line(sx-5,sy-9,sx-8,sy-13,coat);gfx_line(sx+5,sy-9,sx+8,sy-13,coat);gfx_line(sx+4,sy+3,sx+10,sy+6,coat);}
  if(i==near&&speaker<0){char b[64];snprintf(b,sizeof(b),"[E] %s",g_npcs[i].name);gfx_textc(sx,sy-22,b,C3(255,240,150));}
  view_stand_end();
 }
}
static const char *speech(void){
 switch(node){
 case 0:return g_relations.affinity[speaker]<=-3?"You helped that rumour grow. I remember. If you want a better welcome, give me a reason to trust your words.":greetings[speaker/6];
 case 1:return speaker%6==5?"They say we come from a land where we blow ourselves up. We fled a terrible accident. It is easier to laugh at strangers than to hear them.":speaker%2==0?"I heard the new ones are from a land where they blow themselves up. That's dockside talk, mind. I haven't asked a single newcomer if it's true.":"Do their weapons ever malfunction? A traveller said one hissed, then went silent. Was it broken, or did its owner choose not to fire?";
 case 2:return "You're right: a frightened traveller is still a person. Will you help stop the story, or only sound kind while I am listening?";
 case 3:return "That is an ugly way to speak about people who lost their homes. You can take it back, or show me what kind of neighbour you mean to be.";
 case 4:return speaker%2==1?"A worn pressure seal can make a lance hiss and stall. Oxide crust can jam a valve. That is a tool needing care, not proof its owner wants to explode.":"A porter heard it from a sailor who heard it in another port. No witness, no names. That chain is too thin to hold a verdict.";
 case 5:return "I mend what I can here: tools, journeys, and sometimes tempers. There is a story behind the newcomers' equipment, but I do not share it with everyone.";
 case 6:return g_relations.affinity[speaker]>=3?"I will remember your kindness. Come back when you want to hear what really happened, away from the market crowd.":"I will remember what you chose to say. A warm word means little if the next one turns cruel.";
 case 7:return "Enough. I will still speak with you, but my private stories are not yours to trade.";
 case 8:return secrets[speaker/6];
 default:return "Not yet. Listen to people without turning their pain into entertainment. Perhaps then I will trust you with the rest.";
 }
}
void npc_render_dialogue(void){
 if(speaker<0)return;
 static const char *options[10][3]={
  {"What are people saying?","Tell me about your work.","Goodbye."},
  {"They deserve a fair hearing.","Sounds like dangerous fools.","Who actually witnessed it?"},
  {"I will challenge the rumour.","I only said that to please you.","I need time to think."},
  {"I was unfair. I am sorry.","I stand by what I said.","Let us change the subject."},
  {"Then let us ask, not accuse.","A rumour is enough for me.","Something else, then."},
  {"Tell me the private story.","Any news about the newcomers?","I should go."},
  {"Tell me about yourself.","About that rumour...","Until next time."},
  {"Let us start again.","About that rumour...","I will leave you be."},
  {"Thank you for trusting me.","About the public rumour...","Your story stays with me."},
  {"Let us talk some more.","About the newcomers...","Fair enough. Goodbye."}
 };
 char b[96];gfx_rect(12,38,360,164,C3(19,28,38));gfx_panel(12,38,360,164);
 snprintf(b,sizeof(b),"%s - %s",g_npcs[speaker].name,g_npcs[speaker].role);
 gfx_text_sh(22,45,b,C3(255,226,155));
 snprintf(b,sizeof(b),"%s (%+d)",npc_relationship(g_relations.affinity[speaker]),g_relations.affinity[speaker]);
 gfx_text_sh(22,57,b,C3(139,226,201));
 gfx_text_wrap(22,73,336,speech(),C3(229,231,233));
 for(int i=0;i<3;i++){snprintf(b,sizeof(b),"%s %s",i==selection?">":" ",options[node][i]);gfx_text_sh(22,145+i*13,b,i==selection?C3(255,230,143):C3(176,190,204));}
}