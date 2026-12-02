/* net.c - Winsock2 non-blocking UDP 4-player online co-op + Party Up Inn & Ready sync */
#ifdef __EMSCRIPTEN__
#include "../web/winsock_web.h"
#elif defined(__SWITCH__)
#include "../switch/winsock_switch.h"
#else
#include "../native/winsock_native.h"
#endif
#include "pp.h"

int  g_netMode = NET_OFF, g_mySlot = 0, g_netConnected = 0;
char g_netStatus[96] = "Offline (Solo)";

static SOCKET g_sock = INVALID_SOCKET;
static int g_wsaInit = 0;

#pragma pack(push,1)
#define PKT_MAGIC 0x5051u
enum { PKT_JOIN=1, PKT_WELCOME=2, PKT_CREPORT=3, PKT_STATE=4 };

typedef struct { u16 magic; u8 type; u8 slot; u32 seed; u8 charId; u16 innMask; char name[16]; } PktJoin;
typedef struct {
    u8 active, inWorld, charId, facing, flags, anim;
    u16 innMask;
    char name[16];
    i16 x, y, hp, maxhp, def;
    u8 staPct, atbPct;
    u16 hitCount;
} NetPlayerWire;
typedef struct {
    u16 idx; u8 type, boss, state, facing, hpPct, staPct;
    i16 x, y;
} NetEnemyWire;
typedef struct { u8 shape, owner; i16 x, y, r, angDeg, len; u8 pct; } NetTeleWire;
typedef struct { u8 owner, kind; i16 x, y; } NetProjWire;

typedef struct {
    u16 magic; u8 type; u8 slot;
    u8 charId, facing, flags, anim, inWorld;
    u16 innMask;
    char name[16];
    i16 x, y, maxhp, def;
    u8 staPct, atbPct;
    u16 ackHostSeq;
    u8  nev;
    NetEvent ev[4];
} PktClientReport;

#define SNAP_EN 28
#define SNAP_TE 10
#define SNAP_PR 16
typedef struct {
    u16 magic; u8 type; u8 yourSlot;
    u32 seed, bossFlags;
    i16 area, warpSeq, spawnX, spawnY;
    u8  gateOpen, bossDead, partyLaunched, partyInnSel;
    u16 partyInnMask;
    u16 ackClientSeq;
    NetPlayerWire pl[MAX_PLAYERS];
    u8  nen, nte, npr, nev;
    NetEnemyWire en[SNAP_EN];
    NetTeleWire  te[SNAP_TE];
    NetProjWire  pr[SNAP_PR];
    NetEvent     ev[4];
} PktHostState;
#pragma pack(pop)

static struct sockaddr_in g_hostAddr;
static struct sockaddr_in g_cliAddr[MAX_PLAYERS];
static int   g_cliHasAddr[MAX_PLAYERS];
static float g_sendTimer = 0.0f;

static NetEvent g_cliEvQ[8]; static int g_cliEvCount=0; static u16 g_cliSeq=0, g_hostSeqSeen=0;
static NetEvent g_hostEvQ[MAX_PLAYERS][8]; static int g_hostEvCount[MAX_PLAYERS];
static u16 g_hostSeq[MAX_PLAYERS], g_cliSeqSeen[MAX_PLAYERS];

static int ensure_wsa(void){
    if(!g_wsaInit){
        WSADATA w;
        if(WSAStartup(MAKEWORD(2,2),&w)!=0) return 0;
        g_wsaInit=1;
    }
    return 1;
}
static int open_udp(u16 port){
    if(!ensure_wsa()) return 0;
    if(g_sock!=INVALID_SOCKET) closesocket(g_sock);
    g_sock = socket(AF_INET,SOCK_DGRAM,IPPROTO_UDP);
    if(g_sock==INVALID_SOCKET) return 0;
    u_long nb=1; ioctlsocket(g_sock,FIONBIO,&nb);
    struct sockaddr_in sa; memset(&sa,0,sizeof(sa));
    sa.sin_family=AF_INET; sa.sin_addr.s_addr=INADDR_ANY; sa.sin_port=htons(port);
    if(bind(g_sock,(struct sockaddr*)&sa,sizeof(sa))!=0){
        closesocket(g_sock); g_sock=INVALID_SOCKET; return 0;
    }
    return 1;
}

void net_shutdown(void){
    if(g_sock!=INVALID_SOCKET){ closesocket(g_sock); g_sock=INVALID_SOCKET; }
    g_netMode=NET_OFF; g_mySlot=0; g_netConnected=0;
    g_partyLaunched=0; g_partyInnSel=0; g_partyInnMask=1;
    snprintf(g_netStatus,sizeof(g_netStatus),"Offline (Solo)");
    for(int i=1;i<MAX_PLAYERS;i++) g_pl[i].active=0;
}

