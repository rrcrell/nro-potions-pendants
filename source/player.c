/* player.c - character profiles, ATB + stamina tension combat, radioactive ohm decay,
 * Inn rest/sleep/respawn sync, Subaquatic Hub stations, and Co-op Escape Sliding Block Puzzle */
#include <stdarg.h>
#include "pp.h"
#include "npc.h"

Profile g_prof;
Stats   g_st;
Local   g_lp;
int     g_inMenu = 0;

/* Message log */
typedef struct { char text[96]; float t; } MsgLine;
#define MAX_MSG 5
static MsgLine g_msgs[MAX_MSG];

void msg_push(const char*fmt,...){
    for(int i=MAX_MSG-1;i>0;i--) g_msgs[i]=g_msgs[i-1];
    va_list ap; va_start(ap,fmt);
    vsnprintf(g_msgs[0].text,sizeof(g_msgs[0].text),fmt,ap);
    va_end(ap);
    g_msgs[0].t = 5.0f;
}

/* ------------------------------------------------------------------ Profile & Save */
static void save_path(int ch,char*out,size_t n){
    snprintf(out,n,"save_%s.dat",g_chars[ch%NUM_CHARS].name);
}
void profile_new(Profile*p,int ch){
    ch%=NUM_CHARS;
    memset(p,0,sizeof(*p));
    p->version=GAME_VERSION; p->charId=ch;
    strncpy(p->name,g_chars[ch].name,15);
    for(int i=0;i<A_COUNT;i++) p->attr[i]=g_chars[ch].baseAttr[i];
    p->weaponOwned[0]=1; p->weaponLvl[0]=1; p->weaponEq=0;
    p->armourOwned[0]=1; p->armourLvl[0]=1; p->armourEq=0;
    p->skill[3][0]=1;
    p->equipAb[0]=3*4+0; p->equipAb[1]=-1; p->equipAb[2]=-1;
    p->pendEq[0]=-1; p->pendEq[1]=-1;
    for(int i=0;i<MAX_OHM_ITEMS;i++) p->ohmInv[i].type=255;
    p->potions[PO_HEAL]=3;
    p->potions[PO_STAMINA]=2;
    p->res[R_VITAE]=3; p->res[R_LUMEN]=2; p->res[R_ICHOR]=2;
    p->res[R_FERNROOT]=4; p->res[R_AMBERITE]=3;
    p->res[R_BONE]=4; p->res[R_HIDE]=4; p->res[R_FLINT]=4; p->res[R_RESIN]=2;
    p->ohmite=4.0f;
    p->xp=250; p->xpTotal=250;
    /* Players arrive at Sand and Sail Inn, Sandbanks Harbour (Inn 0 unlocked & synced) */
    p->innMask = 1u;
    p->lastInn = 0;
}
int profile_load(Profile*p,int ch){
    char path[64]; save_path(ch,path,sizeof(path));
    FILE*f=fopen(path,"rb");
    if(!f) return 0;
    Profile tmp;
    size_t r=fread(&tmp,1,sizeof(Profile),f);
    fclose(f);
    if(r!=sizeof(Profile) || tmp.version!=GAME_VERSION || tmp.charId!=ch) return 0;
    tmp.innMask |= 1u;
    *p=tmp;
    return 1;
}
void profile_save(const Profile*p){
    char path[64]; save_path(p->charId,path,sizeof(path));
    FILE*f=fopen(path,"wb");
    if(f){ fwrite(p,1,sizeof(Profile),f); fclose(f); }
    npc_save(p->charId);
}

int profile_level(const Profile*p){
    int sum=0;
    for(int i=0;i<A_COUNT;i++) sum += p->attr[i] - g_chars[p->charId].baseAttr[i];
    for(int t=0;t<6;t++)for(int n=0;n<4;n++) if(p->skill[t][n]) sum++;
    return 1 + sum;
}
int attr_cost(const Profile*p,int a){
    int extra = p->attr[a] - g_chars[p->charId].baseAttr[a];
    if(extra<0) extra=0;
    return 60 + extra*45;
}
int weapon_sockets(const Profile*p,int tier){
    int s = 1 + tier/2 + (p->weaponLvl[tier]>=3?1:0);
    return clampi(s,1,MAX_SOCKETS);
}
int gadget_mask(const Profile*p){
    int m=0;
    if(p->gadgetOwned[G_GOURD])  m|=GM_GOURD;
    if(p->gadgetOwned[G_TREADS]) m|=GM_TREADS;
    if(p->gadgetOwned[G_GLIDER]) m|=GM_GLIDER;
    return m;
}
int recipe_can(const Profile*p,const Recipe*r,int ohmite){
    if(ohmite>0 && (int)floorf(p->ohmite)<ohmite) return 0;
    for(int i=0;i<4;i++) if(r->q[i]>0 && p->res[r->r[i]%R_COUNT]<r->q[i]) return 0;
    return 1;
}
void recipe_pay(Profile*p,const Recipe*r,int ohmite){
    if(ohmite>0) p->ohmite = fmaxf(0.0f, p->ohmite - ohmite);
    for(int i=0;i<4;i++) if(r->q[i]>0) p->res[r->r[i]%R_COUNT] -= r->q[i];
}

void profile_stats(const Profile*p,Stats*s){
    memset(s,0,sizeof(*s));
    const CharDef*cd=&g_chars[p->charId%NUM_CHARS];
    int vit=p->attr[A_VIT], str=p->attr[A_STR], agi=p->attr[A_AGI], foc=p->attr[A_FOC], end=p->attr[A_END];
    int wt=clampi(p->weaponEq,0,NUM_WEAPON_TIERS-1);
    int at=clampi(p->armourEq,0,NUM_ARMOURS-1);
    float wDmg = g_weapons[p->charId][wt].dmg * (1.0f + 0.16f*(p->weaponLvl[wt]-1));
    float aDef = g_armours[at].def * (1.0f + 0.16f*(p->armourLvl[at]-1));
    float aHp  = g_armours[at].hp  * (1.0f + 0.12f*(p->armourLvl[at]-1));

    float hpMul=1.0f, dmgMul=1.0f, staMul=1.0f, regMul=1.0f, atbMul=1.0f, spdMul=1.0f, costMul=1.0f, spellMul=1.0f, postMul=1.0f;
    float flatDef=0, crit=0.04f+agi*0.01f, leech=0.0f;

    for(int t=0;t<3;t++)for(int n=0;n<4;n++) if(p->skill[t][n]){
        const SkillNode*sn=&g_trees[p->charId][t].n[n];
        switch(sn->stat){
        case ST_HP:      hpMul+=sn->val; break;
        case ST_DMG:     dmgMul+=sn->val; break;
        case ST_STA:     staMul+=sn->val; break;
        case ST_REGEN:   regMul+=sn->val; break;
        case ST_ATB:     atbMul+=sn->val; break;
        case ST_DEF:     flatDef+=sn->val; break;
        case ST_CRIT:    crit+=sn->val; break;
        case ST_SPEED:   spdMul+=sn->val; break;
        case ST_LEECH:   leech+=sn->val; break;
        case ST_STACOST: costMul-=sn->val; break;
        case ST_SPELL:   spellMul+=sn->val; break;
        case ST_POSTURE: postMul+=sn->val; break;
        }
    }
    for(int k=0;k<2;k++){
        int pe=p->pendEq[k];
        if(pe<0 || pe>=NUM_PENDANTS || !p->pendOwned[pe]) continue;
        if(pe==PE_VIGOR)    hpMul+=0.25f;
        if(pe==PE_GALE)     regMul+=0.35f;
        if(pe==PE_FOCUS)    atbMul+=0.30f;
        if(pe==PE_FEROCITY) crit+=0.15f;
        if(pe==PE_BULWARK)  flatDef+=12.0f;
        if(pe==PE_LEECH)    leech+=0.05f;
        if(pe==PE_ENDURE)   costMul-=0.25f;
    }
    int ns=weapon_sockets(p,wt);
    for(int k=0;k<ns;k++){
        int sk=p->sock[wt][k];
        if(sk>=1 && sk<=NUM_SERUMS){
            int se=sk-1;
            if(se==SE_VENOM)    s->elem|=E_POISON;
            if(se==SE_SEAR)     s->elem|=E_BURN;
            if(se==SE_RIME)     s->elem|=E_FROST;
            if(se==SE_SANGUINE){ s->elem|=E_LEECH; leech+=0.05f; }
            if(se==SE_STORM)    s->elem|=E_SHOCK;
            if(se==SE_BRUTE)   { s->elem|=E_STAGGER; postMul+=0.30f; }
            if(se==SE_KEEN)     crit+=0.10f;
        } else if(sk>=100 && sk<100+NUM_OHMS){
            int oh=sk-100;
            float f=clampf(p->sockCharge[wt][k]/100.0f,0.15f,1.0f);
            if(oh==OH_OVERCHARGE) dmgMul += 0.35f*f;
            if(oh==OH_FLUX)       atbMul += 0.45f*f;
            if(oh==OH_ISOTOPE)    costMul -= 0.40f*f;
            if(oh==OH_GAMMA)      s->elem |= E_RAD;
            if(oh==OH_HALFLIFE)   spdMul += 0.20f*f;
        }
    }

    s->maxhp   = (cd->baseHp + vit*14.0f + aHp + p->hearts*18.0f) * hpMul;
    s->maxsta  = (80.0f + end*9.0f + agi*4.0f) * staMul;
    s->staRegen= (26.0f + end*3.2f) * regMul;
    s->atbRate = (0.14f + foc*0.022f) * atbMul;
    s->dmg     = (wDmg + str*2.8f) * dmgMul;
    s->spell   = (wDmg*0.95f + foc*3.4f) * spellMul * dmgMul;
    s->def     = aDef + end*2.0f + flatDef;
    s->speed   = (86.0f + agi*3.0f) * spdMul;
    s->crit    = clampf(crit,0.0f,0.75f);
    s->leech   = leech;
    if(leech>0) s->elem |= E_LEECH;
    s->staCost = clampf(costMul,0.35f,1.5f);
    s->posture = (14.0f + str*1.8f) * postMul;
}

