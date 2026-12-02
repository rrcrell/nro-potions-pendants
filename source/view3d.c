/* view3d.c - Cat Quest x Secret of Mana camera.
 * Terrain: per-scanline ray cast onto the ground plane (3-point perspective: horizon above the
 * screen, verticals converge toward a nadir below, plus a tilt squash). Set pieces, heroes,
 * enemies, NPCs and critters are upright billboards whose rows are tapered and leaned along a
 * smoothstep spline so they warp into the depth. A per-pixel depth buffer (world-space foot Y)
 * sorts everything, so occlusion is pixel precise. Gameplay hit tests stay in world space; this
 * file only changes how the world is drawn, so what you see is exactly what you hit. */
#include "pp.h"
extern u32 g_tilePx[T_COUNT][4][16*16];

int g_pjOn = 0, g_pjActive = 0;
static int   s_camx, s_camy;
static float s_px, s_py;                 /* projection origin in world space */
static float s_zb[SCR_W*SCR_H];
/* stand (billboard) state */
static int   s_stand = 0, s_standOk = 0;
static float s_fx, s_fy, s_fsx, s_fsy, s_fs, s_depth, s_taper = PJ_TAPER;

int view_to_screen(float wx,float wy,float*sx,float*sy,float*s){
    float d = 1.0f - (wy - s_py) * PJ_TILT / PJ_K;
    if(d < 0.2f) return 0;
    float sc = 1.0f / d;
    *s = sc; *sy = PJ_YH + sc * PJ_K; *sx = SCR_W * 0.5f + (wx - s_px) * sc;
    return 1;
}
void view_to_world(float x,float y,float*wx,float*wy){
    float sc = (y + 0.5f - PJ_YH) / PJ_K;
    *wy = s_py + PJ_K * (1.0f - 1.0f / sc) / PJ_TILT;
    *wx = s_px + (x + 0.5f - SCR_W * 0.5f) / sc;
}
void view_begin(int camx,int camy){
    s_camx = camx; s_camy = camy;
    s_px = (float)camx + SCR_W * 0.5f; s_py = (float)camy + PJ_YP;
    for(int i=0;i<SCR_W*SCR_H;i++) s_zb[i] = -1e30f;
    g_pjActive = 1; g_pjOn = 0; s_stand = 0;
}
void view_end(void){ g_pjActive = 0; g_pjOn = 0; s_stand = 0; }

static inline void fb_put(int x,int y,u32 c,int a){
    u32*d=&g_fb[y*SCR_W+x];
    if(a>=255){ *d=c; return; }
    int dr=(*d>>16)&255, dg=(*d>>8)&255, db=*d&255;
    *d = C3(dr+((((int)(c>>16)&255)-dr)*a>>8), dg+((((int)(c>>8)&255)-dg)*a>>8), db+((((int)c&255)-db)*a>>8));
}
static void splat(float X,float Y,float w,float h,u32 c,int a,float depth,int write){
    int x0=(int)floorf(X), y0=(int)floorf(Y);
    int x1=(int)ceilf(X+w), y1=(int)ceilf(Y+h);
    if(x1<=x0) x1=x0+1; if(y1<=y0) y1=y0+1;
    for(int y=y0;y<y1;y++){ if((unsigned)y>=(unsigned)SCR_H) continue;
        for(int x=x0;x<x1;x++){ if((unsigned)x>=(unsigned)SCR_W) continue;
            float*z=&s_zb[y*SCR_W+x];
            if(depth < *z) continue;
            if(write) *z = depth;
            fb_put(x,y,c,a);
        }
    }
}
/* billboard: dx = flat px right of foot, dz = px above foot, k = source pixel size */
static void stand_px(float dx,float dz,float k,u32 c,int a){
    if(!s_standOk) return;
    float e = clampf(dz / 40.0f, 0.0f, 1.0f); e = e*e*(3.0f-2.0f*e);       /* spline */
    float rs = s_fs * (1.0f + s_taper * e);
    float lean = (s_fsx - SCR_W*0.5f) / (SCR_W*0.5f) * PJ_LEAN * dz * s_fs;
    float X = s_fsx + dx * rs + lean, Y = s_fsy - (dz + k) * s_fs;
    splat(X, Y, k*rs, k*s_fs, c, a, s_depth, a>=128);
}
void view_stand(int fx,int fy){
    s_fx=(float)fx; s_fy=(float)fy; s_taper = PJ_TAPER;
    float sx,sy,s; s_standOk = view_to_screen(fx + s_camx, fy + s_camy, &sx,&sy,&s);
    s_fsx=sx; s_fsy=sy; s_fs=s; s_depth=(float)(fy + s_camy); s_stand=1;
}
void view_stand_end(void){ s_stand = 0; }
int  view_standing(void){ return s_stand; }