int net_host_start(void){
    net_shutdown();
    if(!open_udp(NET_PORT)){
        snprintf(g_netStatus,sizeof(g_netStatus),"Failed to bind UDP %d",NET_PORT);
        return 0;
    }
    g_netMode=NET_HOST; g_mySlot=0; g_netConnected=1;
    g_partyLaunched=0; g_partyInnSel=0; g_partyInnMask=g_prof.innMask|1u;
    memset(g_cliHasAddr,0,sizeof(g_cliHasAddr));
    memset(g_hostEvCount,0,sizeof(g_hostEvCount));
    memset(g_hostSeq,0,sizeof(g_hostSeq));
    memset(g_cliSeqSeen,0,sizeof(g_cliSeqSeen));
    snprintf(g_netStatus,sizeof(g_netStatus),"Hosting Room %s (1/4)",web_net_room());
    return 1;
}

int net_client_start(const char*ip){
    net_shutdown();
    if(!open_udp(0)){
        snprintf(g_netStatus,sizeof(g_netStatus),"Socket error");
        return 0;
    }
    memset(&g_hostAddr,0,sizeof(g_hostAddr));
    g_hostAddr.sin_family=AF_INET;
    g_hostAddr.sin_port=htons(NET_PORT);
    g_hostAddr.sin_addr.s_addr=inet_addr(ip && ip[0] ? ip : "127.0.0.1");
    g_netMode=NET_CLIENT; g_mySlot=0; g_netConnected=0;
    g_partyLaunched=0; g_partyInnSel=0; g_partyInnMask=g_prof.innMask|1u;
    g_cliEvCount=0; g_cliSeq=0; g_hostSeqSeen=0;
    snprintf(g_netStatus,sizeof(g_netStatus),"Connecting to room %s...",ip);
    return 1;
}

void net_client_queue(const NetEvent*e){
    if(g_cliEvCount>=8){ memmove(&g_cliEvQ[0],&g_cliEvQ[1],sizeof(NetEvent)*7); g_cliEvCount=7; }
    NetEvent ne=*e; ne.seq=++g_cliSeq;
    g_cliEvQ[g_cliEvCount++]=ne;
}
void net_host_queue(int slot,const NetEvent*e){
    if(slot<=0||slot>=MAX_PLAYERS) return;
    if(g_hostEvCount[slot]>=8){ memmove(&g_hostEvQ[slot][0],&g_hostEvQ[slot][1],sizeof(NetEvent)*7); g_hostEvCount[slot]=7; }
    NetEvent ne=*e; ne.seq=++g_hostSeq[slot];
    g_hostEvQ[slot][g_hostEvCount[slot]++]=ne;
}
void game_send_event(NetEvent*e){
    if(g_netMode==NET_CLIENT) net_client_queue(e);
    else host_handle_event(g_mySlot,e);
}

static void prune_events(NetEvent*q,int*cnt,u16 ack){
    int w=0;
    for(int i=0;i<*cnt;i++) if(q[i].seq > ack) q[w++]=q[i];
    *cnt=w;
}

