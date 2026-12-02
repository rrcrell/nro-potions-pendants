/* ui.c - world renderer, Cat's Quest ground telegraphs, Skautfold lighting, HUD,
 * 123,787,956 sq km World Map, Party Up Inn Selector Lobby, and Menus */
#include "pp.h"
#include "npc.h"

int   g_state = GS_TITLE, g_mode = 0;
float g_time  = 0.0f;

static int  g_titleSel = 0, g_charSel = 0, g_mapOpen = 0, g_pauseOpen = 0, g_pauseSel = 0;
static char g_ipBuf[32] = "";

extern void hud_messages_render(void);

static int base_ground_for(const Map*m,int tx,int ty){
    if(m==&g_hub)  return T_HFLOOR | (((tx+ty)&3)<<8);
    if(m==&g_lair) return T_DFLOOR | (((tx+ty)&3)<<8);
    int b=map_biome(m,tx,ty)%NUM_BIOMES;
    return g_biomes[b].base | (((tx*3+ty*5)&3)<<8);
}

void game_render(void){
    Map*m = g_lp.inHub ? &g_hub : area_map(g_area);
    /* Cat Quest x Secret of Mana camera: centred on the hero, ray-cast ground, billboarded world */
    int camx = (int)g_lp.x - SCR_W/2;
    int camy = (int)g_lp.y - (int)PJ_YP;
    view_begin(camx,camy);
    {
        u32 haze = g_lp.inHub ? C3(40,54,80) : (g_area>=1 ? C3(24,18,34) : C3(178,204,222));
        view_ground(m,base_ground_for,g_time,haze);
    }
    Light lights[48]; int nlights=0;
    lights[nlights++] = (Light){g_lp.x, g_lp.y, 110.0f, 0.55f, 0.45f, 0.32f};
    {
        int tx0,ty0,tx1,ty1; view_lights_range(&tx0,&ty0,&tx1,&ty1);
        for(int ty=ty0;ty<=ty1;ty++) for(int tx=tx0;tx<=tx1;tx++){
            if(nlights>=46) break;
            int t = map_get(m,tx,ty);
            float wx=tx*TILE+8.0f, wy=ty*TILE+8.0f;
            if(t==T_DTORCH || t==T_HFORGE) lights[nlights++]=(Light){wx,wy,68,0.85f,0.50f,0.18f};
            else if(t==T_OHMITE)           lights[nlights++]=(Light){wx,wy,52,0.20f,0.80f,0.25f};
            else if(t==T_INN)              lights[nlights++]=(Light){wx,wy,72,0.85f,0.70f,0.35f};
            else if(t==T_HPORTAL||t==T_DPORTAL) lights[nlights++]=(Light){wx,wy,64,0.25f,0.75f,0.75f};
        }
    }
    g_pjOn = 1;
    view_setpieces(m,g_time);

    if(!g_lp.inHub && m==&g_over) fauna_render(m,camx,camy,g_time);
    npc_render_world(m,camx,camy);

    /* Cat's Quest style crisp ground telegraphs */
    if(!g_lp.inHub){
        for(int i=0;i<MAX_TELE;i++){
            Tele*te=&g_tele[i]; if(!te->active) continue;
            float prog = clampf(1.0f - te->t / fmaxf(0.05f,te->total), 0.0f, 1.0f);
            u32 col = (te->owner==0)? C3(110,235,255) : C3(255,65,55);
            int sx=(int)te->x-camx, sy=(int)te->y-camy;
            if(te->shape==SH_LINE){
                gfx_quad_line_a((float)sx,(float)sy,te->ang,te->len,te->r*2.0f,col,65);
                gfx_quad_line_a((float)sx,(float)sy,te->ang,te->len*prog,te->r*2.0f,col,145);
            } else {
                gfx_circle_a(sx,sy,(int)te->r,col,55);
                gfx_circle_a(sx,sy,(int)(te->r*prog),col,135);
                gfx_ring(sx,sy,(int)te->r,C3(255,220,180),210);
            }
        }
    }

    /* Draw Enemies & Bosses */
    if(!g_lp.inHub){
        for(int i=0;i<MAX_EN;i++){
            Enemy*e=&g_en[i]; if(!e->active || e->state==ES_DEAD || e->hidden) continue;
            int sx=(int)e->rx-camx, sy=(int)e->ry-camy;
            if(sx<-220||sx>SCR_W+220||sy<-180||sy>SCR_H+60) continue;
            const Sprite*sp = e->boss ? &g_bossSpr[e->type%NUM_BOSSES] : &g_enemySpr[e->type%NUM_ENEMY_TYPES];
            gfx_ellipse_a(sx,sy+sp->h/2-2,sp->w/2-2,3,C3(0,0,0),110);
            int bob = (e->state==ES_CHASE)? (int)(sinf(g_time*10.0f+i)*1.5f) : 0;
            view_stand(sx,sy+sp->h/2);
            spr_draw(sp,sx-sp->w/2,sy-sp->h/2+bob,e->facing,1,e->flash>0,255);
            if(!e->boss && (e->hpPct<100 || e->staPct<100 || e->state==ES_STUN)){
                int bw=18, bx=sx-bw/2, by=sy-sp->h/2-7;
                gfx_bar(bx,by,bw,2,e->hpPct/100.0f,C3(230,60,60),C3(45,15,15));
                gfx_bar(bx,by+3,bw,2,e->staPct/100.0f,e->state==ES_STUN?C3(255,240,80):C3(240,190,60),C3(45,35,15));
                if(e->state==ES_STUN) gfx_textc(sx,by-8,"STAGGER!",C3(255,240,80));
            }
            view_stand_end();
        }
    }

    /* Draw Players */
    for(int s=0;s<MAX_PLAYERS;s++){
        PlayerEnt*p=&g_pl[s];
        if(!p->active) continue;
        if(g_lp.inHub && s!=g_mySlot) continue;
        if(!g_lp.inHub && (p->flags&PF_INHUB)) continue;
        int sx=(int)(s==g_mySlot?g_lp.x:p->rx)-camx;
        int sy=(int)(s==g_mySlot?g_lp.y:p->ry)-camy;
        gfx_ellipse_a(sx,sy+7,6,3,C3(0,0,0),120);
        if(p->flags & PF_GLIDE){
            gfx_ellipse_a(sx,sy-3,12,4,C3(140,235,255),200);
        }
        const Sprite*sp=&g_charSpr[p->charId%NUM_CHARS][p->anim%HERO_FRAMES];
        view_stand(sx,sy+8);
        int alpha = (p->flags&PF_DODGE)? 150 : 255;
        spr_draw(sp,sx-sp->w/2,sy-sp->h+8,p->facing,1,p->hurtT>0,alpha);
        if(p->flags & PF_DOWNED){
            gfx_textc(sx,sy-19,"DOWNED!",C3(255,80,80));
        } else if(p->flags & PF_WINDED){
            gfx_textc(sx,sy-19,"WINDED!",C3(255,180,60));
        } else if(s!=g_mySlot){
            gfx_textc(sx,sy-18,p->name,C3(180,235,255));
        }
        view_stand_end();
    }

    /* Projectiles */
    if(!g_lp.inHub){
        for(int i=0;i<MAX_PROJ;i++) if(g_proj[i].active){
            int sx=(int)g_proj[i].x-camx, sy=(int)g_proj[i].y-camy;
            u32 c = g_proj[i].owner==0 ? C3(130,245,255) : C3(255,110,50);
            gfx_ellipse_a(sx,sy+6,3,1,COL_BLACK,90);
            view_stand(sx,sy+6);
            gfx_circle_a(sx,sy,4,COL_WHITE,220);
            gfx_circle_a(sx,sy,3,c,255);
            view_stand_end();
        }
    }

    /* Visual FX */
    for(int i=0;i<MAX_FX;i++) if(g_fx[i].active){
        Fx*f=&g_fx[i];
        int sx=(int)f->x-camx, sy=(int)f->y-camy;
        float p=clampf(f->t/fmaxf(0.05f,f->total),0,1);
        int a=(int)(p*220);
        if(f->kind==FX_SLASH) gfx_arc_a(sx,sy,f->r*0.4f,f->r,f->ang-1.1f,f->ang+1.1f,f->col,a);
        else if(f->kind==FX_NOVA || f->kind==FX_BOOM){
            gfx_circle_a(sx,sy,(int)(f->r*(1.15f-p*0.4f)),f->col,a/2);
            gfx_ring(sx,sy,(int)(f->r*(1.05f-p*0.2f)),COL_WHITE,a);
        } else if(f->kind==FX_LINE){
            gfx_quad_line_a((float)sx,(float)sy,f->ang,f->r,8.0f,f->col,a);
        } else if(f->kind==FX_HEAL){
            gfx_ring(sx,sy,(int)(f->r*(1.0f-p*0.5f)),C3(120,255,160),a);
        } else {
            gfx_circle_a(sx,sy,(int)(f->r*p),f->col,a);
        }
    }

    g_pjOn = 0;
    /* Atmospheric lighting + vignette */
    if(g_lp.inHub){
        gfx_lighting(0.80f,0.84f,0.92f,lights,nlights,camx,camy);
        gfx_vignette(75);
    } else if(g_area>=1){
        gfx_lighting(0.56f,0.50f,0.62f,lights,nlights,camx,camy);
        gfx_vignette(120);
    } else {
        int b=map_biome(m,(int)(g_lp.x/TILE),(int)(g_lp.y/TILE))%NUM_BIOMES;
        float ar=0.90f, ag=0.91f, ab=0.90f;
        if(b==3||b==4){ ar=0.72f; ag=0.78f; ab=0.78f; }
        else if(b==6) { ar=0.86f; ag=0.68f; ab=0.64f; }
        gfx_lighting(ar,ag,ab,lights,nlights,camx,camy);
        gfx_vignette(80);
    }

    /* Floating damage numbers */
    g_pjOn = 1;
    for(int i=0;i<MAX_DN;i++) if(g_dn[i].active){
        char nb[16];
        if(g_dn[i].val>0) snprintf(nb,sizeof(nb),"%d",g_dn[i].val);
        else snprintf(nb,sizeof(nb),"BREAK!");
        gfx_textc((int)g_dn[i].x-camx,(int)g_dn[i].y-camy,nb,g_dn[i].col);
    }

    g_pjOn = 0;
    view_end();
    /* Context prompts above nearby interactive objects */
    int ptx=(int)(g_lp.x/TILE), pty=(int)(g_lp.y/TILE);
    for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
        int t=map_get(m,ptx+dx,pty+dy);
        const char*pr=NULL;
        char innPrompt[96];
        if(g_lp.inHub){
            if(t==T_HMONO)   pr="[E] Attribute Monolith";
            if(t==T_HSKILL)  pr="[E] Skill & Ability Totem";
            if(t==T_HFORGE)  pr="[E] Pressure Forge (Hydraulic Weapons / Fe(OH)2 Armour / Gadgets)";
            if(t==T_HCAUL)   pr="[E] Alchemy Cauldron (Potions)";
            if(t==T_HJEWEL)  pr="[E] Jeweler Bench (Pendants)";
            if(t==T_HALTAR)  pr="[E] Infusion Altar (Serums & Ohms)";
            if(t==T_HPORTAL) pr=g_lp.needPuzzle ? "[E] Solve Escape Sliding Block Puzzle to Rejoin Party!" : "[E] Wake Up / Return to Synced Inn";
        } else {
            if(t==T_INN){
                int idx=nearest_inn_at((float)((ptx+dx)*TILE),(float)((pty+dy)*TILE));
                snprintf(innPrompt,sizeof(innPrompt),"[E] %s - Rest (Sync Respawn) / Sleep (Enter Hub)",g_innNames[idx]);
                pr=innPrompt;
            }
            else if(t==T_LAIR) pr="[E] Enter Boss Lair";
            else if(t==T_DEXIT||t==T_DPORTAL) pr="[E] Return to Megacontinent";
            else if(t==T_CHEST) pr="[E] Open Ancient Chest";
            else if(t>=T_HERB0 && t<=T_OHMITE) pr="[E] Harvest Resource";
        }
        if(pr){ gfx_textc(SCR_W/2,SCR_H-56,pr,C3(255,240,130)); break; }
    }
}

