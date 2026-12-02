/* sim.c - host-authoritative world simulation: enemies, bosses, telegraphs, projectiles, FX,
 * Inn respawn syncing, Party Up ready-launch, and Co-op Death -> Hub Sliding Block Puzzle flow */
#include "pp.h"

Enemy  g_en[MAX_EN];
Proj   g_proj[MAX_PROJ];
Tele   g_tele[MAX_TELE];
Fx     g_fx[MAX_FX];
DmgNum g_dn[MAX_DN];
PlayerEnt g_pl[MAX_PLAYERS];
int   g_area = AREA_OVER, g_warpSeq = 1, g_spawnX = 84*TILE, g_spawnY = 95*TILE;
int   g_partyLaunched = 0, g_partyInnSel = 0;
u16   g_partyInnMask = 1;
u32   g_bossFlags = 0;
float g_dayTime = 0.25f;

void fx_add(int kind,float x,float y,float ang,float r,float t,u32 col,int slot){
    for(int i=0;i<MAX_FX;i++) if(!g_fx[i].active){
        g_fx[i]=(Fx){1,(u8)kind,(u8)slot,x,y,ang,r,t,t,col}; return;
    }
}
void dn_add(float x,float y,int val,u32 col){
    for(int i=0;i<MAX_DN;i++) if(!g_dn[i].active){
        g_dn[i]=(DmgNum){1,x+frange(-4,4),y-6,0.75f,val,col}; return;
    }
}
static void proj_add(int owner,int slot,int kind,float x,float y,float vx,float vy,float life,float dmg,float r,int elem,int pierce){
    for(int i=0;i<MAX_PROJ;i++) if(!g_proj[i].active){
        memset(&g_proj[i],0,sizeof(Proj));
        g_proj[i].active=1; g_proj[i].owner=(u8)owner; g_proj[i].slot=(u8)slot; g_proj[i].kind=(u8)kind;
        g_proj[i].x=x; g_proj[i].y=y; g_proj[i].vx=vx; g_proj[i].vy=vy;
        g_proj[i].life=life; g_proj[i].dmg=dmg; g_proj[i].r=r; g_proj[i].elem=(u8)elem; g_proj[i].pierce=(u8)pierce;
        return;
    }
}
static void tele_add(int shape,int owner,int slot,float x,float y,float r,float ang,float len,float total,float dmg,int elem){
    for(int i=0;i<MAX_TELE;i++) if(!g_tele[i].active){
        g_tele[i]=(Tele){1,(u8)shape,(u8)owner,(u8)slot,(u8)elem,x,y,r,ang,len,total,total,dmg}; return;
    }
}

int sim_players_in_world(void){
    int n=0;
    for(int i=0;i<MAX_PLAYERS;i++) if(g_pl[i].active && g_pl[i].inWorld && !(g_pl[i].flags&PF_INHUB)) n++;
    return n<1?1:n;
}

static void spawn_enemy_slot(int idx,int type,int boss,float x,float y,int spawnIdx,int minion){
    Enemy*e=&g_en[idx];
    memset(e,0,sizeof(*e));
    e->active=1; e->boss=(u8)boss; e->type=(u8)type; e->state=ES_IDLE;
    e->x=e->tx=e->rx=e->homeX=x; e->y=e->ty=e->ry=e->homeY=y;
    e->spawnIdx=spawnIdx; e->minion=(u8)minion;
    float mult = 1.0f + 0.30f*(sim_players_in_world()-1);
    if(boss){
        const BossDef*bd=&g_bosses[type%NUM_BOSSES];
        e->hp=e->maxhp=bd->hp*mult;
        e->sta=e->maxsta=180.0f;
    } else {
        const EnemyDef*ed=&g_enemies[type%NUM_ENEMY_TYPES];
        e->hp=e->maxhp=ed->hp*mult;
        e->sta=e->maxsta=ed->big?90.0f:55.0f;
    }
    e->hpPct=100; e->staPct=100;
}

void sim_spawn_at_inn(int innIdx){
    innIdx = clampi(innIdx, 0, g_ntotems>0 ? g_ntotems-1 : 0);
    g_spawnX = g_totems[innIdx].x*TILE + TILE/2;
    g_spawnY = (g_totems[innIdx].y+1)*TILE + TILE/2;
    g_warpSeq++;
    if(!g_lp.inHub) local_spawn_at((float)g_spawnX,(float)g_spawnY);
}