void net_update(float dt){
    if(g_netMode==NET_OFF || g_sock==INVALID_SOCKET) return;
    u8 buf[1400];
    struct sockaddr_in from; int fromLen=sizeof(from);

    while(1){
        fromLen=sizeof(from);
        int n=recvfrom(g_sock,(char*)buf,sizeof(buf),0,(struct sockaddr*)&from,&fromLen);
        if(n<=0) break;
        if(n<4) continue;
        u16 magic = *(u16*)buf;
        u8  type  = buf[2];
        if(magic!=PKT_MAGIC) continue;

        if(g_netMode==NET_HOST){
            if(type==PKT_JOIN && n>=(int)sizeof(PktJoin)){
                PktJoin*j=(PktJoin*)buf;
                int slot=-1;
                for(int s=1;s<MAX_PLAYERS;s++){
                    if(g_cliHasAddr[s] && g_cliAddr[s].sin_addr.s_addr==from.sin_addr.s_addr && g_cliAddr[s].sin_port==from.sin_port){ slot=s; break; }
                }
                if(slot<0){
                    for(int s=1;s<MAX_PLAYERS;s++) if(!g_pl[s].active){ slot=s; break; }
                }
                if(slot>0){
                    g_cliAddr[slot]=from; g_cliHasAddr[slot]=1;
                    PlayerEnt*p=&g_pl[slot];
                    if(!p->active){
                        memset(p,0,sizeof(*p));
                        p->active=1; p->inWorld=1; p->charId=j->charId%NUM_CHARS;
                        p->innMask=j->innMask|1u;
                        strncpy(p->name,j->name,15);
                        p->x=p->rx=(float)g_spawnX; p->y=p->ry=(float)g_spawnY;
                        p->hp=p->maxhp=100;
                        msg_push("%s (%s) joined the party!",p->name,g_chars[p->charId].name);
                    }
                    p->lastSeen=0;
                    PktJoin w={PKT_MAGIC,PKT_WELCOME,(u8)slot,g_seed,p->charId,g_partyInnMask,""};
                    sendto(g_sock,(const char*)&w,sizeof(w),0,(struct sockaddr*)&from,sizeof(from));
                }
            } else if(type==PKT_CREPORT && n>=(int)sizeof(PktClientReport)){
                PktClientReport*r=(PktClientReport*)buf;
                int s=r->slot;
                if(s>=1 && s<MAX_PLAYERS && g_pl[s].active){
                    g_cliAddr[s]=from; g_cliHasAddr[s]=1;
                    PlayerEnt*p=&g_pl[s];
                    p->lastSeen=0;
                    p->charId=r->charId%NUM_CHARS;
                    p->facing=r->facing; p->flags=(p->flags&PF_DOWNED)|(r->flags&~PF_DOWNED);
                    p->anim=r->anim; p->inWorld=r->inWorld;
                    p->innMask=r->innMask|1u;
                    strncpy(p->name,r->name,15);
                    p->x=(float)r->x; p->y=(float)r->y;
                    p->maxhp=fmaxf(20.0f,(float)r->maxhp);
                    if(p->hp>p->maxhp) p->hp=p->maxhp;
                    p->def=(float)r->def;
                    p->staPct=r->staPct; p->atb=r->atbPct/60.0f;
                    prune_events(g_hostEvQ[s],&g_hostEvCount[s],r->ackHostSeq);
                    for(int i=0;i<r->nev && i<4;i++){
                        if(r->ev[i].seq > g_cliSeqSeen[s]){
                            g_cliSeqSeen[s]=r->ev[i].seq;
                            host_handle_event(s,&r->ev[i]);
                        }
                    }
                }
            }
        } else if(g_netMode==NET_CLIENT){
            if(type==PKT_WELCOME && n>=(int)sizeof(PktJoin)){
                PktJoin*w=(PktJoin*)buf;
                if(!g_netConnected){
                    g_mySlot=w->slot; g_seed=w->seed; g_netConnected=1;
                    g_partyInnMask=w->innMask|g_prof.innMask|1u;
                    world_gen_overworld(&g_over,g_seed);
                    world_gen_hub(&g_hub,g_prof.charId);
                    snprintf(g_netStatus,sizeof(g_netStatus),"Connected (Slot %d)",g_mySlot+1);
                }
            } else if(type==PKT_STATE && n>=(int)sizeof(PktHostState)){
                PktHostState*st=(PktHostState*)buf;
                if(!g_netConnected){
                    g_mySlot=st->yourSlot; g_seed=st->seed; g_netConnected=1;
                    world_gen_overworld(&g_over,g_seed);
                    world_gen_hub(&g_hub,g_prof.charId);
                }
                g_bossFlags=st->bossFlags;
                g_gateOpen=st->gateOpen; g_bossDead=st->bossDead;
                g_spawnX=st->spawnX; g_spawnY=st->spawnY;
                g_partyLaunched=st->partyLaunched;
                g_partyInnSel=st->partyInnSel;
                g_partyInnMask=st->partyInnMask|g_prof.innMask|1u;
                if(st->area != g_area){
                    g_area=st->area;
                    if(g_area>=1 && g_area<=NUM_BOSSES) world_gen_lair(&g_lair,g_seed,g_area-1);
                    memset(g_en,0,sizeof(g_en));
                }
                if(st->warpSeq != g_lp.lastWarp){
                    g_lp.lastWarp=st->warpSeq;
                    if(!g_lp.inHub) local_spawn_at((float)g_spawnX,(float)g_spawnY);
                }
                prune_events(g_cliEvQ,&g_cliEvCount,st->ackClientSeq);
                for(int i=0;i<st->nev && i<4;i++){
                    if(st->ev[i].seq > g_hostSeqSeen){
                        g_hostSeqSeen=st->ev[i].seq;
                        client_handle_event(&st->ev[i]);
                    }
                }
                for(int s=0;s<MAX_PLAYERS;s++){
                    NetPlayerWire*pw=&st->pl[s];
                    PlayerEnt*p=&g_pl[s];
                    p->active=pw->active; p->inWorld=pw->inWorld; p->charId=pw->charId;
                    p->innMask=pw->innMask;
                    strncpy(p->name,pw->name,15);
                    p->hp=pw->hp; p->maxhp=pw->maxhp; p->hitCount=pw->hitCount;
                    if(s==g_mySlot){
                        p->flags = (p->flags&~PF_DOWNED) | (pw->flags&PF_DOWNED);
                    } else {
                        p->facing=pw->facing; p->flags=pw->flags; p->anim=pw->anim;
                        if(fabsf(p->rx-pw->x)>64 || fabsf(p->ry-pw->y)>64){ p->rx=pw->x; p->ry=pw->y; }
                        p->x=pw->x; p->y=pw->y; p->staPct=pw->staPct; p->atb=pw->atbPct/60.0f;
                    }
                }
                for(int i=0;i<MAX_EN;i++) g_en[i].active=0;
                for(int i=0;i<st->nen && i<SNAP_EN;i++){
                    NetEnemyWire*ew=&st->en[i];
                    int idx=ew->idx%MAX_EN;
                    Enemy*e=&g_en[idx];
                    e->active=1; e->type=ew->type; e->boss=ew->boss; e->state=ew->state; e->facing=ew->facing;
                    e->hpPct=ew->hpPct; e->staPct=ew->staPct;
                    e->tx=ew->x; e->ty=ew->y;
                    if(fabsf(e->rx-e->tx)>80 || fabsf(e->ry-e->ty)>80 || (e->rx==0&&e->ry==0)){ e->rx=e->tx; e->ry=e->ty; }
                    e->x=e->rx; e->y=e->ry;
                }
                memset(g_tele,0,sizeof(g_tele));
                for(int i=0;i<st->nte && i<SNAP_TE;i++){
                    NetTeleWire*tw=&st->te[i];
                    g_tele[i].active=1; g_tele[i].shape=tw->shape; g_tele[i].owner=tw->owner;
                    g_tele[i].x=tw->x; g_tele[i].y=tw->y; g_tele[i].r=tw->r;
                    g_tele[i].ang=tw->angDeg*(PI_F/180.0f); g_tele[i].len=tw->len;
                    g_tele[i].total=1.0f; g_tele[i].t=1.0f - tw->pct/100.0f;
                }
                memset(g_proj,0,sizeof(g_proj));
                for(int i=0;i<st->npr && i<SNAP_PR;i++){
                    g_proj[i].active=1; g_proj[i].owner=st->pr[i].owner; g_proj[i].kind=st->pr[i].kind;
                    g_proj[i].x=st->pr[i].x; g_proj[i].y=st->pr[i].y;
                }
            }
        }
    }

    if(g_netMode==NET_HOST){
        int cnt=1;
        for(int s=1;s<MAX_PLAYERS;s++) if(g_pl[s].active){
            g_pl[s].lastSeen += dt;
            if(g_pl[s].lastSeen > 8.0f){
                msg_push("%s disconnected.",g_pl[s].name);
                g_pl[s].active=0; g_cliHasAddr[s]=0;
            } else cnt++;
        }
        snprintf(g_netStatus,sizeof(g_netStatus),"Hosting Room %s (%d/4)",web_net_room(),cnt);
    }

    g_sendTimer += dt;
    if(g_sendTimer < 0.1f) return; /* web: 10 Hz over realtime */
    g_sendTimer = 0.0f;

    if(g_netMode==NET_CLIENT){
        if(!g_netConnected){
            PktJoin j={PKT_MAGIC,PKT_JOIN,0,0,(u8)g_prof.charId,g_prof.innMask|1u,""};
            strncpy(j.name,g_prof.name,15);
            sendto(g_sock,(const char*)&j,sizeof(j),0,(struct sockaddr*)&g_hostAddr,sizeof(g_hostAddr));
        } else {
            PlayerEnt*me=&g_pl[g_mySlot];
            PktClientReport r; memset(&r,0,sizeof(r));
            r.magic=PKT_MAGIC; r.type=PKT_CREPORT; r.slot=(u8)g_mySlot;
            r.charId=(u8)g_prof.charId; r.facing=me->facing; r.flags=me->flags; r.anim=me->anim; r.inWorld=me->inWorld;
            r.innMask=g_prof.innMask|1u;
            strncpy(r.name,g_prof.name,15);
            r.x=(i16)me->x; r.y=(i16)me->y; r.maxhp=(i16)g_st.maxhp; r.def=(i16)(g_st.def+g_lp.buffDef);
            r.staPct=(u8)clampi((int)(g_lp.sta*100.0f/fmaxf(1.0f,g_st.maxsta)),0,100);
            r.atbPct=(u8)clampi((int)(g_lp.atb*60.0f),0,180);
            r.ackHostSeq=g_hostSeqSeen;
            r.nev=(u8)clampi(g_cliEvCount,0,4);
            for(int i=0;i<r.nev;i++) r.ev[i]=g_cliEvQ[i];
            sendto(g_sock,(const char*)&r,sizeof(r),0,(struct sockaddr*)&g_hostAddr,sizeof(g_hostAddr));
        }
    } else if(g_netMode==NET_HOST){
        for(int s=1;s<MAX_PLAYERS;s++){
            if(!g_pl[s].active || !g_cliHasAddr[s]) continue;
            PktHostState st; memset(&st,0,sizeof(st));
            st.magic=PKT_MAGIC; st.type=PKT_STATE; st.yourSlot=(u8)s;
            st.seed=g_seed; st.bossFlags=g_bossFlags;
            st.area=(i16)g_area; st.warpSeq=(i16)g_warpSeq; st.spawnX=(i16)g_spawnX; st.spawnY=(i16)g_spawnY;
            st.gateOpen=(u8)g_gateOpen; st.bossDead=(u8)g_bossDead;
            st.partyLaunched=(u8)g_partyLaunched; st.partyInnSel=(u8)g_partyInnSel; st.partyInnMask=g_partyInnMask;
            st.ackClientSeq=g_cliSeqSeen[s];
            for(int p=0;p<MAX_PLAYERS;p++){
                st.pl[p].active=g_pl[p].active; st.pl[p].inWorld=g_pl[p].inWorld; st.pl[p].charId=g_pl[p].charId;
                st.pl[p].facing=g_pl[p].facing; st.pl[p].flags=g_pl[p].flags; st.pl[p].anim=g_pl[p].anim;
                st.pl[p].innMask=g_pl[p].innMask;
                strncpy(st.pl[p].name,g_pl[p].name,15);
                st.pl[p].x=(i16)g_pl[p].x; st.pl[p].y=(i16)g_pl[p].y;
                st.pl[p].hp=(i16)g_pl[p].hp; st.pl[p].maxhp=(i16)g_pl[p].maxhp; st.pl[p].def=(i16)g_pl[p].def;
                st.pl[p].staPct=(u8)g_pl[p].staPct; st.pl[p].atbPct=(u8)(g_pl[p].atb*60.0f);
                st.pl[p].hitCount=g_pl[p].hitCount;
            }
            float cx=g_pl[s].x, cy=g_pl[s].y;
            for(int i=0;i<MAX_EN && st.nen<SNAP_EN;i++){
                Enemy*e=&g_en[i]; if(!e->active || e->state==ES_DEAD || e->hidden) continue;
                float dx=e->x-cx, dy=e->y-cy;
                if(!e->boss && (dx*dx+dy*dy > 300*300)) continue;
                NetEnemyWire*ew=&st.en[st.nen++];
                ew->idx=(u16)i; ew->type=e->type; ew->boss=e->boss; ew->state=e->state; ew->facing=e->facing;
                ew->hpPct=e->hpPct; ew->staPct=e->staPct; ew->x=(i16)e->x; ew->y=(i16)e->y;
            }
            for(int i=0;i<MAX_TELE && st.nte<SNAP_TE;i++) if(g_tele[i].active){
                NetTeleWire*tw=&st.te[st.nte++];
                tw->shape=g_tele[i].shape; tw->owner=g_tele[i].owner;
                tw->x=(i16)g_tele[i].x; tw->y=(i16)g_tele[i].y; tw->r=(i16)g_tele[i].r;
                tw->angDeg=(i16)(g_tele[i].ang*180.0f/PI_F); tw->len=(i16)g_tele[i].len;
                tw->pct=(u8)clampi((int)((1.0f-g_tele[i].t/fmaxf(0.05f,g_tele[i].total))*100.0f),0,100);
            }
            for(int i=0;i<MAX_PROJ && st.npr<SNAP_PR;i++) if(g_proj[i].active){
                st.pr[st.npr++]=(NetProjWire){g_proj[i].owner,g_proj[i].kind,(i16)g_proj[i].x,(i16)g_proj[i].y};
            }
            st.nev=(u8)clampi(g_hostEvCount[s],0,4);
            for(int i=0;i<st.nev;i++) st.ev[i]=g_hostEvQ[s][i];
            sendto(g_sock,(const char*)&st,sizeof(st),0,(struct sockaddr*)&g_cliAddr[s],sizeof(g_cliAddr[s]));
        }
    }
}