void profile_tick(Profile*p,float dt){
    p->playTime += dt;
    if(p->ohmite > 0){
        p->ohmite = fmaxf(0.0f, p->ohmite - dt*0.012f);
    }
    for(int i=0;i<MAX_OHM_ITEMS;i++) if(p->ohmInv[i].type<NUM_OHMS){
        p->ohmInv[i].charge -= dt*0.18f;
        if(p->ohmInv[i].charge<=0) p->ohmInv[i].type=255;
    }
    for(int w=0;w<NUM_WEAPON_TIERS;w++)for(int k=0;k<MAX_SOCKETS;k++){
        int sk=p->sock[w][k];
        if(sk>=100 && sk<100+NUM_OHMS){
            float rate = (w==p->weaponEq && !g_lp.inHub)? 0.45f : 0.15f;
            p->sockCharge[w][k] -= dt*rate;
            if(p->sockCharge[w][k] <= 0){
                int oh = sk-100;
                p->sock[w][k] = 0;
                p->sockCharge[w][k] = 0;
                msg_push("%s burned out! Weapon socket reopened.",g_ohms[oh].name);
                snd_play(SFX_DENY);
            }
        }
    }
}

/* ------------------------------------------------------------------ Local player & Inn / Hub actions */
void local_spawn_at(float x,float y){
    g_lp.x=x; g_lp.y=y;
    g_pl[g_mySlot].active=1;
    g_pl[g_mySlot].inWorld=!g_lp.inHub;
    g_pl[g_mySlot].charId=(u8)g_prof.charId;
    g_pl[g_mySlot].innMask=g_prof.innMask|1u;
    strncpy(g_pl[g_mySlot].name,g_prof.name,15);
    g_pl[g_mySlot].x=g_pl[g_mySlot].rx=x;
    g_pl[g_mySlot].y=g_pl[g_mySlot].ry=y;
    profile_stats(&g_prof,&g_st);
    g_pl[g_mySlot].maxhp=g_st.maxhp;
    if(g_pl[g_mySlot].hp<=0 || g_pl[g_mySlot].hp>g_st.maxhp) g_pl[g_mySlot].hp=g_st.maxhp;
    g_lp.sta=g_st.maxsta;
}

void local_rest_at_inn(int innIdx){
    innIdx = clampi(innIdx, 0, NUM_INNS-1);
    g_prof.innMask |= (1u<<innIdx);
    g_prof.lastInn = (u8)innIdx;
    g_pl[g_mySlot].innMask = g_prof.innMask;
    g_pl[g_mySlot].hp = g_st.maxhp;
    g_lp.sta = g_st.maxsta;
    g_lp.windedT = 0;
    if(innIdx < g_ntotems){
        g_spawnX = g_totems[innIdx].x*TILE + TILE/2;
        g_spawnY = (g_totems[innIdx].y+1)*TILE + TILE/2;
    }
    fx_add(FX_HEAL,g_lp.x,g_lp.y,0,28,0.45f,C3(120,255,200),g_mySlot);
    snd_play(SFX_LEVEL);
    profile_save(&g_prof);
    msg_push("Rested at %s (%s). Respawn point synced!",g_innNames[innIdx],g_innSub[innIdx]);
}

void local_enter_hub(int fromDeath){
    world_gen_hub(&g_hub,g_prof.charId);
    g_lp.inHub=1;
    g_lp.x=g_hub.spawnX*TILE+TILE/2;
    g_lp.y=g_hub.spawnY*TILE+TILE/2;
    g_pl[g_mySlot].inWorld=0;
    g_pl[g_mySlot].flags|=PF_INHUB;
    g_pl[g_mySlot].hp=g_st.maxhp;
    g_lp.sta=g_st.maxsta;
    g_lp.windedT=0;
    snd_play(SFX_TELE);
    if(fromDeath){
        g_lp.needPuzzle = 1;
        puzzle_open();
        msg_push("Fell in Co-op! Solve the Escape Sliding Block Puzzle in your Hub to rejoin the party!");
    } else {
        g_lp.needPuzzle = 0;
        msg_push("Sleeping at Inn -> Entered %s.",g_chars[g_prof.charId].hubName);
    }
}

void local_leave_hub(void){
    if(g_lp.needPuzzle){
        puzzle_open();
        msg_push("Solve the Escape Sliding Block Puzzle to unlock the Hatch and rejoin your party!");
        return;
    }
    g_lp.inHub=0;
    g_pl[g_mySlot].inWorld=1;
    g_pl[g_mySlot].flags&=~PF_INHUB;
    if(g_netMode != NET_OFF){
        NetEvent ev={0}; ev.type=EV_REJOIN;
        game_send_event(&ev);
        /* Local immediate placement near a living ally or synced Inn */
        float rx=(float)g_spawnX, ry=(float)g_spawnY;
        for(int o=0;o<MAX_PLAYERS;o++) if(o!=g_mySlot && g_pl[o].active && g_pl[o].inWorld && !(g_pl[o].flags&(PF_INHUB|PF_DOWNED))){
            rx=g_pl[o].x+12.0f; ry=g_pl[o].y; break;
        }
        local_spawn_at(rx,ry);
        msg_push("Rejoined the party on the Megacontinent!");
    } else {
        int inn = clampi(g_prof.lastInn,0,g_ntotems>0?g_ntotems-1:0);
        g_spawnX = g_totems[inn].x*TILE + TILE/2;
        g_spawnY = (g_totems[inn].y+1)*TILE + TILE/2;
        local_spawn_at((float)g_spawnX,(float)g_spawnY);
        msg_push("Awoke at %s (%s).",g_innNames[inn],g_innSub[inn]);
    }
    snd_play(SFX_TELE);
}

static float facing_ang(void){
    if(fabsf(g_lp.dx)>0.01f || fabsf(g_lp.dy)>0.01f) return atan2f(g_lp.dy,g_lp.dx);
    return g_lp.facing ? PI_F : 0.0f;
}

static void spend_stamina(float amt){
    g_lp.sta -= amt * g_st.staCost;
    g_lp.staDelay = 0.45f;
    if(g_lp.sta <= 0){
        g_lp.sta = 0;
        g_lp.windedT = 2.1f;
        snd_play(SFX_DENY);
        msg_push("WINDED! Stamina depleted - vulnerable!");
    }
    int wt=clampi(g_prof.weaponEq,0,NUM_WEAPON_TIERS-1);
    for(int k=0;k<MAX_SOCKETS;k++) if(g_prof.sock[wt][k]>=100) g_prof.sockCharge[wt][k]-=0.35f;
}

static void perform_basic_attack(void){
    const CharDef*cd=&g_chars[g_prof.charId];
    spend_stamina(cd->atkSta);
    g_lp.atkT = 0.18f;
    g_lp.atkCd = (g_prof.charId==1)?0.38f:((g_prof.charId==3)?0.22f:0.28f);
    g_lp.combo = (g_lp.comboT>0)? ((g_lp.combo+1)%3) : 0;
    g_lp.comboT = 0.75f;
    float mult = (g_lp.combo==2)? 1.35f : ((g_lp.combo==1)? 1.12f : 1.0f);
    float dmg = g_st.dmg * (1.0f + g_lp.buffDmg) * mult;
    u8 elem = g_st.elem;
    if(frand() < g_st.crit){ dmg*=1.65f; elem|=E_CRIT; }

    float ang = facing_ang();
    NetEvent ev={0}; ev.type=EV_ATTACK;
    if(cd->weaponKind==WK_STAFF){
        ev.b0=SH_PROJ; ev.b1=elem; ev.b2=1;
        ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=ang; ev.f[3]=175.0f; ev.f[4]=g_st.spell*(1.0f+g_lp.buffDmg)*mult;
        ev.i0=(i16)g_st.posture;
    } else if(cd->weaponKind==WK_SPEAR){
        ev.b0=SH_LINE; ev.b1=elem; ev.b2=0;
        ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=ang; ev.f[3]=cd->atkRange+6; ev.f[4]=dmg;
        ev.i0=(i16)g_st.posture;
    } else {
        ev.b0=(g_lp.combo==2 && cd->weaponKind==WK_MAUL)?SH_NOVA:SH_ARC;
        ev.b1=elem; ev.b2=(cd->weaponKind==WK_MAUL)?95:75;
        ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=ang; ev.f[3]=cd->atkRange; ev.f[4]=dmg;
        ev.i0=(i16)(g_st.posture * (cd->weaponKind==WK_MAUL?1.6f:1.0f));
    }
    Map*m = g_lp.inHub ? &g_hub : area_map(g_area);
    move_slide(m,&g_lp.x,&g_lp.y,cosf(ang)*5.0f,sinf(ang)*5.0f,6,gadget_mask(&g_prof));
    snd_play(SFX_SWING);
    game_send_event(&ev);
}