void sim_enter_area(int area,int fromLair){
    g_area=area; g_warpSeq++;
    memset(g_en,0,sizeof(g_en));
    memset(g_proj,0,sizeof(g_proj));
    memset(g_tele,0,sizeof(g_tele));
    if(area==AREA_OVER){
        if(fromLair>=1 && fromLair<=NUM_WORLD_BOSSES){
            g_spawnX=g_lairs[fromLair-1].x*TILE+TILE/2;
            g_spawnY=(g_lairs[fromLair-1].y+1)*TILE+TILE/2;
        } else {
            int inn = clampi(g_prof.lastInn, 0, g_ntotems>0?g_ntotems-1:0);
            g_spawnX=g_totems[inn].x*TILE+TILE/2;
            g_spawnY=(g_totems[inn].y+1)*TILE+TILE/2;
        }
        int cnt=0;
        for(int i=0;i<g_nspawns && cnt<MAX_EN-16;i++){
            spawn_enemy_slot(cnt++,g_spawns[i].type,0,g_spawns[i].x*TILE+8.0f,g_spawns[i].y*TILE+8.0f,i,0);
        }
    } else if(area>=1 && area<=NUM_BOSSES){
        int bossIdx=area-1;
        world_gen_lair(&g_lair,g_seed,bossIdx);
        g_spawnX=g_lair.spawnX*TILE+TILE/2;
        g_spawnY=g_lair.spawnY*TILE+TILE/2;
        spawn_enemy_slot(0,bossIdx,1,20*TILE,11*TILE,-1,0);
        int bio=g_bosses[bossIdx].biome;
        const u8*be=g_biomes[bio].enemies;
        int pts[8][2]={{7,31},{9,34},{31,31},{33,34},{15,31},{24,31},{16,28},{23,28}};
        for(int i=0;i<8;i++){
            u8 et = (i>=6)? (u8)(45+(i&1)) : be[i%5];
            if(bossIdx==HIVE_BOSS) et = (u8)(EN_CREPULIN0 + i%3);
            spawn_enemy_slot(i+1,et,0,pts[i][0]*TILE+8.0f,pts[i][1]*TILE+8.0f,-1,0);
        }
    }
    if(!g_lp.inHub) local_spawn_at((float)g_spawnX,(float)g_spawnY);
}

void sim_reset_world(void){
    world_gen_overworld(&g_over,g_seed);
    world_gen_hub(&g_hub,g_prof.charId);
    sim_enter_area(AREA_OVER,0);
}

static void broadcast_event(NetEvent*ev){
    if(g_netMode!=NET_CLIENT) client_handle_event(ev);
    if(g_netMode==NET_HOST){
        for(int s=1;s<MAX_PLAYERS;s++) if(g_pl[s].active) net_host_queue(s,ev);
    }
}

static void damage_enemy(int idx,float dmg,int elem,float posture,int attackerSlot){
    Enemy*e=&g_en[idx];
    if(!e->active || e->state==ES_DEAD) return;
    if(e->state==ES_STUN) dmg*=1.8f;
    e->hp -= dmg;
    e->flash = 0.14f;
    e->sta -= posture;
    if(e->sta<=0 && e->state!=ES_STUN){
        e->sta=0; e->state=ES_STUN; e->st=e->boss?3.2f:2.4f;
        dn_add(e->x,e->y-10,0,C3(255,230,80));
        snd_play(SFX_BOSS);
    }
    if(elem & E_POISON){ e->poison=6.0f; e->poisonDps=fmaxf(e->poisonDps,dmg*0.22f+2.0f); }
    if(elem & E_BURN)  { e->burn=4.5f;   e->burnDps=fmaxf(e->burnDps,dmg*0.30f+3.0f); }
    if(elem & E_FROST) { e->frost=4.0f; }
    if(elem & E_RAD)   { e->rad=8.0f;    e->radDps=fmaxf(e->radDps,dmg*0.28f+3.0f); }
    if(elem & E_STAGGER){ e->sta -= 28.0f; if(e->sta<=0 && e->state!=ES_STUN){ e->sta=0; e->state=ES_STUN; e->st=2.5f; } }

    u32 col = (e->state==ES_STUN)?C3(255,240,90):((elem&E_CRIT)?C3(255,140,60):COL_WHITE);
    dn_add(e->x,e->y,(int)(dmg+0.5f),col);
    fx_add(FX_HIT,e->x,e->y,0,10,0.18f,col,attackerSlot);

    if(attackerSlot>=0 && attackerSlot<MAX_PLAYERS){
        g_pl[attackerSlot].hitCount++;
        if(elem & E_LEECH){
            g_pl[attackerSlot].hp = fminf(g_pl[attackerSlot].maxhp, g_pl[attackerSlot].hp + dmg*0.10f + 1.5f);
        }
    }

    if(e->hp<=0){
        e->hp=0; e->state=ES_DEAD; e->respawnT=38.0f;
        fx_add(FX_BOOM,e->x,e->y,0,e->boss?36:18,0.40f,C3(255,200,90),attackerSlot);
        snd_play(e->boss?SFX_BOSS:SFX_BOOM);
        if(e->boss){
            int b=e->type%NUM_BOSSES;
            g_bossFlags |= (1u<<b);
            g_bossDead = 1;
            map_set(&g_lair,20,11,T_DPORTAL);
            NetEvent ev={0}; ev.type=HE_BOSS; ev.b0=(u8)b; ev.i0=(i16)g_bosses[b].xp;
            broadcast_event(&ev);
        } else if(!e->minion){
            const EnemyDef*ed=&g_enemies[e->type%NUM_ENEMY_TYPES];
            NetEvent ev={0}; ev.type=HE_XP; ev.i0=ed->xp;
            ev.b0=ed->drop; ev.b1=(frand()<0.65f)?1:0;
            ev.b2=(frand()<0.35f)?ed->drop2:255;
            broadcast_event(&ev);
        }
    }
}