static void render_world_map_modal(void){
    gfx_panel(14,10,SCR_W-28,SCR_H-20);
    gfx_text_sh(24,15,"TROPICAL MEGACONTINENT: 123,787,956 sq km (17 Bosses | 9 Inns)",C3(255,225,120));
    int mx=24, my=28;
    gfx_frame(mx-1,my-1,170,170,C3(200,170,100));
    for(int y=0;y<g_over.h;y++)for(int x=0;x<g_over.w;x++){
        int t=g_over.t[y*g_over.w+x];
        gfx_pset(mx+x,my+y,g_tileMapColor[t]);
    }
    /* Inn markers (cyan/gold) */
    u16 vis = g_prof.innMask | g_partyInnMask | 1u;
    for(int i=0;i<g_ntotems;i++){
        u32 ic = (vis&(1u<<i)) ? C3(110,245,255) : C3(130,130,150);
        gfx_rect(mx+g_totems[i].x-1,my+g_totems[i].y-1,3,3,ic);
    }
    /* Boss lair markers */
    u32 slainMask = g_prof.bossKills | g_bossFlags;
    for(int b=0;b<NUM_WORLD_BOSSES;b++){
        u32 col = (slainMask&(1u<<b))? C3(90,230,110) : C3(255,50,50);
        gfx_rect(mx+g_lairs[b].x-1,my+g_lairs[b].y-1,3,3,col);
    }
    /* Player marker */
    if(((int)(g_time*4))&1){
        int px=clampi((int)(g_lp.x/TILE),0,g_over.w-1), py=clampi((int)(g_lp.y/TILE),0,g_over.h-1);
        gfx_rect(mx+px-2,my+py-2,5,5,COL_WHITE);
    }
    /* Right column: 17 World Bosses checklist */
    char buf[96];
    int slain=0;
    for(int b=0;b<NUM_WORLD_BOSSES;b++){
        int dead = (slainMask&(1u<<b))!=0;
        if(dead) slain++;
        snprintf(buf,sizeof(buf),"%s %2d. %-16s",dead?"[X]":"[ ]",b+1,g_bosses[b].name);
        gfx_text_sh(202,28+b*9,buf,dead?C3(120,240,140):C3(220,190,190));
    }
    snprintf(buf,sizeof(buf),"Bosses:%d/17  Synced:%s",slain,g_innNames[g_prof.lastInn%NUM_INNS]);
    gfx_text_sh(202,184,buf,C3(255,220,100));
    gfx_text_sh(202,193,"Scale: 123,787,956 sq km  [M/Esc] Close",C3(160,185,205));
}