static void perform_ability(int slotIdx){
    int code = g_prof.equipAb[slotIdx];
    if(code<0){ snd_play(SFX_DENY); return; }
    int t = code/4, n = code%4;
    if(t<3||t>=6||!g_prof.skill[t][n]){ snd_play(SFX_DENY); return; }
    const SkillNode*sn=&g_trees[g_prof.charId][t].n[n];
    if(g_lp.atb < (float)sn->cost){
        snd_play(SFX_DENY);
        msg_push("Need %d ATB bar%s for %s!",sn->cost,sn->cost>1?"s":"",sn->name);
        return;
    }
    g_lp.atb -= (float)sn->cost;
    g_lp.castT = 0.28f;
    snd_play(SFX_CAST);
    float ang = facing_ang();
    float base = (g_prof.charId==2 ? g_st.spell : g_st.dmg) * (1.0f + g_lp.buffDmg);
    float dmg  = base * sn->power;
    u8 elem = sn->elem | g_st.elem;
    if(frand() < g_st.crit){ dmg*=1.5f; elem|=E_CRIT; }

    if(sn->shape==SH_BUFF){
        if(sn->stat==ST_DMG){ g_lp.buffDmg=sn->power; g_lp.buffDmgT=sn->range; }
        if(sn->stat==ST_DEF){ g_lp.buffDef=sn->power*40.0f; g_lp.buffDefT=sn->range; }
        if(sn->stat==ST_SPEED){ g_lp.buffSpeed=sn->power; g_lp.buffSpeedT=sn->range; }
        fx_add(FX_NOVA,g_lp.x,g_lp.y,0,28,0.35f,g_chars[g_prof.charId].pal[5],g_mySlot);
        msg_push("%s!",sn->name);
        return;
    }
    if(sn->shape==SH_HEAL){
        NetEvent ev={0}; ev.type=EV_HEAL;
        ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=sn->range; ev.f[3]=sn->power;
        game_send_event(&ev);
        return;
    }
    if(sn->shape==SH_DASH){
        Map*m = g_lp.inHub ? &g_hub : area_map(g_area);
        for(int s=0;s<10;s++) move_slide(m,&g_lp.x,&g_lp.y,cosf(ang)*(sn->range/10.0f),sinf(ang)*(sn->range/10.0f),6,gadget_mask(&g_prof));
    }
    NetEvent ev={0}; ev.type=EV_ATTACK;
    ev.b0=sn->shape; ev.b1=elem; ev.b2=sn->param;
    ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=ang; ev.f[3]=sn->range; ev.f[4]=dmg;
    ev.i0=(i16)(g_st.posture*1.8f);
    game_send_event(&ev);
}

static void use_potion(void){
    int p = g_lp.curPotion % NUM_POTIONS;
    if(g_prof.potions[p]<=0){ snd_play(SFX_DENY); msg_push("Out of %s!",g_potions[p].name); return; }
    PlayerEnt*me=&g_pl[g_mySlot];
    g_prof.potions[p]--;
    snd_play(SFX_PICKUP);
    if(p==PO_HEAL){
        me->hp = fminf(me->maxhp, me->hp + me->maxhp*0.45f);
        fx_add(FX_HEAL,g_lp.x,g_lp.y,0,22,0.35f,C3(255,100,130),g_mySlot);
    } else if(p==PO_STAMINA){
        g_lp.sta = g_st.maxsta; g_lp.windedT = 0; g_lp.staTonicT = 12.0f;
    } else if(p==PO_HASTE){
        g_lp.atb = fminf(3.0f, g_lp.atb + 1.0f);
    } else if(p==PO_FROSTSKIN){
        g_lp.buffDef = 28.0f; g_lp.buffDefT = 20.0f;
    } else if(p==PO_RAGE){
        g_lp.buffDmg = 0.40f; g_lp.buffDmgT = 20.0f;
    } else if(p==PO_PHOENIX){
        me->hp = me->maxhp; g_lp.sta = g_st.maxsta;
    }
    msg_push("Drank %s!",g_potions[p].name);
}

static void use_active_gadget(void){
    int g = (g_lp.curGadget==0)? G_BOLA : G_FIREPOT;
    if(!g_prof.gadgetOwned[g]){ snd_play(SFX_DENY); msg_push("Craft %s at the Hub Forge first!",g_gadgets[g].name); return; }
    if(g_lp.gadgetCd>0){ snd_play(SFX_DENY); return; }
    g_lp.gadgetCd = 2.4f;
    float ang = facing_ang();
    int lvl = g_prof.gadgetLvl[g];
    NetEvent ev={0}; ev.type=EV_ATTACK;
    ev.b0=SH_PROJ; ev.b1=(g==G_FIREPOT)?E_BURN:E_STAGGER; ev.b2=1;
    ev.f[0]=g_lp.x; ev.f[1]=g_lp.y; ev.f[2]=ang; ev.f[3]=150.0f;
    ev.f[4]=(g==G_FIREPOT)? (22.0f + lvl*12.0f) : (10.0f + lvl*8.0f);
    ev.i0=(g==G_BOLA)? 55 : 15;
    snd_play(SFX_SHOOT);
    game_send_event(&ev);
}

static void try_interact(Map*m){
    if(npc_interact()) return;
    int ptx=(int)(g_lp.x/TILE), pty=(int)(g_lp.y/TILE);
    for(int r=0;r<=1;r++){
        for(int dy=-r;dy<=r;dy++)for(int dx=-r;dx<=r;dx++){
            int tx=ptx+dx, ty=pty+dy;
            int t=map_get(m,tx,ty);
            if(g_lp.inHub){
                if(t>=T_HMONO && t<=T_HALTAR){ station_open(t); return; }
                if(t==T_HPORTAL){ local_leave_hub(); return; }
            } else {
                if(t==T_INN){
                    int innIdx = nearest_inn_at((float)(tx*TILE),(float)(ty*TILE));
                    local_rest_at_inn(innIdx);
                    station_open(T_INN);
                    return;
                }
                if(t==T_LAIR && g_area==AREA_OVER){
                    int best=0; int bd=999999;
                    for(int b=0;b<NUM_WORLD_BOSSES;b++){
                        int d=(g_lairs[b].x-tx)*(g_lairs[b].x-tx)+(g_lairs[b].y-ty)*(g_lairs[b].y-ty);
                        if(d<bd){ bd=d; best=b; }
                    }
                    snd_play(SFX_BOSS);
                    msg_push("Entering Lair of %s, %s!",g_bosses[best].name,g_bosses[best].title);
                    NetEvent ev={0}; ev.type=EV_AREA; ev.i0=(i16)(best+1);
                    game_send_event(&ev);
                    return;
                }
                if((t==T_DEXIT || t==T_DPORTAL) && g_area>=1){
                    snd_play(SFX_TELE);
                    NetEvent ev={0}; ev.type=EV_AREA; ev.i0=AREA_OVER;
                    game_send_event(&ev);
                    return;
                }
                if(t==T_CHEST){
                    int ci=-1;
                    for(int i=0;i<g_nchests;i++) if(g_chests[i].x==tx && g_chests[i].y==ty){ ci=i; break; }
                    map_set(m,tx,ty,T_CHEST_OPEN);
                    if(ci>=0) g_prof.chestsOpened[ci>>5]|=(1u<<(ci&31));
                    g_prof.hearts++;
                    int bio=map_biome(m,tx,ty);
                    int herb=R_FERNROOT+g_biomes[bio].herb, ore=R_AMBERITE+g_biomes[bio].ore;
                    g_prof.res[herb]+=3; g_prof.res[ore]+=3; g_prof.res[R_VITAE]+=2; g_prof.res[R_LUMEN]+=2;
                    g_prof.xp+=120; g_prof.xpTotal+=120;
                    snd_play(SFX_LEVEL);
                    msg_push("Ancient Chest! +1 Primal Heart (+18 Max HP), +120 XP & relics!");
                    profile_save(&g_prof);
                    return;
                }
                if(t>=T_HERB0 && t<=T_OHMITE){
                    node_deplete(tx,ty,35.0f);
                    snd_play(SFX_PICKUP);
                    if(t>=T_HERB0 && t<=T_HERB3){
                        int rId=R_FERNROOT+(t-T_HERB0); g_prof.res[rId]+=2;
                        msg_push("Harvested +2 %s",g_resName[rId]);
                    } else if(t>=T_ORE0 && t<=T_ORE3){
                        int rId=R_AMBERITE+(t-T_ORE0); g_prof.res[rId]+=2; g_prof.res[R_FLINT]+=1;
                        msg_push("Mined +2 %s, +1 Flint",g_resName[rId]);
                    } else if(t>=T_SPRING0 && t<=T_SPRING2){
                        int rId=R_VITAE+(t-T_SPRING0); g_prof.res[rId]+=2;
                        msg_push("Collected +2 %s fluid",g_resName[rId]);
                    } else if(t==T_OHMITE){
                        g_prof.ohmite += 3.0f;
                        msg_push("Mined +3 Ohmite (radioactive - craft Ohms before it decays!)");
                    }
                    return;
                }
            }
        }
    }
}