void host_handle_event(int slot,const NetEvent*e){
    if(e->type==EV_ATTACK){
        int shape=e->b0, elem=e->b1, param=e->b2;
        float x=e->f[0], y=e->f[1], ang=e->f[2], range=e->f[3], dmg=e->f[4];
        float posture = (float)e->i0;
        if(shape==SH_PROJ){
            int cnt = param & 15; if(cnt<1) cnt=1;
            int pierce = (param & 16)!=0;
            float spread = (cnt>1)?0.18f:0.0f;
            for(int i=0;i<cnt;i++){
                float a = ang + (i - (cnt-1)*0.5f)*spread;
                proj_add(0,slot,0,x+cosf(a)*10,y+sinf(a)*10,cosf(a)*210,sinf(a)*210,range/210.0f,dmg,5,elem,pierce);
            }
            snd_play(SFX_SHOOT);
            return;
        }
        if(shape==SH_RAIN){
            int cnt = param>0?param:5;
            for(int i=0;i<cnt;i++){
                float rx=x+cosf(ang)*55+frange(-range,range);
                float ry=y+sinf(ang)*55+frange(-range,range);
                tele_add(SH_NOVA,0,slot,rx,ry,22,0,0,0.45f+i*0.08f,dmg,elem);
            }
            return;
        }
        if(shape==SH_NOVA) fx_add(FX_NOVA,x,y,0,range,0.28f,C3(255,210,100),slot);
        else if(shape==SH_LINE || shape==SH_DASH) fx_add(FX_LINE,x,y,ang,range,0.24f,C3(255,220,130),slot);
        else fx_add(FX_SLASH,x,y,ang,range,0.20f,C3(255,240,180),slot);

        float halfArc = (param>0 ? param : 65) * (PI_F/180.0f);
        for(int i=0;i<MAX_EN;i++){
            Enemy*en=&g_en[i]; if(!en->active || en->state==ES_DEAD || en->hidden) continue;
            float er = en->boss?20.0f:(g_enemies[en->type].big?11.0f:8.0f);
            float dx=en->x-x, dy=en->y-y, d=sqrtf(dx*dx+dy*dy);
            int hit=0;
            if(shape==SH_NOVA){
                hit = (d <= range + er);
            } else if(shape==SH_LINE || shape==SH_DASH){
                float ca=cosf(ang), sa=sinf(ang);
                float u=dx*ca+dy*sa, v=fabsf(-dx*sa+dy*ca);
                hit = (u>=-er && u<=range+er && v<=14.0f+er);
            } else {
                if(d <= range + er){
                    float da=fmodf(atan2f(dy,dx)-ang+PI_F*3,PI_F*2)-PI_F;
                    hit = (fabsf(da) <= halfArc);
                }
            }
            if(hit){
                damage_enemy(i,dmg,elem,posture,slot);
                if(elem & E_SHOCK){
                    for(int j=0;j<MAX_EN;j++) if(j!=i && g_en[j].active && g_en[j].state!=ES_DEAD){
                        float dx2=g_en[j].x-en->x, dy2=g_en[j].y-en->y;
                        if(dx2*dx2+dy2*dy2 < 68*68){
                            damage_enemy(j,dmg*0.45f,0,6,slot);
                            fx_add(FX_LINE,en->x,en->y,atan2f(dy2,dx2),sqrtf(dx2*dx2+dy2*dy2),0.15f,C3(180,240,255),slot);
                            break;
                        }
                    }
                }
            }
        }
    } else if(e->type==EV_HEAL){
        float x=e->f[0], y=e->f[1], r=e->f[2], pct=e->f[3];
        fx_add(FX_HEAL,x,y,0,r,0.45f,C3(120,255,160),slot);
        for(int s=0;s<MAX_PLAYERS;s++) if(g_pl[s].active){
            float dx=g_pl[s].x-x, dy=g_pl[s].y-y;
            if(dx*dx+dy*dy<=r*r){
                g_pl[s].hp=fminf(g_pl[s].maxhp,g_pl[s].hp+g_pl[s].maxhp*pct);
                if(g_pl[s].flags&PF_DOWNED){ g_pl[s].flags&=~PF_DOWNED; g_pl[s].hp=g_pl[s].maxhp*0.4f; }
            }
        }
    } else if(e->type==EV_PHOENIX){
        if(slot>=0 && slot<MAX_PLAYERS){
            g_pl[slot].flags &= ~PF_DOWNED;
            g_pl[slot].hp = g_pl[slot].maxhp * 0.65f;
            g_pl[slot].invuln = 2.0f;
            fx_add(FX_NOVA,g_pl[slot].x,g_pl[slot].y,0,42,0.5f,C3(255,200,60),slot);
        }
    } else if(e->type==EV_AREA){
        int targetArea = e->i0;
        sim_enter_area(targetArea, g_area);
    } else if(e->type==EV_TOTEM){
        int tIdx = clampi(e->i0,0,g_ntotems-1);
        sim_spawn_at_inn(tIdx);
    } else if(e->type==EV_READY){
        if(slot>=0 && slot<MAX_PLAYERS){
            if(e->b0) g_pl[slot].flags |= PF_READY;
            else      g_pl[slot].flags &= ~PF_READY;
            g_pl[slot].innMask = (u16)e->i0 | 1u;
        }
    } else if(e->type==EV_PARTY_INN){
        int req = clampi(e->i0, 0, NUM_INNS-1);
        if(g_partyInnMask & (1u<<req)) g_partyInnSel = req;
    } else if(e->type==EV_REJOIN){
        /* Player solved the Escape Sliding Block Puzzle in their Hub and rejoins the party! */
        if(slot>=0 && slot<MAX_PLAYERS){
            PlayerEnt*p=&g_pl[slot];
            p->flags &= ~(PF_DOWNED|PF_INHUB);
            p->inWorld = 1;
            p->hp = p->maxhp;
            p->invuln = 2.5f;
            /* Spawn near a living party member in the campaign world, or at the synced Inn */
            float rx=(float)g_spawnX, ry=(float)g_spawnY;
            for(int o=0;o<MAX_PLAYERS;o++) if(o!=slot && g_pl[o].active && g_pl[o].inWorld && !(g_pl[o].flags&(PF_INHUB|PF_DOWNED))){
                rx=g_pl[o].x+12.0f; ry=g_pl[o].y; break;
            }
            p->x=p->rx=rx; p->y=p->ry=ry;
            fx_add(FX_NOVA,rx,ry,0,34,0.45f,C3(120,255,220),slot);
        }
    }
}