void view_pset(int x,int y,u32 c,int a){
    if(a<=0) return;
    if(s_stand){ stand_px((float)x + 0.5f - s_fx, s_fy - ((float)y + 0.5f), 1.0f, c, a); return; }
    float wx=(float)(x+s_camx), wy=(float)(y+s_camy), sx,sy,s;
    if(!view_to_screen(wx,wy,&sx,&sy,&s)) return;
    splat(sx - s*0.5f, sy - s*s*PJ_TILT*0.5f, s, s*s*PJ_TILT, c, a, wy, 0);
}
int view_flat_to_screen(int x,int y,int*ox,int*oy){
    float sx,sy,s;
    if(s_stand){
        if(!s_standOk) return 0;
        float dz = s_fy - y;
        *ox = (int)(s_fsx + (x - s_fx) * s_fs); *oy = (int)(s_fsy - dz * s_fs); return 1;
    }
    if(!view_to_screen((float)(x+s_camx),(float)(y+s_camy),&sx,&sy,&s)) return 0;
    *ox=(int)sx; *oy=(int)sy; return 1;
}

static int terrain_class(int t){
    if(t==T_ABYSS||t==T_RIVER||t==T_SHALLOW||t==T_LAVA||t==T_CHASM||t==T_TAR) return 1;
    if(t==T_DWALL||t==T_HWALL) return 2;
    return 0;
}
static int is_wall(int t){ return t==T_DWALL||t==T_HWALL; }
static int is_setpiece(int t){
    switch(t){
    case T_TREE: case T_ROCK: case T_MUSHROOM: case T_CORAL: case T_DEADTREE: case T_ICEROCK: case T_PINE:
    case T_LAIR: case T_TOTEM: case T_CHEST: case T_CHEST_OPEN: case T_DTORCH:
    case T_HMONO: case T_HSKILL: case T_HFORGE: case T_HCAUL: case T_HJEWEL: case T_HALTAR: case T_HDECOR:
        return g_tilePx[t][0][0]==0u;   /* only overlay tiles (transparent corners) stand up */
    }
    return 0;
}
static float setpiece_scale(int t){
    if(t==T_TREE||t==T_PINE||t==T_DEADTREE) return 1.45f;
    if(t==T_TOTEM||t==T_LAIR||t==T_HMONO) return 1.3f;
    return 1.1f;
}
static inline int tvar(int t,int tx,int ty,float time){
    int v=(tx*3+ty*5)&3;
    if(t==T_ABYSS||t==T_RIVER||t==T_SHALLOW||t==T_LAVA) v=((int)(time*4.0f)+v)&3;
    return v;
}
static inline u32 mixc(u32 a,u32 b,float t){
    int ar=(a>>16)&255,ag=(a>>8)&255,ab=a&255,br=(b>>16)&255,bg=(b>>8)&255,bb=b&255;
    return C3(ar+(int)((br-ar)*t),ag+(int)((bg-ag)*t),ab+(int)((bb-ab)*t));
}

/* Ray cast every screen pixel onto the ground plane. */
void view_ground(const Map*m,int(*ground)(const Map*,int,int),float time,u32 haze){
    const u32 INK = C3(14,10,22);
    for(int y=0;y<SCR_H;y++){
        float sc = (y + 0.5f - PJ_YH) / PJ_K;
        float wy = s_py + PJ_K * (1.0f - 1.0f / sc) / PJ_TILT;
        float fog = clampf((1.0f - sc) * 0.85f, 0.0f, 0.32f);
        int wyi = (int)floorf(wy), ty = wyi >> 4, iy = wyi & 15;
        float inkw = 1.0f / sc;                  /* ink lines stay ~1 screen px thick */
        u32*row=&g_fb[y*SCR_W];
        int lastTx=0x7fffffff, t=0, gt=0, gv=0, v=0, cls=0, clsL=0, clsU=0;
        for(int x=0;x<SCR_W;x++){
            float wx = s_px + (x + 0.5f - SCR_W*0.5f) / sc;
            int wxi=(int)floorf(wx), tx=wxi>>4, ix=wxi&15;
            if(tx!=lastTx){
                lastTx=tx; t=map_get(m,tx,ty);
                int g=ground(m,tx,ty); gt=g&0xFF; gv=(g>>8)&3; if(gt>=T_COUNT) gt=T_GRASS;
                if(is_setpiece(t)) t=gt;
                v=tvar(t,tx,ty,time);
                cls=terrain_class(t);
                clsL=terrain_class(map_get(m,tx-1,ty)); clsU=terrain_class(map_get(m,tx,ty-1));
            }
            u32 c = g_tilePx[t][v][iy*16+ix];
            if(c==0u) c = g_tilePx[gt][gv][iy*16+ix];
            float fx = wx - (float)(tx<<4), fy = wy - (float)(ty<<4);
            if((fx < inkw && clsL!=cls) || (fy < inkw*1.6f && clsU!=cls)) c = INK;
            row[x] = fog>0.0f ? mixc(c,haze,fog) : c;
        }
    }
}