void client_handle_event(const NetEvent*e){
    if(e->type==HE_XP){
        g_prof.xp += e->i0; g_prof.xpTotal += e->i0;
        if(e->b1>0){
            if(e->b0==RES_OHMITE) g_prof.ohmite += 1.5f;
            else if(e->b0<R_COUNT) g_prof.res[e->b0] += e->b1;
        }
        if(e->b2<R_COUNT) g_prof.res[e->b2] += 1;
        else if(e->b2==RES_OHMITE) g_prof.ohmite += 1.0f;
    } else if(e->type==HE_BOSS){
        int b=e->b0%NUM_BOSSES;
        int first = !(g_prof.bossKills & (1u<<b));
        g_prof.bossKills |= (1u<<b);
        g_prof.xp += e->i0; g_prof.xpTotal += e->i0;
        g_prof.res[R_FANG] += first? 3 : 1;
        g_prof.res[R_VITAE]+=2; g_prof.res[R_LUMEN]+=2; g_prof.res[R_ICHOR]+=2;
        g_prof.ohmite += 4.0f;
        snd_play(SFX_LEVEL);
        if(b==HIVE_BOSS){
            msg_push("Vesperra falls! Step through the portal to return to the living.");
            profile_save(&g_prof);
            return;
        }
        int slain=0; for(int i=0;i<NUM_WORLD_BOSSES;i++) if((g_prof.bossKills|g_bossFlags)&(1u<<i)) slain++;
        msg_push("SLAIN: %s! (+%d XP, +Primal Fangs) [%d/17 World Bosses]",g_bosses[b].name,e->i0,slain);
        profile_save(&g_prof);
    } else if(e->type==HE_WIPE){
        msg_push("Slain! Your soul sinks into the Crepulin Hive. Slay the Matriarch to revive.");
    } else if(e->type==HE_DEATH_HUB){
        if(e->b0 == g_mySlot){
            local_enter_hub(1);
        }
    } else if(e->type==HE_PARTY_START){
        int inn = clampi(e->i0,0,NUM_INNS-1);
        g_partyLaunched = 1;
        g_lp.inHub = 0;
        g_lp.needPuzzle = 0;
        g_state = GS_PLAY;
        if(inn < g_ntotems){
            g_spawnX = g_totems[inn].x*TILE + TILE/2;
            g_spawnY = (g_totems[inn].y+1)*TILE + TILE/2;
        }
        local_spawn_at((float)g_spawnX,(float)g_spawnY);
        snd_play(SFX_TELE);
        msg_push("Party Readied! Disembarked at %s (%s)!",g_innNames[inn],g_innSub[inn]);
    }
}

/* ------------------------------------------------------------------ Per-frame Local Update */
void local_update(float dt){
    for(int i=0;i<MAX_MSG;i++) if(g_msgs[i].t>0) g_msgs[i].t-=dt;
    profile_tick(&g_prof,dt);
    profile_stats(&g_prof,&g_st);

    PlayerEnt*me=&g_pl[g_mySlot];
    me->active=1; me->charId=(u8)g_prof.charId;
    me->innMask=g_prof.innMask|1u;
    strncpy(me->name,g_prof.name,15);
    me->maxhp=g_st.maxhp;
    me->def=g_st.def + g_lp.buffDef;
    if(me->hp>me->maxhp) me->hp=me->maxhp;

    if((me->flags&PF_DOWNED) && g_prof.potions[PO_PHOENIX]>0){
        g_prof.potions[PO_PHOENIX]--;
        snd_play(SFX_LEVEL);
        msg_push("Phoenix Draught blazes! You rise from the ashes!");
        NetEvent ev={0}; ev.type=EV_PHOENIX;
        game_send_event(&ev);
    }

    if(g_lp.buffDmgT>0){ g_lp.buffDmgT-=dt; if(g_lp.buffDmgT<=0) g_lp.buffDmg=0; }
    if(g_lp.buffDefT>0){ g_lp.buffDefT-=dt; if(g_lp.buffDefT<=0) g_lp.buffDef=0; }
    if(g_lp.buffSpeedT>0){ g_lp.buffSpeedT-=dt; if(g_lp.buffSpeedT<=0) g_lp.buffSpeed=0; }
    if(g_lp.staTonicT>0) g_lp.staTonicT-=dt;
    if(g_lp.dodgeT>0)   g_lp.dodgeT-=dt;
    if(g_lp.dodgeCd>0)  g_lp.dodgeCd-=dt;
    if(g_lp.atkT>0)     g_lp.atkT-=dt;
    if(g_lp.atkCd>0)    g_lp.atkCd-=dt;
    if(g_lp.comboT>0)   g_lp.comboT-=dt;
    if(g_lp.gadgetCd>0) g_lp.gadgetCd-=dt;
    if(g_lp.castT>0)    g_lp.castT-=dt;
    if(g_lp.staDelay>0) g_lp.staDelay-=dt;

    if(g_lp.windedT>0){
        g_lp.windedT -= dt;
        g_lp.sta = fminf(g_st.maxsta, g_lp.sta + g_st.staRegen*0.75f*dt);
        if(g_lp.windedT<=0) g_lp.sta = fmaxf(g_lp.sta, g_st.maxsta*0.45f);
    } else if(g_lp.staDelay<=0 && g_lp.dodgeT<=0 && g_lp.atkT<=0){
        float rMul = (g_lp.staTonicT>0)? 1.6f : 1.0f;
        if(!g_lp.moving) rMul *= 1.25f;
        g_lp.sta = fminf(g_st.maxsta, g_lp.sta + g_st.staRegen*rMul*dt);
    }

    if(me->hitCount != g_lp.lastHitCount){
        u16 diff = (u16)(me->hitCount - g_lp.lastHitCount);
        g_lp.lastHitCount = me->hitCount;
        g_lp.atb = fminf(3.0f, g_lp.atb + diff * (0.14f + g_st.atbRate*0.4f));
    }
    int inCombat = 0;
    if(!g_lp.inHub){
        for(int i=0;i<MAX_EN;i++) if(g_en[i].active && g_en[i].state!=ES_DEAD){
            float dx=g_en[i].x-g_lp.x, dy=g_en[i].y-g_lp.y;
            if(dx*dx+dy*dy < 190*190){ inCombat=1; break; }
        }
    }
    float atbMult = inCombat ? 1.0f : 0.35f;
    if(g_lp.windedT>0) atbMult *= 0.35f;
    g_lp.atb = fminf(3.0f, g_lp.atb + g_st.atbRate * atbMult * dt);

    if(npc_update() || station_update()){
        g_inMenu=1; return;
    }
    g_inMenu=0;

    if(me->flags & PF_DOWNED) return;

    Map*m = g_lp.inHub ? &g_hub : area_map(g_area);
    int mask = gadget_mask(&g_prof);

    if(g_in.pressed[BTN_CYCLEP]){ g_lp.curPotion=(g_lp.curPotion+1)%NUM_POTIONS; snd_play(SFX_MENU); }
    if(g_in.pressed[BTN_CYCLEG]){ g_lp.curGadget=(g_lp.curGadget+1)%2; snd_play(SFX_MENU); }
    if(g_in.pressed[BTN_POTION]) use_potion();
    if(g_in.pressed[BTN_GADGET]) use_active_gadget();
    if(g_in.pressed[BTN_INTERACT]) try_interact(m);
    if(g_inMenu) return;

    float mx = (g_in.down[BTN_RIGHT]?1.0f:0.0f) - (g_in.down[BTN_LEFT]?1.0f:0.0f);
    float my = (g_in.down[BTN_DOWN]?1.0f:0.0f)  - (g_in.down[BTN_UP]?1.0f:0.0f);
    float mlen = sqrtf(mx*mx+my*my);
    if(mlen>0.01f){
        mx/=mlen; my/=mlen;
        g_lp.dx=mx; g_lp.dy=my;
        if(mx<-0.1f) g_lp.facing=1; else if(mx>0.1f) g_lp.facing=0;
        g_lp.moving=1; g_lp.animT+=dt*8.0f;
    } else g_lp.moving=0;

    if(g_in.pressed[BTN_DODGE] && g_lp.windedT<=0 && g_lp.dodgeCd<=0){
        spend_stamina(18.0f);
        g_lp.dodgeT = 0.24f;
        g_lp.dodgeCd = 0.42f;
        me->invuln = fmaxf(me->invuln, 0.26f);
        if(mlen<0.01f){ g_lp.dx = g_lp.facing?-1.0f:1.0f; g_lp.dy=0; }
        snd_play(SFX_DODGE);
        fx_add(FX_POOF,g_lp.x,g_lp.y,0,8,0.22f,COL_WHITE,g_mySlot);
    }

    if(g_in.pressed[BTN_ATTACK] && g_lp.windedT<=0 && g_lp.atkCd<=0 && g_lp.dodgeT<=0) perform_basic_attack();
    if(g_in.pressed[BTN_AB1] && g_lp.windedT<=0) perform_ability(0);
    if(g_in.pressed[BTN_AB2] && g_lp.windedT<=0) perform_ability(1);
    if(g_in.pressed[BTN_AB3] && g_lp.windedT<=0) perform_ability(2);

    int curTile = map_get(m,(int)(g_lp.x/TILE),(int)(g_lp.y/TILE));
    float tSpd = tile_speed(curTile);
    float spd  = g_st.speed * (1.0f + g_lp.buffSpeed) * tSpd;
    if(g_lp.windedT>0) spd *= 0.52f;
    if(g_lp.dodgeT>0){
        move_slide(m,&g_lp.x,&g_lp.y,g_lp.dx*spd*2.35f*dt,g_lp.dy*spd*2.35f*dt,6,mask);
    } else if(g_lp.moving){
        move_slide(m,&g_lp.x,&g_lp.y,mx*spd*dt,my*spd*dt,6,mask);
    }

    me->x=me->rx=g_lp.x; me->y=me->ry=g_lp.y;
    me->facing=(u8)g_lp.facing;
    if(g_lp.atkT>0 || g_lp.castT>0){
        me->anim = 3; /* Frame 3: Hydraulic cleave / pelagic cast pose */
    } else if(g_lp.moving){
        static const u8 walkSeq[4] = {1, 0, 2, 0};
        me->anim = walkSeq[((int)g_lp.animT)&3];
    } else {
        /* Subtle timid-inquisitor / companion idle weight & gaze shift */
        me->anim = (((int)(g_time*1.6f))%5 == 4) ? 2 : 0;
    }
    me->staPct=(u8)clampi((int)(g_lp.sta*100.0f/fmaxf(1.0f,g_st.maxsta)),0,100);
    me->atb=g_lp.atb;
    u8 fl = (me->flags & (PF_DOWNED|PF_READY));
    if(g_lp.inHub)    fl|=PF_INHUB;
    if(g_lp.dodgeT>0) fl|=PF_DODGE;
    if(g_lp.windedT>0)fl|=PF_WINDED;
    if(g_lp.atkT>0)   fl|=PF_ATTACK;
    if(g_lp.castT>0)  fl|=PF_CAST;
    if(curTile==T_CHASM) fl|=PF_GLIDE;
    me->flags=fl;
}