static void hurt_player(int s,float rawDmg){
    PlayerEnt*p=&g_pl[s];
    if(!p->active || !p->inWorld || (p->flags&(PF_INHUB|PF_DODGE|PF_DOWNED)) || p->invuln>0) return;
    float mult = 100.0f / (100.0f + fmaxf(0.0f,p->def));
    if(p->flags & PF_WINDED) mult *= 1.35f;
    float dmg = fmaxf(1.0f, rawDmg * mult);
    p->hp -= dmg;
    p->hurtT = 0.25f;
    p->invuln = 0.55f;
    dn_add(p->x,p->y-8,(int)(dmg+0.5f),C3(255,70,70));
    if(s==g_mySlot) snd_play(SFX_HURT);
    if(p->hp<=0){
        p->hp=0;
        if(g_netMode != NET_OFF){
            /* Online Co-op Multiplayer: dying sends the player to their Hub world,
             * where they must solve the Escape Sliding Block Puzzle to rejoin the party! */
            p->hp = p->maxhp;
            p->inWorld = 0;
            p->flags |= PF_INHUB;
            p->flags &= ~PF_DOWNED;
            NetEvent ev={0}; ev.type=HE_DEATH_HUB; ev.b0=(u8)s;
            if(s==g_mySlot) client_handle_event(&ev);
            else net_host_queue(s,&ev);
        } else {
            p->flags|=PF_DOWNED; p->downT=25.0f; p->reviveT=0;
        }
    }
}

