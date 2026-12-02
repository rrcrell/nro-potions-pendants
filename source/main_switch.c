/* main_switch.c - Nintendo Switch (libnx homebrew) layer: framebuffer presenter, Joy-Con/Pro input,
 * audout chiptune synth, software keyboard, BSD sockets. Same game C source as web and Windows. */
#include <switch.h>
#include <sys/stat.h>
#include <malloc.h>
#include "pp.h"

Input g_in;
int   g_quit = 0;
static float g_repTimer[BTN_COUNT];
static char g_charQ[64]; static int g_qh=0, g_qt=0;
static u64 g_t0;

int plat_pop_char(void){ if(g_qh==g_qt) return 0; char c=g_charQ[g_qh]; g_qh=(g_qh+1)&63; return (unsigned char)c; }
static void push_char(char c){ int n=(g_qt+1)&63; if(n!=g_qh){ g_charQ[g_qt]=c; g_qt=n; } }
double plat_time(void){ return (double)armTicksToNs(armGetSystemTick()-g_t0)/1e9; }

/* ---------------------------------------------------------------- audio (same synth as the Windows build) */
#define SND_RATE 48000
#define SND_CH 2
#define SND_SAMPLES 1600
#define SND_BUFS 4
static AudioOutBuffer g_ab[SND_BUFS];
static i16* g_abData[SND_BUFS];
static int g_sndReady=0, g_mood=0;
static float g_mPhase=0,g_bPhase=0,g_aPhase=0,g_mTime=0;
typedef struct { int active,id; float t,dur,f0,f1,phase; } Voice;
static Voice g_voices[8];