/* Upright set pieces (trees, rocks, totems, forges...) and wall faces. */
void view_setpieces(const Map*m,float time){
    float wx0,wy0,wx1,wy1,tmp;
    view_to_world(0,0,&wx0,&wy0); view_to_world(SCR_W,SCR_H,&tmp,&wy1);
    view_to_world(SCR_W,0,&wx1,&tmp);
    int ty0=(int)floorf(wy0/16)-1, ty1=(int)floorf(wy1/16)+3;
    int tx0=(int)floorf(wx0/16)-2, tx1=(int)floorf(wx1/16)+2;
    for(int ty=ty0;ty<=ty1;ty++) for(int tx=tx0;tx<=tx1;tx++){
        int t=map_get(m,tx,ty);
        int wall=is_wall(t);
        if(!wall && !is_setpiece(t)) continue;
        if(wall && is_wall(map_get(m,tx,ty+1))) continue;   /* only south faces show */
        int v=tvar(t,tx,ty,time);
        const u32*px=g_tilePx[t][v];
        int fx=tx*16+8-s_camx, fy=ty*16+16-s_camy;
        float k = wall ? 1.0f : setpiece_scale(t);
        if(!wall){ int saved=g_pjOn; g_pjOn=1; s_stand=0; gfx_ellipse_a(fx,fy-2,(int)(7*k),2,COL_BLACK,90); g_pjOn=saved; }
        view_stand(fx,fy); if(wall) s_taper=0.0f;
        for(int r=0;r<16;r++) for(int c=0;c<16;c++){
            u32 col=px[r*16+c]; if(col==0u) continue;
            if(wall) col=mixc(col,C3(10,8,20),0.35f + (r>13?0.3f:0.0f));
            stand_px(((float)c-8.0f)*k, (15.0f-(float)r)*k, k, col, 255);
        }
        view_stand_end();
    }
}

void view_lights_range(int*tx0,int*ty0,int*tx1,int*ty1){
    float a,b,c,d,e;
    view_to_world(0,0,&a,&b); view_to_world(SCR_W,SCR_H,&e,&d); view_to_world(SCR_W,0,&c,&e);
    *tx0=(int)floorf(a/16)-1; *ty0=(int)floorf(b/16)-1; *tx1=(int)floorf(c/16)+1; *ty1=(int)floorf(d/16)+2;
}

/* ---- Graphic-novel ink pass: posterized cel tones, cross-hatched shadows, heavy contours ---- */
static float lumof(u32 c){ return (((c>>16)&255)*0.30f + ((c>>8)&255)*0.59f + (c&255)*0.11f)/255.0f; }
static u32 scalec(u32 c,float f){ return C3(clampi((int)(((c>>16)&255)*f),0,255),clampi((int)(((c>>8)&255)*f),0,255),clampi((int)((c&255)*f),0,255)); }
void gfx_inkify(u32*px,int w,int h,int outline,int hatch){
    static u32 tmp[64*64]; if(w*h>64*64) return;
    const u32 INK = C3(14,10,22);
    memcpy(tmp,px,(size_t)(w*h)*4);
    for(int y=0;y<h;y++) for(int x=0;x<w;x++){
        u32 c=tmp[y*w+x];
        if(c==0u){
            if(!outline) continue;
            int n=(x>0&&tmp[y*w+x-1])||(x+1<w&&tmp[y*w+x+1])||(y>0&&tmp[(y-1)*w+x])||(y+1<h&&tmp[(y+1)*w+x]);
            if(n) px[y*w+x]=INK;
            continue;
        }
        float l=lumof(c);
        u32 o = l<0.30f ? scalec(c,0.62f) : (l>0.62f ? scalec(c,1.12f) : c);   /* 3 cel bands */
        if(hatch && l<0.30f && ((x+y)%3)==0) o=INK;                            /* hatching */
        if(hatch && l<0.16f && ((x-y+64)%3)==0) o=INK;                         /* cross-hatch */
        if(outline){
            u32 r = x+1<w ? tmp[y*w+x+1] : 0u, d = y+1<h ? tmp[(y+1)*w+x] : 0u;
            if((r && fabsf(lumof(r)-l)>0.30f) || (d && fabsf(lumof(d)-l)>0.30f)) o=scalec(o,0.45f);  /* contours */
        }
        px[y*w+x]=o;
    }
}
void view_stand_resume(void){ s_stand = 1; }