static int find_target(float x,float y,float maxDist,float*outD){
    int best=-1; float bestD=maxDist*maxDist;
    for(int s=0;s<MAX_PLAYERS;s++){
        PlayerEnt*p=&g_pl[s];
        if(!p->active || !p->inWorld || (p->flags&(PF_INHUB|PF_DOWNED))) continue;
        float dx=p->x-x, dy=p->y-y, d=dx*dx+dy*dy;
        if(d<bestD){ bestD=d; best=s; }
    }
    if(outD) *outD=sqrtf(bestD);
    return best;
}

void sim_update(float dt){
    g_dayTime = fmodf(g_dayTime + dt/360.0f, 1.0f);

    for(int i=0;i<MAX_FX;i++) if(g_fx[i].active){ g_fx[i].t-=dt; if(g_fx[i].t<=0) g_fx[i].active=0; }
    for(int i=0;i<MAX_DN;i++) if(g_dn[i].active){ g_dn[i].y-=18*dt; g_dn[i].t-=dt; if(g_dn[i].t<=0) g_dn[i].active=0; }

    if(g_netMode==NET_CLIENT){
        for(int i=0;i<MAX_EN;i++) if(g_en[i].active){
            g_en[i].rx = lerpf(g_en[i].rx, g_en[i].tx, clampf(dt*14.0f,0,1));
            g_en[i].ry = lerpf(g_en[i].ry, g_en[i].ty, clampf(dt*14.0f,0,1));
            if(g_en[i].flash>0) g_en[i].flash-=dt;
        }
        for(int s=0;s<MAX_PLAYERS;s++) if(g_pl[s].active && s!=g_mySlot){
            g_pl[s].rx = lerpf(g_pl[s].rx, g_pl[s].x, clampf(dt*15.0f,0,1));
            g_pl[s].ry = lerpf(g_pl[s].ry, g_pl[s].y, clampf(dt*15.0f,0,1));
        }
        return;
    }

    /* Update union of visited Inns across all connected party members */
    u16 mask = g_prof.innMask | 1u;
    int totalActive = 0, totalReady = 0;
    for(int s=0;s<MAX_PLAYERS;s++) if(g_pl[s].active){
        mask |= g_pl[s].innMask | 1u;
        totalActive++;
        if(g_pl[s].flags & PF_READY) totalReady++;
    }
    g_partyInnMask = mask;
    if(!(g_partyInnMask & (1u<<g_partyInnSel))) g_partyInnSel = 0;

    /* In Party Up lobby: once all connected party members have readied up, launch at the selected Inn! */
    if(g_netMode==NET_HOST && !g_partyLaunched && totalActive>=1 && totalReady==totalActive){
        g_partyLaunched = 1;
        g_area = AREA_OVER;
        sim_spawn_at_inn(g_partyInnSel);
        NetEvent ev={0}; ev.type=HE_PARTY_START; ev.i0=(i16)g_partyInnSel;
        broadcast_event(&ev);
    }

    Map*m = area_map(g_area);

    if(g_area>=1 && g_area<=NUM_BOSSES && !g_gateOpen){
        int guards=0;
        for(int i=1;i<=8;i++) if(g_en[i].active && g_en[i].state!=ES_DEAD) guards++;
        if(guards==0){
            g_gateOpen=1;
            snd_play(SFX_CONFIRM);
            msg_push("The Hydraulic Bulkhead grinds open!");
        }
    }

    /* Update players: solo wipe check */
    int alive=0, inWorld=0;
    for(int s=0;s<MAX_PLAYERS;s++){
        PlayerEnt*p=&g_pl[s];
        if(!p->active) continue;
        if(p->invuln>0) p->invuln-=dt;
        if(p->hurtT>0)  p->hurtT-=dt;
        if(p->inWorld && !(p->flags&PF_INHUB)){
            inWorld++;
            if(!(p->flags&PF_DOWNED)) alive++;
        }
        p->rx=p->x; p->ry=p->y;
    }
    if(g_netMode==NET_OFF && inWorld>0 && alive==0){
        /* Solo defeat: respawn at last synced Inn */
        for(int s=0;s<MAX_PLAYERS;s++) if(g_pl[s].active){
            g_pl[s].flags &= ~PF_DOWNED;
            g_pl[s].hp = g_pl[s].maxhp;
        }
        /* Solo death: the soul descends into the Crepulin Hive and must slay its Matriarch to revive */
        sim_enter_area(AREA_HIVE,0);
        NetEvent ev={0}; ev.type=HE_WIPE; broadcast_event(&ev);
    }

    /* Update Telegraphs */
    for(int i=0;i<MAX_TELE;i++){
        Tele*t=&g_tele[i]; if(!t->active) continue;
        t->t -= dt;
        if(t->t <= 0){
            t->active=0;
            if(t->owner==0){
                fx_add(FX_NOVA,t->x,t->y,0,t->r,0.28f,C3(255,160,60),t->slot);
                snd_play(SFX_BOOM);
                for(int j=0;j<MAX_EN;j++) if(g_en[j].active && g_en[j].state!=ES_DEAD){
                    float dx=g_en[j].x-t->x, dy=g_en[j].y-t->y;
                    if(dx*dx+dy*dy <= (t->r+10)*(t->r+10)) damage_enemy(j,t->dmg,t->elem,16,t->slot);
                }
            } else {
                fx_add(t->shape==SH_LINE?FX_LINE:FX_NOVA,t->x,t->y,t->ang,t->shape==SH_LINE?t->len:t->r,0.25f,C3(255,90,60),255);
                snd_play(SFX_BOOM);
                for(int s=0;s<MAX_PLAYERS;s++){
                    PlayerEnt*p=&g_pl[s]; if(!p->active||!p->inWorld||(p->flags&PF_INHUB)) continue;
                    float dx=p->x-t->x, dy=p->y-t->y;
                    int hit=0;
                    if(t->shape==SH_LINE){
                        float ca=cosf(t->ang), sa=sinf(t->ang);
                        float u=dx*ca+dy*sa, v=fabsf(-dx*sa+dy*ca);
                        hit = (u>=0 && u<=t->len && v<=t->r);
                    } else {
                        hit = (dx*dx+dy*dy <= (t->r+6)*(t->r+6));
                    }
                    if(hit) hurt_player(s,t->dmg);
                }
            }
        }
    }

    /* Update Projectiles */
    for(int i=0;i<MAX_PROJ;i++){
        Proj*pr=&g_proj[i]; if(!pr->active) continue;
        pr->x += pr->vx*dt; pr->y += pr->vy*dt; pr->life -= dt;
        int tx=(int)(pr->x/TILE), ty=(int)(pr->y/TILE);
        int mt=map_get(m,tx,ty);
        if(pr->life<=0 || mt==T_DWALL || mt==T_HWALL || mt==T_ROCK || mt==T_TREE || mt==T_PINE){
            if(pr->kind==2) tele_add(SH_NOVA,0,pr->slot,pr->x,pr->y,28,0,0,0.05f,pr->dmg,E_BURN);
            pr->active=0; continue;
        }
        if(pr->owner==0){
            for(int j=0;j<MAX_EN;j++){
                Enemy*en=&g_en[j]; if(!en->active||en->state==ES_DEAD||en->hidden) continue;
                if(pr->hitMask[j>>3]&(1<<(j&7))) continue;
                float er=en->boss?20.0f:9.0f;
                float dx=en->x-pr->x, dy=en->y-pr->y;
                if(dx*dx+dy*dy <= (pr->r+er)*(pr->r+er)){
                    pr->hitMask[j>>3]|=(1<<(j&7));
                    float post = (pr->kind==1)?45.0f:12.0f;
                    damage_enemy(j,pr->dmg,pr->elem,post,pr->slot);
                    if(pr->kind==2) tele_add(SH_NOVA,0,pr->slot,pr->x,pr->y,28,0,0,0.02f,pr->dmg*0.6f,E_BURN);
                    if(!pr->pierce){ pr->active=0; break; }
                }
            }
        } else {
            for(int s=0;s<MAX_PLAYERS;s++){
                PlayerEnt*p=&g_pl[s]; if(!p->active||!p->inWorld||(p->flags&PF_INHUB)) continue;
                float dx=p->x-pr->x, dy=p->y-pr->y;
                if(dx*dx+dy*dy <= (pr->r+6)*(pr->r+6)){
                    hurt_player(s,pr->dmg); pr->active=0; break;
                }
            }
        }
    }

    /* Update Enemies & Bosses */
    for(int i=0;i<MAX_EN;i++){
        Enemy*e=&g_en[i]; if(!e->active) continue;
        if(e->flash>0) e->flash-=dt;
        if(e->state==ES_DEAD){
            if(g_area==AREA_OVER && !e->boss && !e->minion){
                e->respawnT -= dt;
                if(e->respawnT<=0) spawn_enemy_slot(i,e->type,0,e->homeX,e->homeY,e->spawnIdx,0);
            }
            continue;
        }
        if(e->poison>0){ e->poison-=dt; e->hp-=e->poisonDps*dt; }
        if(e->burn>0)  { e->burn-=dt;   e->hp-=e->burnDps*dt; }
        if(e->rad>0)   { e->rad-=dt;    e->hp-=e->radDps*dt; }
        if(e->frost>0) e->frost-=dt;
        if(e->hp<=0){ damage_enemy(i,1,0,0,0); continue; }

        float spdMul = (e->frost>0)?0.55f:1.0f;
        float dist=9999.0f;
        int tgt = find_target(e->x,e->y,e->boss?260.0f:165.0f,&dist);

        if(e->state==ES_STUN){
            e->st -= dt;
            if(e->st<=0){ e->state=ES_IDLE; e->sta=e->maxsta; }
            goto sync_pos;
        }
        e->sta = fminf(e->maxsta, e->sta + dt*6.0f);
        if(e->cd>0) e->cd-=dt;

        if(e->boss){
            const BossDef*bd=&g_bosses[e->type%NUM_BOSSES];
            if(e->hp < e->maxhp*0.5f) e->enraged=1;
            float bspd = bd->speed * (e->enraged?1.28f:1.0f) * spdMul;
            if(tgt<0){ e->state=ES_IDLE; goto sync_pos; }
            PlayerEnt*tp=&g_pl[tgt];
            float ang = atan2f(tp->y-e->y, tp->x-e->x);
            if(cosf(ang)<0) e->facing=1; else e->facing=0;

            if(e->state==ES_IDLE || e->state==ES_CHASE){
                e->state=ES_CHASE;
                move_slide(m,&e->x,&e->y,cosf(ang)*bspd*dt,sinf(ang)*bspd*dt,16,0);
                if(e->cd<=0){
                    int pick = rand()%7;
                    for(int k=0;k<7;k++){ int b=(pick+k)%7; if(bd->patterns&(1<<b)){ e->pat=(u8)(1<<b); break; } }
                    e->state=ES_WINDUP;
                    e->st = e->enraged?0.55f:0.75f;
                    e->aang = ang; e->ax = tp->x; e->ay = tp->y;
                    if(e->pat==P_SLAM)        tele_add(SH_NOVA,1,255,e->x,e->y,48,0,0,e->st,bd->dmg*1.2f,0);
                    else if(e->pat==P_CHARGE) tele_add(SH_LINE,1,255,e->x,e->y,18,ang,135,e->st,bd->dmg*1.1f,0);
                    else if(e->pat==P_QUAKE){
                        for(int k=0;k<4;k++) tele_add(SH_NOVA,1,255,tp->x+frange(-45,45),tp->y+frange(-45,45),26,0,0,e->st+k*0.12f,bd->dmg,0);
                    } else if(e->pat==P_LEAP) tele_add(SH_NOVA,1,255,tp->x,tp->y,40,0,0,e->st,bd->dmg*1.25f,0);
                }
            } else if(e->state==ES_WINDUP){
                e->st -= dt;
                if(e->st<=0){
                    e->state=ES_ATTACK; e->st=0.45f;
                    if(e->pat==P_SPREAD){
                        for(int k=-2;k<=2;k++){
                            float a=e->aang+k*0.24f;
                            proj_add(1,255,0,e->x,e->y,cosf(a)*155,sinf(a)*155,1.8f,bd->dmg,5,0,0);
                        }
                        snd_play(SFX_SHOOT);
                    } else if(e->pat==P_RING){
                        int n=e->enraged?12:8;
                        for(int k=0;k<n;k++){
                            float a=k*(PI_F*2/n);
                            proj_add(1,255,0,e->x,e->y,cosf(a)*130,sinf(a)*130,2.0f,bd->dmg*0.9f,5,0,0);
                        }
                        snd_play(SFX_SHOOT);
                    } else if(e->pat==P_SUMMON){
                        for(int k=0;k<2;k++) for(int j=16;j<MAX_EN;j++) if(!g_en[j].active || g_en[j].state==ES_DEAD){
                            spawn_enemy_slot(j,bd->minion,0,e->x+frange(-32,32),e->y+frange(-32,32),-1,1); break;
                        }
                    } else if(e->pat==P_LEAP){
                        e->x=e->ax; e->y=e->ay;
                    }
                }
            } else if(e->state==ES_ATTACK){
                if(e->pat==P_CHARGE) move_slide(m,&e->x,&e->y,cosf(e->aang)*260*dt,sinf(e->aang)*260*dt,16,0);
                e->st -= dt;
                if(e->st<=0){ e->state=ES_RECOVER; e->st=0.45f; e->cd=e->enraged?1.1f:1.6f; }
            } else if(e->state==ES_RECOVER){
                e->st -= dt; if(e->st<=0) e->state=ES_CHASE;
            }
        } else {
            const EnemyDef*ed=&g_enemies[e->type%NUM_ENEMY_TYPES];
            float espd = ed->speed * spdMul;
            int flyer = (ed->beh==BH_FLYER);
            if(tgt<0){
                e->state=ES_IDLE; e->hidden=0;
                float dx=e->homeX-e->x, dy=e->homeY-e->y;
                if(dx*dx+dy*dy>16) move_slide(m,&e->x,&e->y,clampf(dx,-1,1)*espd*0.5f*dt,clampf(dy,-1,1)*espd*0.5f*dt,6,flyer?GM_GOURD|GM_TREADS|GM_GLIDER:0);
                goto sync_pos;
            }
            PlayerEnt*tp=&g_pl[tgt];
            float ang=atan2f(tp->y-e->y,tp->x-e->x);
            if(cosf(ang)<0) e->facing=1; else e->facing=0;

            if(e->state==ES_IDLE || e->state==ES_CHASE){
                e->state=ES_CHASE;
                if(ed->beh==BH_TURRET){
                    if(e->cd<=0 && dist<150){
                        e->state=ES_WINDUP; e->st=0.5f; e->aang=ang;
                    }
                } else if(ed->beh==BH_SHOOTER){
                    if(dist>95) move_slide(m,&e->x,&e->y,cosf(ang)*espd*dt,sinf(ang)*espd*dt,6,0);
                    else if(dist<55) move_slide(m,&e->x,&e->y,-cosf(ang)*espd*0.7f*dt,-sinf(ang)*espd*0.7f*dt,6,0);
                    if(e->cd<=0 && dist<150){ e->state=ES_WINDUP; e->st=0.5f; e->aang=ang; }
                } else if(ed->beh==BH_BURROW){
                    if(dist>48 && e->cd<=0){
                        e->hidden=1;
                        move_slide(m,&e->x,&e->y,cosf(ang)*espd*1.5f*dt,sinf(ang)*espd*1.5f*dt,6,0);
                    } else {
                        e->hidden=0;
                        move_slide(m,&e->x,&e->y,cosf(ang)*espd*dt,sinf(ang)*espd*dt,6,0);
                        if(dist<28 && e->cd<=0){
                            e->state=ES_WINDUP; e->st=0.45f;
                            tele_add(SH_NOVA,1,255,e->x,e->y,20,0,0,0.45f,ed->dmg,0);
                        }
                    }
                } else if(ed->beh==BH_CHARGER){
                    move_slide(m,&e->x,&e->y,cosf(ang)*espd*dt,sinf(ang)*espd*dt,6,0);
                    if(dist<90 && e->cd<=0){
                        e->state=ES_WINDUP; e->st=0.55f; e->aang=ang;
                        tele_add(SH_LINE,1,255,e->x,e->y,11,ang,85,0.55f,ed->dmg*1.15f,0);
                    }
                } else {
                    float hop = (ed->beh==BH_HOPPER)? (fabsf(sinf(g_time*6.0f+i))*1.5f) : 1.0f;
                    move_slide(m,&e->x,&e->y,cosf(ang)*espd*hop*dt,sinf(ang)*espd*hop*dt,6,flyer?GM_GOURD|GM_TREADS|GM_GLIDER:0);
                    if(dist<24 && e->cd<=0){
                        e->state=ES_WINDUP; e->st=0.42f; e->aang=ang;
                        tele_add(SH_NOVA,1,255,e->x+cosf(ang)*10,e->y+sinf(ang)*10,16,0,0,0.42f,ed->dmg,0);
                    }
                }
            } else if(e->state==ES_WINDUP){
                e->st -= dt;
                if(e->st<=0){
                    e->state=ES_ATTACK; e->st=0.28f;
                    if(ed->beh==BH_SHOOTER || ed->beh==BH_TURRET){
                        proj_add(1,255,0,e->x,e->y,cosf(e->aang)*135,sinf(e->aang)*135,1.6f,ed->dmg,4,ed->elem,0);
                    }
                }
            } else if(e->state==ES_ATTACK){
                if(ed->beh==BH_CHARGER) move_slide(m,&e->x,&e->y,cosf(e->aang)*195*dt,sinf(e->aang)*195*dt,6,0);
                e->st -= dt;
                if(e->st<=0){ e->state=ES_RECOVER; e->st=0.35f; e->cd=1.35f; }
            } else if(e->state==ES_RECOVER){
                e->st -= dt; if(e->st<=0) e->state=ES_CHASE;
            }
        }
    sync_pos:
        e->tx=e->x; e->ty=e->y; e->rx=e->x; e->ry=e->y;
        e->hpPct  = (u8)clampi((int)(e->hp*100.0f/fmaxf(1.0f,e->maxhp)+0.5f),0,100);
        e->staPct = (u8)clampi((int)(e->sta*100.0f/fmaxf(1.0f,e->maxsta)+0.5f),0,100);
    }
}