void snd_init(void){
    if(R_FAILED(audoutInitialize())) return;
    if(R_FAILED(audoutStartAudioOut())) return;
    size_t sz=(SND_SAMPLES*SND_CH*sizeof(i16)+0xfff)&~0xfff;
    for(int i=0;i<SND_BUFS;i++){
        g_abData[i]=memalign(0x1000,sz); memset(g_abData[i],0,sz);
        g_ab[i].next=NULL; g_ab[i].buffer=g_abData[i]; g_ab[i].buffer_size=sz;
        g_ab[i].data_size=SND_SAMPLES*SND_CH*sizeof(i16); g_ab[i].data_offset=0;
        audoutAppendAudioOutBuffer(&g_ab[i]);
    }
    g_sndReady=1;
}
void snd_music(int mood){ g_mood=clampi(mood,0,3); }
void snd_play(int id){
    int slot=0; for(int i=0;i<8;i++) if(!g_voices[i].active){ slot=i; break; }
    Voice*v=&g_voices[slot]; v->active=1; v->id=id; v->t=0; v->phase=0;
    switch(id){
    case SFX_SWING:   v->dur=0.11f; v->f0=320; v->f1=120; break;
    case SFX_HIT:     v->dur=0.10f; v->f0=220; v->f1=90;  break;
    case SFX_HURT:    v->dur=0.18f; v->f0=180; v->f1=75;  break;
    case SFX_DODGE:   v->dur=0.12f; v->f0=260; v->f1=440; break;
    case SFX_PICKUP:  v->dur=0.16f; v->f0=520; v->f1=880; break;
    case SFX_CAST:    v->dur=0.22f; v->f0=360; v->f1=720; break;
    case SFX_MENU:    v->dur=0.05f; v->f0=600; v->f1=660; break;
    case SFX_CONFIRM: v->dur=0.12f; v->f0=480; v->f1=760; break;
    case SFX_DENY:    v->dur=0.14f; v->f0=200; v->f1=130; break;
    case SFX_BOOM:    v->dur=0.28f; v->f0=140; v->f1=45;  break;
    case SFX_LEVEL:   v->dur=0.35f; v->f0=440; v->f1=990; break;
    case SFX_BOSS:    v->dur=0.40f; v->f0=130; v->f1=65;  break;
    case SFX_TELE:    v->dur=0.30f; v->f0=300; v->f1=900; break;
    case SFX_SHOOT:   v->dur=0.10f; v->f0=540; v->f1=220; break;
    default:          v->dur=0.08f; v->f0=440; v->f1=440; break;
    }
}
static i16 gen_sample(void){
    static const float SCALE[4][8]={
        {220.0f,261.6f,293.7f,329.6f,392.0f,440.0f,523.3f,587.3f},
        {196.0f,233.1f,261.6f,293.7f,349.2f,392.0f,466.2f,523.3f},
        {220.0f,246.9f,277.2f,329.6f,370.0f,440.0f,493.9f,554.4f},
        {164.8f,196.0f,220.0f,233.1f,293.7f,329.6f,392.0f,440.0f}};
    static const u8 MELODY[16]={0,2,4,5, 4,2,3,1, 0,4,6,5, 4,3,2,1};
    float dt=1.0f/SND_RATE; g_mTime+=dt;
    float beat=g_mTime*(g_mood==3?4.4f:3.6f); int step=((int)beat)&15;
    float env=1.0f-fmodf(beat,1.0f)*0.55f;
    float mf=SCALE[g_mood][MELODY[step]], bf=SCALE[g_mood][(step>>2)&3]*0.5f, af=SCALE[g_mood][(MELODY[step]+2)&7]*1.5f;
    g_mPhase=fmodf(g_mPhase+mf*dt,1.0f); g_bPhase=fmodf(g_bPhase+bf*dt,1.0f); g_aPhase=fmodf(g_aPhase+af*dt,1.0f);
    float mix=((g_mPhase<0.25f)?0.055f:-0.055f)*env
        +(g_bPhase<0.5f?(g_bPhase*4.0f-1.0f):(3.0f-g_bPhase*4.0f))*0.06f
        +((g_aPhase<0.5f)?0.025f:-0.025f)*(1.0f-fmodf(beat*2.0f,1.0f));
    for(int i=0;i<8;i++) if(g_voices[i].active){
        Voice*v=&g_voices[i]; v->t+=dt; if(v->t>=v->dur){ v->active=0; continue; }
        float p=v->t/v->dur, f=lerpf(v->f0,v->f1,p); v->phase=fmodf(v->phase+f*dt,1.0f);
        float w=(v->phase<0.5f)?1.0f:-1.0f;
        if(v->id==SFX_BOOM||v->id==SFX_HIT) w=w*0.5f+(frand()*2.0f-1.0f)*0.5f;
        mix+=w*(1.0f-p)*0.22f;
    }
    return (i16)(clampf(mix,-0.95f,0.95f)*28000.0f);
}
void snd_update(void){
    if(!g_sndReady) return;
    for(;;){
        AudioOutBuffer*rel=NULL; u32 n=0;
        if(R_FAILED(audoutGetReleasedAudioOutBuffer(&rel,&n))||n==0||!rel) break;
        i16*o=(i16*)rel->buffer;
        for(int s=0;s<SND_SAMPLES;s++){ i16 v=gen_sample(); o[s*2]=v; o[s*2+1]=v; }
        audoutAppendAudioOutBuffer(rel);
    }
}