void hud_render(void){
    char buf[96];
    PlayerEnt*me=&g_pl[g_mySlot];

    /* Top-left: GBA Portrait + Hero card, HP, Stamina Tension bar, 3-bar ATB meter */
    gfx_panel(4,4,186,44);
    spr_draw(&g_charPortrait[g_prof.charId%NUM_CHARS],8,10,0,1,0,255);
    snprintf(buf,sizeof(buf),"%s Lv.%d",g_chars[g_prof.charId].name,profile_level(&g_prof));
    gfx_text_sh(44,7,buf,C3(255,230,130));
    snprintf(buf,sizeof(buf),"XP:%d",g_prof.xp);
    gfx_text_sh(126,7,buf,C3(190,220,255));

    gfx_text_sh(44,17,"HP",C3(255,110,110));
    gfx_bar(60,18,90,5,me->hp/fmaxf(1.0f,me->maxhp),C3(225,55,65),C3(45,15,20));
    snprintf(buf,sizeof(buf),"%d",(int)(me->hp+0.5f));
    gfx_text_sh(154,17,buf,COL_WHITE);

    gfx_text_sh(44,26,"ST",C3(120,240,120));
    u32 stCol = (g_lp.windedT>0)? C3(255,90,40) : (g_lp.sta<g_st.maxsta*0.25f ? C3(255,190,60) : C3(80,220,100));
    gfx_bar(60,27,90,5,g_lp.sta/fmaxf(1.0f,g_st.maxsta),stCol,C3(18,40,22));
    if(g_lp.windedT>0) gfx_text_sh(154,26,"WIND",C3(255,100,60));

    gfx_text_sh(44,36,"ATB",C3(110,225,255));
    for(int k=0;k<3;k++){
        float seg = clampf(g_lp.atb - k, 0.0f, 1.0f);
        u32 ac = (seg>=1.0f)? C3(90,235,255) : C3(45,140,190);
        gfx_bar(66+k*30,37,27,5,seg,ac,C3(15,28,45));
    }

    /* Top-right: Region name, Synced Inn, World Boss counter, Ohmite charge */
    Map*m = g_lp.inHub ? &g_hub : area_map(g_area);
    gfx_panel(SCR_W-156,4,152,34);
    gfx_text_sh(SCR_W-151,7,region_name_at(m,g_lp.x,g_lp.y),C3(255,230,150));
    int slain=0; u32 mask=g_prof.bossKills|g_bossFlags;
    for(int i=0;i<NUM_WORLD_BOSSES;i++) if(mask&(1u<<i)) slain++;
    snprintf(buf,sizeof(buf),"Boss:%d/17 Ohm:%.1f",slain,g_prof.ohmite);
    gfx_text_sh(SCR_W-151,17,buf,C3(160,245,160));
    snprintf(buf,sizeof(buf),"Inn:%.18s",g_innNames[g_prof.lastInn%NUM_INNS]);
    gfx_text_sh(SCR_W-151,27,buf,C3(140,220,255));

    /* Co-op remote party bars on left side */
    int py=52;
    for(int s=0;s<MAX_PLAYERS;s++) if(s!=g_mySlot && g_pl[s].active){
        gfx_panel(4,py,102,20);
        snprintf(buf,sizeof(buf),"%s (%s)%s",g_pl[s].name,g_chars[g_pl[s].charId%NUM_CHARS].name,
            (g_pl[s].flags&PF_INHUB)?" [HUB]":"");
        gfx_text_sh(8,py+3,buf,C3(180,235,255));
        gfx_bar(8,py+12,92,4,g_pl[s].hp/fmaxf(1.0f,g_pl[s].maxhp),C3(100,230,130),C3(25,45,30));
        py+=22;
    }

    /* Active Boss Health & Stamina/Posture Bar at top center */
    if(!g_lp.inHub && g_area>=1 && g_area<=NUM_BOSSES && g_en[0].active && g_en[0].state!=ES_DEAD){
        const BossDef*bd=&g_bosses[(g_area-1)%NUM_BOSSES];
        gfx_panel(SCR_W/2-82,4,164,26);
        snprintf(buf,sizeof(buf),"%s, %s",bd->name,bd->title);
        gfx_textc(SCR_W/2,7,buf,C3(255,210,120));
        gfx_bar(SCR_W/2-74,17,148,5,g_en[0].hpPct/100.0f,C3(230,45,55),C3(45,12,16));
        gfx_bar(SCR_W/2-74,24,148,3,g_en[0].staPct/100.0f,g_en[0].state==ES_STUN?C3(255,245,90):C3(240,190,70),C3(40,30,12));
    }

    /* Bottom Action Bar */
    gfx_panel(4,SCR_H-22,SCR_W-8,18);
    for(int k=0;k<3;k++){
        int code=g_prof.equipAb[k];
        const char*an="Empty"; int cost=0;
        if(code>=0){
            int t=code/4, n=code%4;
            an=g_trees[g_prof.charId][t].n[n].name;
            cost=g_trees[g_prof.charId][t].n[n].cost;
        }
        u32 col = (cost>0 && g_lp.atb>=cost)? C3(120,245,255) : C3(150,160,175);
        snprintf(buf,sizeof(buf),"[%d]%.10s(%d)",k+1,an,cost);
        gfx_text_sh(8+k*82,SCR_H-17,buf,col);
    }
    int pot=g_lp.curPotion%NUM_POTIONS;
    snprintf(buf,sizeof(buf),"[Q]%.8s:%d",g_potions[pot].name,g_prof.potions[pot]);
    gfx_text_sh(254,SCR_H-17,buf,C3(255,150,170));
    int gad=(g_lp.curGadget==0)?G_BOLA:G_FIREPOT;
    snprintf(buf,sizeof(buf),"[F]%.6s",g_gadgets[gad].name);
    gfx_text_sh(328,SCR_H-17,buf,g_prof.gadgetOwned[gad]?C3(240,210,120):C3(120,120,130));

    hud_messages_render();
    station_render();
    npc_render_dialogue();
    if(g_mapOpen) render_world_map_modal();

    if(g_pauseOpen){
        gfx_panel(SCR_W/2-96,SCR_H/2-52,192,104);
        gfx_textc(SCR_W/2,SCR_H/2-44,"PAUSED",C3(255,230,120));
        const char*opts[4]={
            "Resume Game",
            g_lp.inHub ? (g_lp.needPuzzle ? "Open Escape Sliding Block Puzzle" : "Wake Up at Synced Inn") : "Sleep -> Enter Subaquatic Hub",
            "Save Character Profile",
            "Save & Return to Title"
        };
        for(int i=0;i<4;i++){
            gfx_textc(SCR_W/2,SCR_H/2-24+i*16,opts[i],(g_pauseSel==i)?C3(255,240,100):COL_WHITE);
        }
    }
}