/* ------------------------------------------------------------------ Sanctum Hub, Inn & Sliding Block Escape Puzzle UIs */
#define T_PUZZLE 250
static int g_station = 0;
static int g_tab = 0, g_sel = 0, g_sub = 0;

/* 3x3 Hydraulic Escape Sliding Block Puzzle state (tiles 1..8, 0 = empty slot) */
static u8  g_puzGrid[9];
static int g_puzBlank = 8, g_puzMoves = 0;

static int puz_is_solved(void){
    for(int i=0;i<8;i++) if(g_puzGrid[i] != i+1) return 0;
    return g_puzGrid[8]==0;
}
static void puz_slide_dir(int dx,int dy){
    int bx = g_puzBlank % 3, by = g_puzBlank / 3;
    int tx = bx + dx, ty = by + dy;
    if(tx<0||tx>=3||ty<0||ty>=3) return;
    int target = ty*3 + tx;
    g_puzGrid[g_puzBlank] = g_puzGrid[target];
    g_puzGrid[target] = 0;
    g_puzBlank = target;
    g_puzMoves++;
}
void puzzle_open(void){
    /* Start from solved state and apply 14 valid random slides so it is 100% guaranteed solvable & snappy */
    for(int i=0;i<8;i++) g_puzGrid[i]=(u8)(i+1);
    g_puzGrid[8]=0; g_puzBlank=8;
    static const int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    int last=-1;
    for(int s=0;s<14;s++){
        int d = rand()&3;
        if((d^1)==last) d=(d+1)&3;
        int bx=g_puzBlank%3+dirs[d][0], by=g_puzBlank/3+dirs[d][1];
        if(bx>=0&&bx<3&&by>=0&&by<3){ puz_slide_dir(dirs[d][0],dirs[d][1]); last=d; }
    }
    if(puz_is_solved()) puz_slide_dir(-1,0);
    g_puzMoves=0;
    g_station=T_PUZZLE;
    snd_play(SFX_MENU);
}

void station_open(int tile){
    g_station=tile; g_tab=0; g_sel=0; g_sub=0;
    snd_play(SFX_MENU);
}

static void draw_recipe_cost(int x,int y,const Recipe*r,int ohmite){
    char buf[64];
    int cy=y;
    for(int i=0;i<4;i++) if(r->q[i]>0){
        int id=r->r[i]%R_COUNT;
        int have=g_prof.res[id];
        u32 col = (have>=r->q[i])? C3(150,240,150) : C3(255,100,100);
        gfx_draw_icon(0,id,x,cy-1);
        snprintf(buf,sizeof(buf),"%s %d/%d",g_resName[id],have,r->q[i]);
        gfx_text_sh(x+13,cy,buf,col);
        cy+=11;
    }
    if(ohmite>0){
        int have=(int)floorf(g_prof.ohmite);
        u32 col = (have>=ohmite)? C3(140,255,120) : C3(255,100,100);
        gfx_draw_icon(0,RES_OHMITE,x,cy-1);
        snprintf(buf,sizeof(buf),"Ohmite %d/%d",have,ohmite);
        gfx_text_sh(x+13,cy,buf,col);
    }
}