/* ---------------------------------------------------------------- input */
static PadState g_pad;
static void poll_input(float dt){
    u64 b=padGetButtons(&g_pad);
    u8 cur[BTN_COUNT]={0};
    cur[BTN_UP]      =!!(b&(HidNpadButton_Up|HidNpadButton_StickLUp));
    cur[BTN_DOWN]    =!!(b&(HidNpadButton_Down|HidNpadButton_StickLDown));
    cur[BTN_LEFT]    =!!(b&(HidNpadButton_Left|HidNpadButton_StickLLeft));
    cur[BTN_RIGHT]   =!!(b&(HidNpadButton_Right|HidNpadButton_StickLRight));
    cur[BTN_ATTACK]  =!!(b&HidNpadButton_A);   /* A: attack / confirm */
    cur[BTN_DODGE]   =!!(b&HidNpadButton_B);   /* B: dodge / cancel */
    cur[BTN_AB1]     =!!(b&HidNpadButton_X);
    cur[BTN_AB2]     =!!(b&HidNpadButton_Y);
    cur[BTN_AB3]     =!!(b&HidNpadButton_R);
    cur[BTN_POTION]  =!!(b&HidNpadButton_L);
    cur[BTN_INTERACT]=!!(b&HidNpadButton_ZL);
    cur[BTN_GADGET]  =!!(b&HidNpadButton_ZR);
    cur[BTN_CYCLEP]  =!!(b&HidNpadButton_StickL);
    cur[BTN_CYCLEG]  =!!(b&HidNpadButton_StickR);
    cur[BTN_MENU]    =!!(b&HidNpadButton_Plus);
    cur[BTN_MAP]     =!!(b&HidNpadButton_Minus);
    for(int i=0;i<BTN_COUNT;i++){
        g_in.pressed[i]=cur[i]&&!g_in.down[i]; g_in.repeat[i]=g_in.pressed[i];
        if(cur[i]){ g_repTimer[i]+=dt; if(g_repTimer[i]>=0.28f){ g_repTimer[i]-=0.10f; g_in.repeat[i]=1; } }
        else g_repTimer[i]=0;
        g_in.down[i]=cur[i];
    }
}
/* Tap the touch screen to type (hero names, host IP to join). */
static void maybe_keyboard(void){
    static int wasTouch=0; HidTouchScreenState ts={0};
    int touch = hidGetTouchScreenStates(&ts,1) && ts.count>0;
    if(touch && !wasTouch){
        SwkbdConfig kb; char out[64]={0};
        if(R_SUCCEEDED(swkbdCreate(&kb,0))){
            swkbdConfigMakePresetDefault(&kb); swkbdConfigSetGuideText(&kb,"Name or host IP");
            if(R_SUCCEEDED(swkbdShow(&kb,out,sizeof(out)))){ for(char*c=out;*c;c++) push_char(*c); push_char('\r'); }
            swkbdClose(&kb);
        }
    }
    wasTouch=touch;
}

/* ---------------------------------------------------------------- main */
int main(int argc,char**argv){
    (void)argc;(void)argv;
    socketInitializeDefault();
    mkdir("sdmc:/switch",0777); mkdir("sdmc:/switch/potions-pendants",0777);
    chdir("sdmc:/switch/potions-pendants"); /* saves live next to the game */
    g_t0=armGetSystemTick(); srand(0x50502026u);
    padConfigureInput(1,HidNpadStyleSet_NpadStandard); padInitializeDefault(&g_pad);
    hidInitializeTouchScreen();
    Framebuffer fb; framebufferCreate(&fb,nwindowGetDefault(),1280,720,PIXEL_FORMAT_RGBA_8888,2); framebufferMakeLinear(&fb);
    gfx_init(); snd_init();
    const int S=3, OX=(1280-SCR_W*S)/2, OY=(720-SCR_H*S)/2;
    double last=plat_time();
    while(appletMainLoop() && !g_quit){
        padUpdate(&g_pad);
        u64 b=padGetButtons(&g_pad);
        if((b&HidNpadButton_Plus)&&(b&HidNpadButton_Minus)) break; /* + and - together quits */
        double now=plat_time(); float dt=(float)(now-last); last=now; if(dt>0.05f) dt=0.05f;
        maybe_keyboard();
        poll_input(dt); ui_update(dt); ui_render(); snd_update();
        u32 stride; u32*px=(u32*)framebufferBegin(&fb,&stride); u32 pitch=stride/4;
        for(int y=0;y<720;y++) memset(px+y*pitch,0,1280*4);
        for(int y=0;y<SCR_H;y++){
            const u32*src=&g_fb[y*SCR_W];
            for(int r=0;r<S;r++){
                u32*d=px+(OY+y*S+r)*pitch+OX;
                for(int x=0;x<SCR_W;x++){ u32 c=src[x]; u32 o=0xFF000000u|((c&0xFF)<<16)|(c&0xFF00)|((c>>16)&0xFF); d[x*S]=o; d[x*S+1]=o; d[x*S+2]=o; }
            }
        }
        framebufferEnd(&fb);
    }
    net_shutdown();
    framebufferClose(&fb);
    if(g_sndReady){ audoutStopAudioOut(); audoutExit(); }
    socketExit();
    return 0;
}