void ui_update(float dt){
    g_time += dt;
    nodes_update(dt);

    if(g_state==GS_TITLE){
        snd_music(0);
        if(g_in.repeat[BTN_UP])   { g_titleSel=(g_titleSel+3)%4; snd_play(SFX_MENU); }
        if(g_in.repeat[BTN_DOWN]) { g_titleSel=(g_titleSel+1)%4; snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_ATTACK] || g_in.pressed[BTN_INTERACT]){
            snd_play(SFX_CONFIRM);
            if(g_titleSel==3){ g_quit=1; return; }
            g_mode = g_titleSel; /* 0 Solo, 1 Host Co-op, 2 Join Co-op */
            g_state = GS_CHARSEL;
        }
    } else if(g_state==GS_CHARSEL){
        if(g_in.repeat[BTN_LEFT])  { g_charSel=(g_charSel+NUM_CHARS-1)%NUM_CHARS; snd_play(SFX_MENU); }
        if(g_in.repeat[BTN_RIGHT]) { g_charSel=(g_charSel+1)%NUM_CHARS; snd_play(SFX_MENU); }
        if(g_in.pressed[BTN_MENU]) { g_state=GS_TITLE; snd_play(SFX_MENU); return; }
        if(g_in.pressed[BTN_CYCLEG]){
            profile_new(&g_prof,g_charSel); npc_reset(g_charSel); profile_save(&g_prof); snd_play(SFX_LEVEL);
        }
        if(g_in.pressed[BTN_ATTACK] || g_in.pressed[BTN_INTERACT]){
            if(!profile_load(&g_prof,g_charSel)){
                profile_new(&g_prof,g_charSel); npc_reset(g_charSel); profile_save(&g_prof);
            } else npc_load(g_charSel);
            profile_stats(&g_prof,&g_st);
            snd_play(SFX_CONFIRM);
            if(g_mode==2){
                while(plat_pop_char()!=0){}
                g_state=GS_JOINIP;
            } else if(g_mode==1){
                /* Online Co-op Host: enter Party Up Lobby where players select any Inn visited by any party member & Ready Up */
                net_host_start();
                sim_reset_world();
                g_lp.ready = 0;
                g_pl[0].active = 1; g_pl[0].charId = (u8)g_prof.charId;
                g_pl[0].innMask = g_prof.innMask | 1u;
                strncpy(g_pl[0].name, g_prof.name, 15);
                g_state = GS_PARTYUP;
            } else {
                /* Solo Play: Player spawns at their synced Inn (starting at Sand and Sail Inn, Sandbanks Harbour) */
                net_shutdown();
                sim_reset_world();
                g_lp.inHub = 0;
                g_lp.needPuzzle = 0;
                int inn = clampi(g_prof.lastInn, 0, NUM_INNS-1);
                sim_spawn_at_inn(inn);
                msg_push("Arrived at %s, %s! [E] at Inn to Rest or Sleep (Hub).",g_innNames[inn],g_innSub[inn]);
                g_state = GS_PLAY;
            }
        }
    } else if(g_state==GS_JOINIP){
        int ch;
        while((ch=plat_pop_char())!=0){
            size_t len=strlen(g_ipBuf);
            if(ch==8 && len>0) g_ipBuf[len-1]=0;
            else if((ch==13||ch==10) && len>0){
                net_client_start(g_ipBuf);
                sim_reset_world();
                g_lp.ready = 0;
                g_state = GS_PARTYUP;
                return;
            } else if(ch>=32 && ch<127 && len<28){
                g_ipBuf[len]=(char)ch; g_ipBuf[len+1]=0;
            }
        }
        if(g_in.pressed[BTN_MENU]){ g_state=GS_CHARSEL; snd_play(SFX_MENU); }
    } else if(g_state==GS_PARTYUP){
        /* Party Up Lobby:
         * - Select any Inn visited by ANY party member (g_partyInnMask)
         * - Toggle Ready status; once the full party is Ready, everyone spawns at the chosen Inn! */
        if(g_in.pressed[BTN_MENU]){
            net_shutdown(); g_state=GS_TITLE; snd_play(SFX_MENU); return;
        }
        if(g_in.repeat[BTN_UP] || g_in.repeat[BTN_DOWN]){
            int dir = g_in.repeat[BTN_DOWN] ? 1 : -1;
            int cur = g_partyInnSel;
            for(int k=1;k<=NUM_INNS;k++){
                int cand = (cur + dir*k + NUM_INNS*2) % NUM_INNS;
                if(g_partyInnMask & (1u<<cand)){
                    NetEvent ev={0}; ev.type=EV_PARTY_INN; ev.i0=(i16)cand;
                    game_send_event(&ev);
                    snd_play(SFX_MENU);
                    break;
                }
            }
        }
        if(g_in.pressed[BTN_ATTACK] || g_in.pressed[BTN_INTERACT]){
            g_lp.ready = !g_lp.ready;
            if(g_lp.ready) g_pl[g_mySlot].flags |= PF_READY;
            else           g_pl[g_mySlot].flags &= ~PF_READY;
            snd_play(SFX_CONFIRM);
            NetEvent ev={0}; ev.type=EV_READY; ev.b0=(u8)g_lp.ready; ev.i0=(i16)(g_prof.innMask|1u);
            game_send_event(&ev);
        }
        sim_update(dt);
        net_update(dt);
        if(g_partyLaunched){
            g_lp.inHub = 0;
            g_lp.needPuzzle = 0;
            sim_spawn_at_inn(g_partyInnSel);
            g_state = GS_PLAY;
        }
    } else if(g_state==GS_PLAY){
        int mood = g_lp.inHub ? 0 : (g_area>=1 ? 3 : g_biomes[map_biome(&g_over,(int)(g_lp.x/TILE),(int)(g_lp.y/TILE))%NUM_BIOMES].mood);
        snd_music(mood);

        if(g_pauseOpen){
            if(g_in.repeat[BTN_UP])  { g_pauseSel=(g_pauseSel+3)%4; snd_play(SFX_MENU); }
            if(g_in.repeat[BTN_DOWN]){ g_pauseSel=(g_pauseSel+1)%4; snd_play(SFX_MENU); }
            if(g_in.pressed[BTN_MENU]){ g_pauseOpen=0; snd_play(SFX_MENU); return; }
            if(g_in.pressed[BTN_ATTACK] || g_in.pressed[BTN_INTERACT]){
                if(g_pauseSel==0) g_pauseOpen=0;
                else if(g_pauseSel==1){
                    g_pauseOpen=0;
                    if(g_lp.inHub) local_leave_hub(); else local_enter_hub(0);
                } else if(g_pauseSel==2){
                    profile_save(&g_prof); msg_push("Profile saved."); g_pauseOpen=0;
                } else if(g_pauseSel==3){
                    profile_save(&g_prof); net_shutdown(); g_pauseOpen=0; g_state=GS_TITLE; return;
                }
            }
            return;
        }
        if(!g_inMenu && g_in.pressed[BTN_MAP]){ g_mapOpen=!g_mapOpen; snd_play(SFX_MENU); }
        if(!g_inMenu && g_in.pressed[BTN_MENU]){
            if(g_mapOpen) g_mapOpen=0;
            else { g_pauseOpen=1; g_pauseSel=0; }
            snd_play(SFX_MENU);
            return;
        }
        if(!g_mapOpen) local_update(dt);
        sim_update(dt);
        net_update(dt);
    }
}