int station_update(void){
    if(!g_station) return 0;
    if(g_in.pressed[BTN_MENU] || (g_station!=T_PUZZLE && g_in.pressed[BTN_DODGE])){
        g_station=0; profile_save(&g_prof); snd_play(SFX_MENU); return 0;
    }
    int up=g_in.repeat[BTN_UP], dn=g_in.repeat[BTN_DOWN], lt=g_in.repeat[BTN_LEFT], rt=g_in.repeat[BTN_RIGHT];
    int act=g_in.pressed[BTN_ATTACK] || g_in.pressed[BTN_INTERACT];

    if(g_station==T_PUZZLE){
        /* Slide hydraulic block into the empty slot using arrow/WASD keys */
        if(g_in.pressed[BTN_UP])    { puz_slide_dir(0, 1); snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_DOWN])  { puz_slide_dir(0,-1); snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_LEFT])  { puz_slide_dir( 1,0); snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_RIGHT]) { puz_slide_dir(-1,0); snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_CYCLEP]){ puzzle_open(); } /* [R] reshuffle */
        if(puz_is_solved()){
            g_lp.needPuzzle = 0;
            g_station = 0;
            snd_play(SFX_LEVEL);
            msg_push("Hydraulic Escape Lock solved! Airlock opened - rejoining party!");
            local_leave_hub();
            return 0;
        }
        return 1;
    }

    if(g_station==T_INN){
        /* Inn Menu:
         * row 0 = Sleep at Inn -> Enter Personal Subaquatic Hub World (while sleeping, allocate XP / craft / socket)
         * row 1 = Rest & Sync Respawn Point at this Inn
         * rows 2..2+g_ntotems-1 = Fast-Travel to any Visited Inn
         */
        int total = 2 + g_ntotems;
        if(up) { g_sel=(g_sel+total-1)%total; snd_play(SFX_MENU); }
        if(dn) { g_sel=(g_sel+1)%total; snd_play(SFX_MENU); }
        if(act){
            if(g_sel==0){
                g_station=0; local_enter_hub(0); return 0;
            } else if(g_sel==1){
                int here = nearest_inn_at(g_lp.x,g_lp.y);
                local_rest_at_inn(here);
                g_station=0; return 0;
            } else {
                int ti=g_sel-2;
                u16 avail = g_prof.innMask | g_partyInnMask | 1u;
                if(avail & (1u<<ti)){
                    local_rest_at_inn(ti);
                    g_station=0; snd_play(SFX_TELE);
                    NetEvent ev={0}; ev.type=EV_TOTEM; ev.i0=(i16)ti;
                    game_send_event(&ev);
                    return 0;
                } else {
                    snd_play(SFX_DENY);
                    msg_push("You haven't discovered %s yet!",g_innNames[ti]);
                }
            }
        }
    } else if(g_station==T_HMONO){
        if(up){ g_sel=(g_sel+A_COUNT-1)%A_COUNT; snd_play(SFX_MENU); }
        if(dn){ g_sel=(g_sel+1)%A_COUNT; snd_play(SFX_MENU); }
        if(act){
            int cost=attr_cost(&g_prof,g_sel);
            if(g_prof.xp>=cost){
                g_prof.xp-=cost; g_prof.attr[g_sel]++;
                snd_play(SFX_LEVEL);
            } else snd_play(SFX_DENY);
        }
    } else if(g_station==T_HSKILL){
        if(lt){ g_tab=(g_tab+5)%6; snd_play(SFX_MENU); }
        if(rt){ g_tab=(g_tab+1)%6; snd_play(SFX_MENU); }
        if(up){ g_sel=(g_sel+3)%4; snd_play(SFX_MENU); }
        if(dn){ g_sel=(g_sel+1)%4; snd_play(SFX_MENU); }
        int code = g_tab*4 + g_sel;
        if(act){
            if(!g_prof.skill[g_tab][g_sel]){
                int prevOk = (g_sel==0) || g_prof.skill[g_tab][g_sel-1];
                int cost = g_skillCost[g_sel];
                if(prevOk && g_prof.xp>=cost){
                    g_prof.xp-=cost; g_prof.skill[g_tab][g_sel]=1;
                    snd_play(SFX_LEVEL);
                    if(g_tab>=3){
                        for(int k=0;k<3;k++) if(g_prof.equipAb[k]<0){ g_prof.equipAb[k]=(i8)code; break; }
                    }
                } else snd_play(SFX_DENY);
            } else if(g_tab>=3){
                g_prof.equipAb[0]=(i8)code; snd_play(SFX_CONFIRM);
            }
        }
        if(g_tab>=3 && g_prof.skill[g_tab][g_sel]){
            if(g_in.pressed[BTN_AB1]){ g_prof.equipAb[0]=(i8)code; snd_play(SFX_CONFIRM); }
            if(g_in.pressed[BTN_AB2]){ g_prof.equipAb[1]=(i8)code; snd_play(SFX_CONFIRM); }
            if(g_in.pressed[BTN_AB3]){ g_prof.equipAb[2]=(i8)code; snd_play(SFX_CONFIRM); }
        }
    } else if(g_station==T_HFORGE){
        if(lt){ g_tab=(g_tab+2)%3; g_sel=0; snd_play(SFX_MENU); }
        if(rt){ g_tab=(g_tab+1)%3; g_sel=0; snd_play(SFX_MENU); }
        int maxN = (g_tab==0)?NUM_WEAPON_TIERS:((g_tab==1)?NUM_ARMOURS:NUM_GADGETS);
        if(up){ g_sel=(g_sel+maxN-1)%maxN; snd_play(SFX_MENU); }
        if(dn){ g_sel=(g_sel+1)%maxN; snd_play(SFX_MENU); }
        if(act){
            if(g_tab==0){
                if(!g_prof.weaponOwned[g_sel]){
                    const Recipe*rc=&g_weapons[g_prof.charId][g_sel].cost;
                    if(recipe_can(&g_prof,rc,0)){
                        recipe_pay(&g_prof,rc,0);
                        g_prof.weaponOwned[g_sel]=1; g_prof.weaponLvl[g_sel]=1; g_prof.weaponEq=g_sel;
                        snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                } else if(g_prof.weaponEq!=g_sel){
                    g_prof.weaponEq=g_sel; snd_play(SFX_CONFIRM);
                } else if(g_prof.weaponLvl[g_sel]<5){
                    Recipe upg={{R_BONE,R_FLINT,R_OBSIDIAN,0},{(u8)(2*g_prof.weaponLvl[g_sel]),(u8)(2*g_prof.weaponLvl[g_sel]),(u8)(g_sel>1?2:0),0}};
                    if(recipe_can(&g_prof,&upg,0)){
                        recipe_pay(&g_prof,&upg,0); g_prof.weaponLvl[g_sel]++; snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                }
            } else if(g_tab==1){
                if(!g_prof.armourOwned[g_sel]){
                    const Recipe*rc=&g_armours[g_sel].cost;
                    if(recipe_can(&g_prof,rc,0)){
                        recipe_pay(&g_prof,rc,0);
                        g_prof.armourOwned[g_sel]=1; g_prof.armourLvl[g_sel]=1; g_prof.armourEq=g_sel;
                        snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                } else if(g_prof.armourEq!=g_sel){
                    g_prof.armourEq=g_sel; snd_play(SFX_CONFIRM);
                } else if(g_prof.armourLvl[g_sel]<5){
                    Recipe upg={{R_HIDE,R_BONE,0,0},{(u8)(3*g_prof.armourLvl[g_sel]),(u8)(2*g_prof.armourLvl[g_sel]),0,0}};
                    if(recipe_can(&g_prof,&upg,0)){
                        recipe_pay(&g_prof,&upg,0); g_prof.armourLvl[g_sel]++; snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                }
            } else {
                if(!g_prof.gadgetOwned[g_sel]){
                    const Recipe*rc=&g_gadgets[g_sel].cost;
                    if(recipe_can(&g_prof,rc,0)){
                        recipe_pay(&g_prof,rc,0);
                        g_prof.gadgetOwned[g_sel]=1; g_prof.gadgetLvl[g_sel]=1;
                        snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                } else if(g_gadgets[g_sel].upg && g_prof.gadgetLvl[g_sel]<5){
                    Recipe upg={{R_RESIN,R_FLINT,0,0},{(u8)(2*g_prof.gadgetLvl[g_sel]),(u8)(2*g_prof.gadgetLvl[g_sel]),0,0}};
                    if(recipe_can(&g_prof,&upg,0)){
                        recipe_pay(&g_prof,&upg,0); g_prof.gadgetLvl[g_sel]++; snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                }
            }
        }
    } else if(g_station==T_HCAUL){
        if(up){ g_sel=(g_sel+NUM_POTIONS-1)%NUM_POTIONS; snd_play(SFX_MENU); }
        if(dn){ g_sel=(g_sel+1)%NUM_POTIONS; snd_play(SFX_MENU); }
        if(act){
            const Recipe*rc=&g_potions[g_sel].cost;
            if(recipe_can(&g_prof,rc,0)){
                recipe_pay(&g_prof,rc,0); g_prof.potions[g_sel]++; snd_play(SFX_PICKUP);
            } else snd_play(SFX_DENY);
        }
    } else if(g_station==T_HJEWEL){
        if(up){ g_sel=(g_sel+NUM_PENDANTS-1)%NUM_PENDANTS; snd_play(SFX_MENU); }
        if(dn){ g_sel=(g_sel+1)%NUM_PENDANTS; snd_play(SFX_MENU); }
        if(act){
            if(!g_prof.pendOwned[g_sel]){
                const Recipe*rc=&g_pendants[g_sel].cost;
                if(recipe_can(&g_prof,rc,0)){
                    recipe_pay(&g_prof,rc,0); g_prof.pendOwned[g_sel]=1;
                    if(g_prof.pendEq[0]<0) g_prof.pendEq[0]=(i8)g_sel;
                    else if(g_prof.pendEq[1]<0) g_prof.pendEq[1]=(i8)g_sel;
                    snd_play(SFX_LEVEL);
                } else snd_play(SFX_DENY);
            } else {
                if(g_prof.pendEq[0]==g_sel) g_prof.pendEq[0]=-1;
                else if(g_prof.pendEq[1]==g_sel) g_prof.pendEq[1]=-1;
                else if(g_prof.pendEq[0]<0) g_prof.pendEq[0]=(i8)g_sel;
                else if(g_prof.pendEq[1]<0) g_prof.pendEq[1]=(i8)g_sel;
                else { g_prof.pendEq[0]=g_prof.pendEq[1]; g_prof.pendEq[1]=(i8)g_sel; }
                snd_play(SFX_CONFIRM);
            }
        }
    } else if(g_station==T_HALTAR){
        if(lt){ g_tab=(g_tab+2)%3; g_sel=0; snd_play(SFX_MENU); }
        if(rt){ g_tab=(g_tab+1)%3; g_sel=0; snd_play(SFX_MENU); }
        if(g_tab==0){
            if(up){ g_sel=(g_sel+NUM_SERUMS-1)%NUM_SERUMS; snd_play(SFX_MENU); }
            if(dn){ g_sel=(g_sel+1)%NUM_SERUMS; snd_play(SFX_MENU); }
            if(act){
                const Recipe*rc=&g_serums[g_sel].cost;
                if(recipe_can(&g_prof,rc,0)){
                    recipe_pay(&g_prof,rc,0); g_prof.serums[g_sel]++; snd_play(SFX_PICKUP);
                } else snd_play(SFX_DENY);
            }
        } else if(g_tab==1){
            if(up){ g_sel=(g_sel+NUM_OHMS-1)%NUM_OHMS; snd_play(SFX_MENU); }
            if(dn){ g_sel=(g_sel+1)%NUM_OHMS; snd_play(SFX_MENU); }
            if(act){
                const OhmDef*od=&g_ohms[g_sel];
                int slot=-1;
                for(int i=0;i<MAX_OHM_ITEMS;i++) if(g_prof.ohmInv[i].type>=NUM_OHMS){ slot=i; break; }
                if(slot>=0 && recipe_can(&g_prof,&od->cost,od->ohmite)){
                    recipe_pay(&g_prof,&od->cost,od->ohmite);
                    g_prof.ohmInv[slot].type=(u8)g_sel;
                    g_prof.ohmInv[slot].charge=100.0f;
                    snd_play(SFX_LEVEL);
                } else snd_play(SFX_DENY);
            }
        } else {
            int wt=clampi(g_prof.weaponEq,0,NUM_WEAPON_TIERS-1);
            int ns=weapon_sockets(&g_prof,wt);
            int totalChoices = NUM_SERUMS + MAX_OHM_ITEMS;
            if(up){ g_sel=(g_sel+ns-1)%ns; snd_play(SFX_MENU); }
            if(dn){ g_sel=(g_sel+1)%ns; snd_play(SFX_MENU); }
            if(g_in.pressed[BTN_AB1]){ g_sub=(g_sub+totalChoices-1)%totalChoices; snd_play(SFX_MENU); }
            if(g_in.pressed[BTN_AB2]){ g_sub=(g_sub+1)%totalChoices; snd_play(SFX_MENU); }
            if(act && g_prof.sock[wt][g_sel]==0){
                if(g_sub < NUM_SERUMS){
                    if(g_prof.serums[g_sub]>0){
                        g_prof.serums[g_sub]--;
                        g_prof.sock[wt][g_sel]=(i16)(1+g_sub);
                        g_prof.sockCharge[wt][g_sel]=100.0f;
                        snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                } else {
                    int oi = g_sub - NUM_SERUMS;
                    if(oi>=0 && oi<MAX_OHM_ITEMS && g_prof.ohmInv[oi].type<NUM_OHMS){
                        g_prof.sock[wt][g_sel]=(i16)(100+g_prof.ohmInv[oi].type);
                        g_prof.sockCharge[wt][g_sel]=g_prof.ohmInv[oi].charge;
                        g_prof.ohmInv[oi].type=255;
                        snd_play(SFX_LEVEL);
                    } else snd_play(SFX_DENY);
                }
            }
        }
    }
    return 1;
}

void station_render(void){
    if(!g_station) return;
    char buf[128];
    gfx_panel(22,14,SCR_W-44,SCR_H-28);

    if(g_station==T_PUZZLE){
        gfx_textc(SCR_W/2,20,"SUBAQUATIC ESCAPE SLIDING BLOCK PUZZLE",C3(120,245,255));
        gfx_textc(SCR_W/2,32,"Align Hydraulic Pressure Blocks 1 - 8 to unlock the Airlock & rejoin your party!",C3(210,225,240));
        int bx0 = SCR_W/2 - 54, by0 = 48, bsz = 36;
        gfx_frame(bx0-3,by0-3,bsz*3+6,bsz*3+6,C3(220,185,100));
        for(int j=0;j<3;j++)for(int i=0;i<3;i++){
            int idx = j*3 + i;
            int val = g_puzGrid[idx];
            int px = bx0 + i*bsz, py = by0 + j*bsz;
            if(val==0){
                gfx_rect(px+1,py+1,bsz-2,bsz-2,C3(10,14,22));
            } else {
                int rightPlace = (val == idx+1);
                u32 col = rightPlace ? C3(55,155,140) : C3(60,95,145);
                gfx_rect(px+2,py+2,bsz-4,bsz-4,col);
                gfx_frame(px+2,py+2,bsz-4,bsz-4,rightPlace?C3(140,255,220):C3(180,210,240));
                snprintf(buf,sizeof(buf),"%d",val);
                gfx_textc(px+bsz/2,py+bsz/2-3,buf,COL_WHITE);
            }
        }
        snprintf(buf,sizeof(buf),"Moves: %d",g_puzMoves);
        gfx_textc(SCR_W/2,162,buf,C3(255,230,120));
        gfx_textc(SCR_W/2,174,"[WASD / Arrows] Slide Block into Gap   [R] Reshuffle   [Esc] Visit Hub Stations First",C3(165,175,195));
        return;
    }

    if(g_station==T_INN){
        int here = nearest_inn_at(g_lp.x,g_lp.y);
        snprintf(buf,sizeof(buf),"%s  -  %s",g_innNames[here],g_innSub[here]);
        gfx_textc(SCR_W/2,20,buf,C3(255,230,120));
        int y=36;
        gfx_text_sh(34,y,g_sel==0?"> Sleep at Inn (Enter Subaquatic Hub World to Level/Craft/Socket)":"  Sleep at Inn (Enter Subaquatic Hub World to Level/Craft/Socket)",
            g_sel==0?C3(120,245,255):COL_WHITE);
        y+=12;
        gfx_text_sh(34,y,g_sel==1?"> Rest & Sync Respawn Point Here (Full HP & Stamina)":"  Rest & Sync Respawn Point Here (Full HP & Stamina)",
            g_sel==1?C3(140,255,160):COL_WHITE);
        y+=14;
        u16 avail = g_prof.innMask | g_partyInnMask | 1u;
        for(int i=0;i<g_ntotems;i++){
            int unlocked = (avail & (1u<<i))!=0;
            snprintf(buf,sizeof(buf),"%s Sail/Travel to %-22s (%s) %s",(g_sel==i+2)?">":" ",
                g_innNames[i],g_innSub[i],unlocked?(g_prof.lastInn==i?"[SYNCED]":"[VISITED]"):"[Unvisited]");
            u32 col = (g_sel==i+2)? C3(255,235,100) : (unlocked?C3(195,215,235):C3(110,110,125));
            gfx_text_sh(34,y,buf,col);
            y+=11;
        }
        gfx_textc(SCR_W/2,SCR_H-24,"[Up/Down] Select   [J/Enter] Confirm   [Esc/K] Close",C3(160,160,180));
        return;
    }

    snprintf(buf,sizeof(buf),"XP: %d   Ohmite: %.1f",g_prof.xp,g_prof.ohmite);
    gfx_text_sh(SCR_W-170,20,buf,C3(255,220,110));

    if(g_station==T_HMONO){
        gfx_text_sh(32,20,"ATTRIBUTE MONOLITH",C3(255,220,120));
        for(int a=0;a<A_COUNT;a++){
            int y=42+a*22;
            int cost=attr_cost(&g_prof,a);
            u32 col=(g_sel==a)?C3(255,235,110):COL_WHITE;
            snprintf(buf,sizeof(buf),"%s %-10s : %2d   (Cost: %d XP)",(g_sel==a)?">":" ",g_attrName[a],g_prof.attr[a],cost);
            gfx_text_sh(34,y,buf,col);
            gfx_text_sh(46,y+9,g_attrDesc[a],C3(165,175,195));
        }
        gfx_textc(SCR_W/2,SCR_H-24,"[Up/Down] Select   [J/E] Allocate XP   [Esc] Close",C3(160,160,180));
    } else if(g_station==T_HSKILL){
        const SkillTree*st=&g_trees[g_prof.charId][g_tab];
        snprintf(buf,sizeof(buf),"SKILL & ABILITY TOTEM - [%d/6] %s (%s)",g_tab+1,st->name,st->isAbility?"ACTIVE ABILITIES":"PASSIVE SKILLS");
        gfx_text_sh(32,20,buf,C3(120,255,220));
        for(int n=0;n<4;n++){
            int y=40+n*30;
            const SkillNode*sn=&st->n[n];
            int owned=g_prof.skill[g_tab][n];
            u32 col=(g_sel==n)?C3(255,235,110):(owned?C3(130,240,150):C3(170,170,185));
            snprintf(buf,sizeof(buf),"%s Tier %d: %-20s %s",(g_sel==n)?">":" ",n+1,sn->name,owned?"[UNLOCKED]":(n==0||g_prof.skill[g_tab][n-1]?"":"[Locked]"));
            gfx_text_sh(34,y,buf,col);
            if(!owned){
                snprintf(buf,sizeof(buf),"Cost: %d XP",g_skillCost[n]);
                gfx_text_sh(250,y,buf,g_prof.xp>=g_skillCost[n]?C3(255,220,100):C3(220,90,90));
            }
            if(st->isAbility){
                snprintf(buf,sizeof(buf),"ATB Cost: %d bar%s   Power: x%.1f",sn->cost,sn->cost>1?"s":"",sn->power);
                gfx_text_sh(46,y+10,buf,C3(160,200,240));
            } else {
                snprintf(buf,sizeof(buf),"Passive: +%g %s",sn->val<=1.0f?sn->val*100.0f:sn->val,g_statName[sn->stat]);
                gfx_text_sh(46,y+10,buf,C3(180,210,180));
            }
        }
        gfx_textc(SCR_W/2,SCR_H-24,"[Left/Right] Tree  [J] Unlock  [1/2/3] Bind Ability to Slot  [Esc] Close",C3(160,160,180));
    } else if(g_station==T_HFORGE){
        const char*tabs[3]={"HYDRAULIC WEAPONS","DIHYDROXYFERRIC ARMOUR","GADGETS"};
        snprintf(buf,sizeof(buf),"PRESSURE FORGE - [%s]",tabs[g_tab]);
        gfx_text_sh(32,20,buf,C3(255,160,70));
        int maxN=(g_tab==0)?NUM_WEAPON_TIERS:((g_tab==1)?NUM_ARMOURS:NUM_GADGETS);
        for(int i=0;i<maxN;i++){
            int y=40+i*24;
            u32 col=(g_sel==i)?C3(255,235,110):COL_WHITE;
            if(g_tab==0){
                const WeaponDef*w=&g_weapons[g_prof.charId][i];
                snprintf(buf,sizeof(buf),"%s %-22s Dmg %.0f %s Lv.%d %s",(g_sel==i)?">":" ",w->name,w->dmg,
                    g_prof.weaponOwned[i]?"Owned":"Craft",g_prof.weaponLvl[i],(g_prof.weaponEq==i)?"[EQUIP]":"");
                gfx_text_sh(34,y,buf,col);
            } else if(g_tab==1){
                const ArmourDef*a=&g_armours[i];
                snprintf(buf,sizeof(buf),"%s %-24s Def %.0f HP+%.0f Lv.%d %s",(g_sel==i)?">":" ",a->name,a->def,a->hp,
                    g_prof.armourLvl[i],(g_prof.armourEq==i)?"[EQUIP]":(g_prof.armourOwned[i]?"Owned":"Craft"));
                gfx_text_sh(34,y,buf,col);
            } else {
                const ItemDef*g=&g_gadgets[i];
                snprintf(buf,sizeof(buf),"%s %-20s %s Lv.%d",(g_sel==i)?">":" ",g->name,g_prof.gadgetOwned[i]?"[OWNED]":"[CRAFT]",g_prof.gadgetLvl[i]);
                gfx_text_sh(34,y,buf,col);
                gfx_text_sh(46,y+9,g->desc,C3(165,175,195));
            }
        }
        const Recipe*rc = (g_tab==0)?&g_weapons[g_prof.charId][g_sel].cost:((g_tab==1)?&g_armours[g_sel].cost:&g_gadgets[g_sel].cost);
        draw_recipe_cost(255,44,rc,0);
        gfx_textc(SCR_W/2,SCR_H-24,"[Left/Right] Category  [Up/Down] Item  [J] Craft/Equip/Upgrade  [Esc] Close",C3(160,160,180));
    } else if(g_station==T_HCAUL){
        gfx_text_sh(32,20,"ALCHEMY CAULDRON (Vitae Fluid + Herbs)",C3(240,90,120));
        for(int i=0;i<NUM_POTIONS;i++){
            int y=38+i*21;
            const ItemDef*p=&g_potions[i];
            snprintf(buf,sizeof(buf),"%s %-18s (Held: %d)",(g_sel==i)?">":" ",p->name,g_prof.potions[i]);
            gfx_text_sh(34,y,buf,(g_sel==i)?C3(255,235,110):COL_WHITE);
            gfx_text_sh(46,y+9,p->desc,C3(165,175,195));
        }
        draw_recipe_cost(250,46,&g_potions[g_sel].cost,0);
        gfx_textc(SCR_W/2,SCR_H-24,"[Up/Down] Select Potion   [J] Brew   [Esc] Close",C3(160,160,180));
    } else if(g_station==T_HJEWEL){
        gfx_text_sh(32,20,"JEWELER BENCH (Lumen Fluid + Ores)",C3(110,230,255));
        for(int i=0;i<NUM_PENDANTS;i++){
            int y=36+i*19;
            const ItemDef*p=&g_pendants[i];
            int eq=(g_prof.pendEq[0]==i||g_prof.pendEq[1]==i);
            snprintf(buf,sizeof(buf),"%s %-22s %s %s",(g_sel==i)?">":" ",p->name,g_prof.pendOwned[i]?"[Owned]":"[Craft]",eq?"[EQUIPPED]":"");
            gfx_text_sh(34,y,buf,(g_sel==i)?C3(255,235,110):(eq?C3(130,250,170):COL_WHITE));
            gfx_text_sh(46,y+8,p->desc,C3(165,175,195));
        }
        draw_recipe_cost(255,46,&g_pendants[g_sel].cost,0);
        gfx_textc(SCR_W/2,SCR_H-24,"[Up/Down] Select   [J] Craft / Toggle Equip (Max 2)   [Esc] Close",C3(160,160,180));
    } else if(g_station==T_HALTAR){
        const char*tabs[3]={"1:BREW SERUMS","2:FORGE OHMS","3:WEAPON SOCKETS"};
        snprintf(buf,sizeof(buf),"INFUSION ALTAR - [%s]",tabs[g_tab]);
        gfx_text_sh(32,20,buf,C3(190,120,255));
        if(g_tab==0){
            for(int i=0;i<NUM_SERUMS;i++){
                int y=36+i*19;
                snprintf(buf,sizeof(buf),"%s %-16s (Held: %d)",(g_sel==i)?">":" ",g_serums[i].name,g_prof.serums[i]);
                gfx_text_sh(34,y,buf,(g_sel==i)?C3(255,235,110):COL_WHITE);
                gfx_text_sh(46,y+8,g_serums[i].desc,C3(175,165,205));
            }
            draw_recipe_cost(250,46,&g_serums[g_sel].cost,0);
        } else if(g_tab==1){
            for(int i=0;i<NUM_OHMS;i++){
                int y=38+i*22;
                snprintf(buf,sizeof(buf),"%s %-16s (Ohmite: %d)",(g_sel==i)?">":" ",g_ohms[i].name,g_ohms[i].ohmite);
                gfx_text_sh(34,y,buf,(g_sel==i)?C3(150,255,120):COL_WHITE);
                gfx_text_sh(46,y+9,g_ohms[i].desc,C3(165,205,165));
            }
            draw_recipe_cost(250,46,&g_ohms[g_sel].cost,g_ohms[g_sel].ohmite);
        } else {
            int wt=clampi(g_prof.weaponEq,0,NUM_WEAPON_TIERS-1);
            int ns=weapon_sockets(&g_prof,wt);
            snprintf(buf,sizeof(buf),"Equipped Hydraulic Weapon: %s (%d Sockets)",g_weapons[g_prof.charId][wt].name,ns);
            gfx_text_sh(34,36,buf,C3(255,220,130));
            for(int k=0;k<ns;k++){
                int y=54+k*24;
                int sk=g_prof.sock[wt][k];
                char sdesc[64]="[EMPTY SOCKET - Ready]";
                if(sk>=1 && sk<=NUM_SERUMS) snprintf(sdesc,sizeof(sdesc),"PERMANENT: %s",g_serums[sk-1].name);
                else if(sk>=100 && sk<100+NUM_OHMS) snprintf(sdesc,sizeof(sdesc),"OHM: %s (%.0f%% charge left)",g_ohms[sk-100].name,g_prof.sockCharge[wt][k]);
                snprintf(buf,sizeof(buf),"%s Socket #%d : %s",(g_sel==k)?">":" ",k+1,sdesc);
                gfx_text_sh(36,y,buf,(g_sel==k)?C3(255,235,110):COL_WHITE);
            }
            if(g_sub<NUM_SERUMS){
                snprintf(buf,sizeof(buf),"Insert [1/2]: %s (Held: %d) - Permanent",g_serums[g_sub].name,g_prof.serums[g_sub]);
            } else {
                int oi=g_sub-NUM_SERUMS;
                if(g_prof.ohmInv[oi].type<NUM_OHMS)
                    snprintf(buf,sizeof(buf),"Insert [1/2]: %s (%.0f%%) - Degrades, reopens socket",g_ohms[g_prof.ohmInv[oi].type].name,g_prof.ohmInv[oi].charge);
                else
                    snprintf(buf,sizeof(buf),"Insert [1/2]: [Empty Ohm Bag Slot #%d]",oi+1);
            }
            gfx_text_sh(36,142,buf,C3(180,240,180));
        }
        gfx_textc(SCR_W/2,SCR_H-24,"[Left/Right] Tab  [Up/Down] Select  [1/2] Pick Serum/Ohm  [J] Infuse  [Esc] Close",C3(160,160,180));
    }
}

void hud_messages_render(void){
    int y=SCR_H-44;
    for(int i=0;i<MAX_MSG;i++) if(g_msgs[i].t>0){
        gfx_textc(SCR_W/2,y,g_msgs[i].text,C3(255,240,180));
        y-=10;
    }
}