void ui_render(void){
    if(g_state==GS_TITLE){
        gfx_clear(C3(14,22,34));
        for(int x=0;x<SCR_W;x++){
            int h1 = 118 + (int)(sinf(x*0.02f+g_time*0.3f)*12 + cosf(x*0.05f)*5);
            gfx_line(x,h1,x,SCR_H,C3(24,52,48));
            int h2 = 148 + (int)(sinf(x*0.035f-g_time*0.5f)*6);
            gfx_line(x,h2,x,SCR_H,C3(28,84,96));
        }
        gfx_vignette(105);
        gfx_panel(SCR_W/2-155,14,310,60);
        gfx_textc(SCR_W/2,20,"P O T I O N S   &   P E N D A N T S",C3(255,225,110));
        gfx_textc(SCR_W/2,33,"Subaquatic Hydraulic Envoys at Sandbanks Harbour",C3(130,240,255));
        gfx_textc(SCR_W/2,44,"123,787,956 sq km Tropical Megacontinent  |  17 World Bosses",C3(175,230,190));
        gfx_textc(SCR_W/2,55,"Pressured Hydraulic Weaponry & Dihydroxyferric Alloy Armour",C3(205,195,225));

        for(int c=0;c<NUM_CHARS;c++){
            spr_draw(&g_charSpr[c][((int)(g_time*4))%HERO_FRAMES],SCR_W/2-82+c*46,74,0,2,0,255);
        }

        gfx_panel(SCR_W/2-105,122,210,68);
        const char*opts[4]={
            "Solo Campaign (Spawn at Sand & Sail Inn)",
            "Party Up: Host Online Co-op Room",
            "Party Up: Join Online Co-op (Up to 4P)",
            "Quit to Desktop"
        };
        for(int i=0;i<4;i++){
            u32 c=(g_titleSel==i)?C3(255,235,100):COL_WHITE;
            gfx_textc(SCR_W/2,129+i*14,opts[i],c);
        }
        gfx_textc(SCR_W/2,SCR_H-14,"KB:WASD+J/K/123/Q/E | Gamepad:Stick/DPad A:Atk B:Dodge X/Y/RB:ATB LB:Pot LT:Use",C3(150,160,180));
    } else if(g_state==GS_CHARSEL){
        gfx_clear(C3(14,22,34));
        gfx_vignette(100);
        gfx_textc(SCR_W/2,12,"SELECT SUBAQUATIC CHAMPION & BATHYSCAPHE HUB",C3(255,225,110));
        for(int c=0;c<NUM_CHARS;c++){
            int x = 14 + c*90;
            gfx_panel(x,28,84,154);
            if(c==g_charSel) gfx_frame(x-1,27,86,156,C3(255,235,100));
            const CharDef*cd=&g_chars[c];
            gfx_textc(x+42,34,cd->name,C3(255,225,120));
            gfx_textc(x+42,44,cd->title,C3(140,225,245));
            /* GBA 32x32 Bust Portrait + Animated 24x24 SALD Sprite side-by-side */
            spr_draw(&g_charPortrait[c],x+8,56,0,1,0,255);
            spr_draw(&g_charSpr[c][((int)(g_time*4))%HERO_FRAMES],x+48,60,0,1,0,255);

            Profile tmp; int hasSave = profile_load(&tmp,c);
            if(!hasSave) profile_new(&tmp,c);
            char sb[48];
            snprintf(sb,sizeof(sb),"%s Lv.%d",hasSave?"Saved":"New",profile_level(&tmp));
            gfx_textc(x+42,96,sb,hasSave?C3(130,245,150):C3(200,200,210));
            int bs=0; for(int i=0;i<NUM_WORLD_BOSSES;i++) if(tmp.bossKills&(1u<<i)) bs++;
            snprintf(sb,sizeof(sb),"Bosses: %d/17",bs);
            gfx_textc(x+42,107,sb,C3(240,190,120));

            for(int a=0;a<A_COUNT;a++){
                snprintf(sb,sizeof(sb),"%.3s:%2d",g_attrName[a],tmp.attr[a]);
                gfx_text_sh(x+8+(a&1)*40,120+(a/2)*10,sb,C3(200,210,230));
            }
            gfx_text_wrap(x+5,152,74,cd->hubName,C3(180,170,220));
        }
        gfx_textc(SCR_W/2,SCR_H-24,g_chars[g_charSel].desc,C3(230,225,200));
        gfx_textc(SCR_W/2,SCR_H-12,"[Left/Right] Choose   [J/Enter] Embark   [G] Reset Save   [Esc] Back",C3(150,160,180));
    } else if(g_state==GS_JOINIP){
        gfx_clear(C3(14,22,34));
        gfx_panel(SCR_W/2-115,SCR_H/2-40,230,80);
        gfx_textc(SCR_W/2,SCR_H/2-30,"JOIN ONLINE CO-OP PARTY",C3(120,240,255));
        gfx_textc(SCR_W/2,SCR_H/2-12,"Type the Host's Room Code:",COL_WHITE);
        char ib[48]; snprintf(ib,sizeof(ib),"%s_",g_ipBuf);
        gfx_textc(SCR_W/2,SCR_H/2+4,ib,C3(255,235,100));
        gfx_textc(SCR_W/2,SCR_H/2+24,"[Enter] Join  [Bksp] Edit  [Esc] Back",C3(160,160,180));
    } else if(g_state==GS_PARTYUP){
        char buf[128];
        gfx_clear(C3(14,22,34));
        gfx_vignette(95);
        gfx_panel(14,12,SCR_W-28,SCR_H-24);
        gfx_textc(SCR_W/2,18,"PARTY UP LOBBY - SELECT PARTY SPAWN INN",C3(255,230,115));
        gfx_textc(SCR_W/2,29,g_netStatus,C3(140,225,255));

        /* Left panel: Party Members & Ready States */
        gfx_text_sh(24,44,"PARTY MEMBERS (Up to 4P):",C3(255,215,120));
        for(int s=0;s<MAX_PLAYERS;s++){
            int y = 58 + s*26;
            if(g_pl[s].active){
                int rdy = (g_pl[s].flags & PF_READY)!=0;
                spr_draw(&g_charSpr[g_pl[s].charId%NUM_CHARS][((int)(g_time*4))%HERO_FRAMES],22,y-4,0,1,0,255);
                snprintf(buf,sizeof(buf),"P%d: %s (%s)",s+1,g_pl[s].name,g_chars[g_pl[s].charId%NUM_CHARS].name);
                gfx_text_sh(46,y,buf,COL_WHITE);
                gfx_text_sh(46,y+10,rdy?"[READY!]":"[Not Ready - Press J/Enter]",rdy?C3(120,255,150):C3(255,170,110));
            } else {
                snprintf(buf,sizeof(buf),"P%d: [Open Co-op Slot]",s+1);
                gfx_text_sh(26,y+4,buf,C3(110,120,140));
            }
        }

        /* Right panel: All Inns visited by ANY party member */
        gfx_text_sh(188,44,"SPAWN INN (Visited by Party):",C3(130,245,220));
        for(int i=0;i<NUM_INNS;i++){
            int y = 56 + i*14;
            int unlocked = (g_partyInnMask & (1u<<i))!=0;
            int sel = (g_partyInnSel == i);
            snprintf(buf,sizeof(buf),"%s %-21s %s",sel?">":" ",g_innNames[i],unlocked?"[OPEN]":"[Locked]");
            u32 col = sel ? C3(255,235,100) : (unlocked ? C3(200,230,245) : C3(105,110,125));
            gfx_text_sh(188,y,buf,col);
        }
        gfx_textc(SCR_W/2,SCR_H-23,"[Up/Down] Select Any Party-Visited Inn   [J/Enter] Toggle READY   [Esc] Leave",C3(175,195,215));
    } else if(g_state==GS_PLAY){
        game_render();
        hud_render();
    }
}
