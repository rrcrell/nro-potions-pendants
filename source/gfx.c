/* gfx.c - GBA Square-Enix Homage Software Renderer & Procedural Pixel-Art Generator
 *
 * Implements the 4-stage, 3-tier SALD Production Pipeline:
 *   Stage 1: SILHOUETTE (Tier 1 Thematic Principles -> Tier 2 GBA Ref Comparison -> Tier 3 Refinement)
 *   Stage 2: ANATOMY    (Tier 1 Thematic Principles -> Tier 2 GBA Ref Comparison -> Tier 3 Refinement)
 *   Stage 3: LIGHTING   (Tier 1 Thematic Principles -> Tier 2 GBA Ref Comparison -> Tier 3 Refinement)
 *   Stage 4: DETAIL     (Tier 1 Thematic Principles -> Tier 2 GBA Ref Comparison -> Tier 3 Refinement)
 *
 * Aesthetic Homage Principles (Sword of Mana / Final Fantasy Tactics Advance / FF6A):
 *   - 5-Tone Hue-Shifted Ramp Shader: zenith warm-gold highlight shift, midtone, core shadow
 *     cool-indigo shift, and ambient teal/jade bounce light on lower rims.
 *   - Bayer 2x2 Ordered Dither transitions on curved armor, scales, and organic forms.
 *   - Selective Colored Outlining ("selout"): upper/lit silhouettes outlined in deep hue-matched
 *     shadow tones rather than flat black; grounding dark ink reserved for lower weight-bearing edges.
 *   - Expressive Chibi-Heroic GBA Proportions (~1:2.2 head-to-body ratio on 24x24 canvas):
 *     * ORM: 5'6" scaled subaquatic hominid with a slim, almost childlike frame, wide attentive
 *       golden-amber eyes with white catchlights, iridescent teal dermal scales along brow/cheek/tail,
 *       and flowing ivory-and-indigo inquisitor robes + crimson stole layered over gleaming
 *       dihydroxyferric (Fe(OH)2) alloy chestplate & pauldrons; moves with the cautious, hunched,
 *       scanning poise of a timid inquisitor clutching his robe hem and hydraulic cleaver-axe.
 *     * HUL: Towering benthic diver-knight in riveted dihydroxyferric carapace, twin hydro-ballast
 *       shoulder tanks, glowing amber diving slit, and heavy two-handed hydraulic ram-maul.
 *     * GED: Pelagic mystic in sweeping nautilus-miter hood & kelp-silk vestments over alloy mail,
 *       luminous cyan eyes under shadow, and bioluminescent turbine conduit staff.
 *     * DON: Lithe reef-lancer scout with swept dorsal fin crest, articulated crimson half-cape,
 *       streamlined dihydroxyferric scale-mail, and rapid hydraulic harpoon lance.
 */
#include "pp.h"

#define COL_KEY   0x00000000u
#define MAX_SPR   48

u32    g_fb[SCR_W * SCR_H];
Sprite g_charSpr[NUM_CHARS][HERO_FRAMES];
Sprite g_charPortrait[NUM_CHARS];
Sprite g_enemySpr[NUM_ENEMY_TYPES];
Sprite g_bossSpr[NUM_BOSSES];
u32    g_tilePx[T_COUNT][4][16*16];
u32    g_tileMapColor[T_COUNT];

/* 5x7 compact bitmap font for ASCII 32..126 */
static const u8 s_font[95][5] = {
 {0x00,0x00,0x00,0x00,0x00},{0x00,0x00,0x5F,0x00,0x00},{0x00,0x07,0x00,0x07,0x00},{0x14,0x7F,0x14,0x7F,0x14},
 {0x24,0x2A,0x7F,0x2A,0x12},{0x23,0x13,0x08,0x64,0x62},{0x36,0x49,0x55,0x22,0x50},{0x00,0x05,0x03,0x00,0x00},
 {0x00,0x1C,0x22,0x41,0x00},{0x00,0x41,0x22,0x1C,0x00},{0x14,0x08,0x3E,0x08,0x14},{0x08,0x08,0x3E,0x08,0x08},
 {0x00,0x50,0x30,0x00,0x00},{0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x20,0x10,0x08,0x04,0x02},
 {0x3E,0x51,0x49,0x45,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},
 {0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
 {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E},{0x00,0x36,0x36,0x00,0x00},{0x00,0x56,0x36,0x00,0x00},
 {0x08,0x14,0x22,0x41,0x00},{0x14,0x14,0x14,0x14,0x14},{0x00,0x41,0x22,0x14,0x08},{0x02,0x01,0x51,0x09,0x06},
 {0x32,0x49,0x79,0x41,0x3E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},
 {0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},
 {0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},{0x7F,0x08,0x14,0x22,0x41},
 {0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
 {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},
 {0x01,0x01,0x7F,0x01,0x01},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},
 {0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43},{0x00,0x7F,0x41,0x41,0x00},
 {0x02,0x04,0x08,0x10,0x20},{0x00,0x41,0x41,0x7F,0x00},{0x04,0x02,0x01,0x02,0x04},{0x40,0x40,0x40,0x40,0x40},
 {0x00,0x01,0x02,0x04,0x00},{0x20,0x54,0x54,0x54,0x78},{0x7F,0x48,0x44,0x44,0x38},{0x38,0x44,0x44,0x44,0x20},
 {0x38,0x44,0x44,0x48,0x7F},{0x38,0x54,0x54,0x54,0x18},{0x08,0x7E,0x09,0x01,0x02},{0x0C,0x52,0x52,0x52,0x3E},
 {0x7F,0x08,0x04,0x04,0x78},{0x00,0x44,0x7D,0x40,0x00},{0x20,0x40,0x44,0x3D,0x00},{0x7F,0x10,0x28,0x44,0x00},
 {0x00,0x41,0x7F,0x40,0x00},{0x7C,0x04,0x18,0x04,0x78},{0x7C,0x08,0x04,0x04,0x78},{0x38,0x44,0x44,0x44,0x38},
 {0x7C,0x14,0x14,0x14,0x08},{0x08,0x14,0x14,0x18,0x7C},{0x7C,0x08,0x04,0x04,0x08},{0x48,0x54,0x54,0x54,0x20},
 {0x04,0x3F,0x44,0x40,0x20},{0x3C,0x40,0x40,0x20,0x7C},{0x1C,0x20,0x40,0x20,0x1C},{0x3C,0x40,0x30,0x40,0x3C},
 {0x44,0x28,0x10,0x28,0x44},{0x0C,0x50,0x50,0x50,0x3C},{0x44,0x64,0x54,0x4C,0x44},{0x00,0x08,0x36,0x41,0x00},
 {0x00,0x00,0x7F,0x00,0x00},{0x00,0x41,0x36,0x08,0x00},{0x08,0x04,0x08,0x10,0x08}
};

/* ============================================================================
 * COLOR & GBA SHADING UTILITIES
 * ============================================================================ */
static u32 col_mul(u32 c, float f){
    int r = clampi((int)(((c>>16)&255)*f),0,255);
    int g = clampi((int)(((c>>8)&255)*f),0,255);
    int b = clampi((int)((c&255)*f),0,255);
    return C3(r,g,b);
}
static u32 col_lerp(u32 a, u32 b, float t){
    int ar=(a>>16)&255, ag=(a>>8)&255, ab=a&255;
    int br=(b>>16)&255, bg=(b>>8)&255, bb=b&255;
    return C3((int)(ar+(br-ar)*t),(int)(ag+(bg-ag)*t),(int)(ab+(bb-ab)*t));
}

/* GBA Square-Enix 5-Tone Hue-Shifted Ramp:
 *   tone 0: Deep Selective Outline (shifted toward deep violet/indigo)
 *   tone 1: Core Shadow (cool indigo/cobalt shift)
 *   tone 2: Reflected Subaquatic Bounce Light (subtle jade/teal rim on lower edge)
 *   tone 3: True Local Midtone
 *   tone 4: Warm Sunlit Mid-Highlight
 *   tone 5: Specular Zenith Cluster Highlight (warm ivory-gold shift)
 */
typedef struct { u32 t[6]; } GbaRamp;

static GbaRamp gba_ramp(u32 base){
    GbaRamp r;
    int br=(base>>16)&255, bg=(base>>8)&255, bb=base&255;
    r.t[0] = C3(clampi(br*28/100 + 8, 0, 255),  clampi(bg*22/100 + 5, 0, 255),  clampi(bb*36/100 + 18, 0, 255));
    r.t[1] = C3(clampi(br*52/100 + 6, 0, 255),  clampi(bg*50/100 + 8, 0, 255),  clampi(bb*68/100 + 22, 0, 255));
    r.t[2] = C3(clampi(br*68/100 + 10, 0, 255), clampi(bg*78/100 + 18, 0, 255), clampi(bb*82/100 + 20, 0, 255));
    r.t[3] = base;
    r.t[4] = C3(clampi(br*118/100 + 18, 0, 255),clampi(bg*115/100 + 14, 0, 255),clampi(bb*106/100 + 6, 0, 255));
    r.t[5] = C3(clampi(br*135/100 + 42, 0, 255),clampi(bg*130/100 + 36, 0, 255),clampi(bb*115/100 + 20, 0, 255));
    return r;
}

/* Bayer 2x2 ordered dither matrix for GBA-authentic tone transitions */
static const int s_bayer2[2][2] = {{0, 2}, {3, 1}};

static u32 gba_sample_ramp(const GbaRamp *rm, float lum, int x, int y){
    float v = clampf(lum, 0.0f, 1.0f) * 3.99f;
    int idx = 1 + (int)v;
    float frac = v - (int)v;
    int thr = s_bayer2[y&1][x&1];
    if(frac * 4.0f > (float)thr && idx < 5) idx++;
    return rm->t[clampi(idx, 1, 5)];
}

/* ============================================================================
 * FRAMEBUFFER PRIMITIVES
 * ============================================================================ */
void gfx_clear(u32 col){
    for(int i=0;i<SCR_W*SCR_H;i++) g_fb[i]=col;
}
void gfx_pset(int x,int y,u32 col){
    if(g_pjOn){ view_pset(x,y,col,255); return; }
    if((unsigned)x<(unsigned)SCR_W && (unsigned)y<(unsigned)SCR_H) g_fb[y*SCR_W+x]=col;
}
void gfx_blend(int x,int y,u32 col,int alpha){
    if(g_pjOn){ view_pset(x,y,col,alpha); return; }
    if((unsigned)x>=(unsigned)SCR_W || (unsigned)y>=(unsigned)SCR_H || alpha<=0) return;
    if(alpha>=255){ g_fb[y*SCR_W+x]=col; return; }
    u32 d = g_fb[y*SCR_W+x];
    int sr=(col>>16)&255, sg=(col>>8)&255, sb=col&255;
    int dr=(d>>16)&255,   dg=(d>>8)&255,   db=d&255;
    int r = dr + ((sr-dr)*alpha>>8);
    int g = dg + ((sg-dg)*alpha>>8);
    int b = db + ((sb-db)*alpha>>8);
    g_fb[y*SCR_W+x]=C3(r,g,b);
}
void gfx_rect(int x,int y,int w,int h,u32 col){
    if(g_pjOn){ for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) view_pset(xx,yy,col,255); return; }
    int x0=clampi(x,0,SCR_W), y0=clampi(y,0,SCR_H);
    int x1=clampi(x+w,0,SCR_W), y1=clampi(y+h,0,SCR_H);
    for(int yy=y0;yy<y1;yy++){
        u32*row=&g_fb[yy*SCR_W];
        for(int xx=x0;xx<x1;xx++) row[xx]=col;
    }
}
void gfx_rect_a(int x,int y,int w,int h,u32 col,int alpha){
    if(g_pjOn){ for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) view_pset(xx,yy,col,alpha); return; }
    int x0=clampi(x,0,SCR_W), y0=clampi(y,0,SCR_H);
    int x1=clampi(x+w,0,SCR_W), y1=clampi(y+h,0,SCR_H);
    for(int yy=y0;yy<y1;yy++)
        for(int xx=x0;xx<x1;xx++) gfx_blend(xx,yy,col,alpha);
}
void gfx_frame(int x,int y,int w,int h,u32 col){
    gfx_rect(x,y,w,1,col);
    gfx_rect(x,y+h-1,w,1,col);
    gfx_rect(x,y,1,h,col);
    gfx_rect(x+w-1,y,1,h,col);
}

/* GBA Square-Enix Style Double-Beveled Window Panel (FFTA / Sword of Mana homage) */
void gfx_panel(int x,int y,int w,int h){
    int y0=clampi(y,0,SCR_H), y1=clampi(y+h,0,SCR_H);
    int x0=clampi(x,0,SCR_W), x1=clampi(x+w,0,SCR_W);
    for(int yy=y0;yy<y1;yy++){
        float t = (h>1) ? (float)(yy-y)/(float)(h-1) : 0.0f;
        u32 rowCol = col_lerp(C3(24,34,58), C3(12,18,34), t);
        for(int xx=x0;xx<x1;xx++) gfx_blend(xx,yy,rowCol,232);
    }
    gfx_frame(x,y,w,h,C3(12,10,22));
    if(w>4 && h>4){
        gfx_frame(x+1,y+1,w-2,h-2,C3(195,165,95));
        gfx_rect(x+2,y+1,w-4,1,C3(245,222,145));
        gfx_frame(x+2,y+2,w-4,h-4,C3(48,68,98));
        gfx_pset(x+2,y+2,C3(255,235,165)); gfx_pset(x+w-3,y+2,C3(255,235,165));
        gfx_pset(x+2,y+h-3,C3(215,180,105)); gfx_pset(x+w-3,y+h-3,C3(215,180,105));
    }
}

void gfx_bar(int x,int y,int w,int h,float pct,u32 fg,u32 bg){
    if(g_pjOn){
        int ox,oy; if(!view_flat_to_screen(x,y,&ox,&oy)) return;
        int sv=g_pjOn, st=view_standing(); g_pjOn=0; view_stand_end();
        gfx_bar(ox,oy,w,h,pct,fg,bg); g_pjOn=sv; if(st) view_stand_resume();
        return;
    }
    pct=clampf(pct,0.0f,1.0f);
    gfx_rect(x,y,w,h,bg);
    int fw=(int)(w*pct+0.5f);
    if(fw>0){
        gfx_rect(x,y,fw,h,fg);
        if(h>=3){
            gfx_rect(x,y,fw,1,col_mul(fg,1.38f));
            gfx_rect(x,y+h-1,fw,1,col_mul(fg,0.68f));
        }
    }
    gfx_frame(x-1,y-1,w+2,h+2,C3(18,16,28));
}
void gfx_line(int x0,int y0,int x1,int y1,u32 col){
    int dx=abs(x1-x0), sx=x0<x1?1:-1;
    int dy=-abs(y1-y0), sy=y0<y1?1:-1;
    int err=dx+dy;
    for(;;){
        gfx_pset(x0,y0,col);
        if(x0==x1 && y0==y1) break;
        int e2=2*err;
        if(e2>=dy){ err+=dy; x0+=sx; }
        if(e2<=dx){ err+=dx; y0+=sy; }
    }
}
void gfx_line_a(int x0,int y0,int x1,int y1,u32 col,int a){
    int dx=abs(x1-x0), sx=x0<x1?1:-1;
    int dy=-abs(y1-y0), sy=y0<y1?1:-1;
    int err=dx+dy;
    for(;;){
        gfx_blend(x0,y0,col,a);
        if(x0==x1 && y0==y1) break;
        int e2=2*err;
        if(e2>=dy){ err+=dy; x0+=sx; }
        if(e2<=dx){ err+=dx; y0+=sy; }
    }
}
void gfx_circle_a(int cx,int cy,int r,u32 col,int alpha){
    int r2=r*r;
    for(int dy=-r;dy<=r;dy++)
        for(int dx=-r;dx<=r;dx++)
            if(dx*dx+dy*dy<=r2) gfx_blend(cx+dx,cy+dy,col,alpha);
}
void gfx_ellipse_a(int cx,int cy,int rx,int ry,u32 col,int alpha){
    if(rx<=0||ry<=0) return;
    for(int dy=-ry;dy<=ry;dy++){
        float ny=(float)dy/(float)ry;
        for(int dx=-rx;dx<=rx;dx++){
            float nx=(float)dx/(float)rx;
            if(nx*nx+ny*ny<=1.0f) gfx_blend(cx+dx,cy+dy,col,alpha);
        }
    }
}
void gfx_ring(int cx,int cy,int r,u32 col,int alpha){
    int r1=(r-1)*(r-1), r2=(r+1)*(r+1);
    for(int dy=-r-1;dy<=r+1;dy++)
        for(int dx=-r-1;dx<=r+1;dx++){
            int d=dx*dx+dy*dy;
            if(d>=r1 && d<=r2) gfx_blend(cx+dx,cy+dy,col,alpha);
        }
}
void gfx_arc_a(int cx,int cy,float r0,float r1,float a0,float a1,u32 col,int alpha){
    int R=(int)ceilf(r1)+1;
    float r02=r0*r0, r12=r1*r1;
    float mid=(a0+a1)*0.5f, half=(a1-a0)*0.5f;
    float ch=cosf(half);
    float mx=cosf(mid), my=sinf(mid);
    for(int dy=-R;dy<=R;dy++)
        for(int dx=-R;dx<=R;dx++){
            float d2=(float)(dx*dx+dy*dy);
            if(d2<r02 || d2>r12 || d2<1.0f) continue;
            float inv=1.0f/sqrtf(d2);
            float dot=(dx*mx+dy*my)*inv;
            if(dot>=ch) gfx_blend(cx+dx,cy+dy,col,alpha);
        }
}
void gfx_quad_line_a(float x0,float y0,float ang,float len,float w,u32 col,int alpha){
    float halfw = w*0.5f;
    float ca=cosf(ang), sa=sinf(ang);
    int PX=g_pjOn?320:0;   /* projected: flat coords may lie off-screen */
    int minx=clampi((int)(fminf(x0,x0+ca*len)-halfw-2),-PX,SCR_W-1+PX);
    int maxx=clampi((int)(fmaxf(x0,x0+ca*len)+halfw+2),-PX,SCR_W-1+PX);
    int miny=clampi((int)(fminf(y0,y0+sa*len)-halfw-2),-PX,SCR_H-1+PX);
    int maxy=clampi((int)(fmaxf(y0,y0+sa*len)+halfw+2),-PX,SCR_H-1+PX);
    for(int y=miny;y<=maxy;y++)
        for(int x=minx;x<=maxx;x++){
            float rx=x-x0, ry=y-y0;
            float along = rx*ca + ry*sa;
            float perp  = fabsf(-rx*sa + ry*ca);
            if(along>=0.0f && along<=len && perp<=halfw)
                gfx_blend(x,y,col,alpha);
        }
}

int gfx_textw(const char*s){
    return s ? (int)strlen(s)*6 : 0;
}
int gfx_text(int x,int y,const char*s,u32 col){
    if(!s) return x;
    if(g_pjOn){   /* labels stay crisp: project the anchor, draw text flat on screen */
        int ox,oy; if(!view_flat_to_screen(x,y,&ox,&oy)) return x;
        int sv=g_pjOn, st=view_standing(); g_pjOn=0; view_stand_end();
        int r=gfx_text(ox,oy,s,col); g_pjOn=sv; if(st) view_stand_resume();
        return r;
    }
    int cx=x;
    for(;*s;s++){
        if(*s=='\n'){ y+=9; cx=x; continue; }
        int c = (unsigned char)*s;
        if(c<32 || c>126) c='?';
        const u8*gl = s_font[c-32];
        for(int colx=0;colx<5;colx++){
            u8 bits=gl[colx];
            for(int row=0;row<7;row++)
                if(bits&(1<<row)) gfx_pset(cx+colx,y+row,col);
        }
        cx+=6;
    }
    return cx;
}
int gfx_text_sh(int x,int y,const char*s,u32 col){
    gfx_text(x+1,y+1,s,C3(10,8,18));
    return gfx_text(x,y,s,col);
}
void gfx_textc(int cx,int y,const char*s,u32 col){
    int w=gfx_textw(s);
    gfx_text_sh(cx-w/2,y,s,col);
}
void gfx_text_wrap(int x,int y,int maxw,const char*s,u32 col){
    char line[128]; int lp=0, cx=0, maxc=maxw/6;
    if(maxc>120) maxc=120;
    while(*s){
        const char*w=s; int wl=0;
        while(w[wl] && w[wl]!=' ' && w[wl]!='\n') wl++;
        if(cx+wl>maxc && lp>0){
            line[lp]=0; gfx_text_sh(x,y,line,col); y+=9; lp=0; cx=0;
        }
        for(int i=0;i<wl && lp<126;i++){ line[lp++]=w[i]; cx++; }
        s+=wl;
        if(*s==' '){ if(lp<126){ line[lp++]=' '; cx++; } s++; }
        else if(*s=='\n'){ line[lp]=0; gfx_text_sh(x,y,line,col); y+=9; lp=0; cx=0; s++; }
    }
    if(lp>0){ line[lp]=0; gfx_text_sh(x,y,line,col); }
}

void gfx_draw_icon(int kind,int idx,int x,int y){
    u32 col = C3(180,220,250);
    if(kind==0) col = C3(240,190,90);
    else if(kind==1) col = C3(255,110,140);
    else if(kind==2) col = C3(110,235,255);
    gfx_rect(x,y,8,8,col_mul(col,0.4f));
    gfx_frame(x,y,8,8,col);
    gfx_rect(x+2+(idx&1),y+2,3,3,COL_WHITE);
}

void spr_draw(const Sprite*sp,int x,int y,int flipX,int scale,int flashWhite,int alpha){
    if(!sp || !sp->px) return;
    if(scale<1) scale=1;
    if(g_pjOn && !view_standing()){   /* auto-billboard around the sprite's foot */
        view_stand(x+sp->w*scale/2, y+sp->h*scale);
        spr_draw(sp,x,y,flipX,scale,flashWhite,alpha);
        view_stand_end(); return;
    }
    for(int sy=0;sy<sp->h;sy++){
        for(int sx=0;sx<sp->w;sx++){
            int ix = flipX ? (sp->w-1-sx) : sx;
            u32 c = sp->px[sy*sp->w+ix];
            if(c==COL_KEY) continue;
            if(flashWhite) c = COL_WHITE;
            for(int dy=0;dy<scale;dy++)
                for(int dx=0;dx<scale;dx++)
                    gfx_blend(x+sx*scale+dx, y+sy*scale+dy, c, alpha);
        }
    }
}

/* ============================================================================
 * SALD SPRITE CANVAS HELPERS
 * ============================================================================ */
static void sp_clear(Sprite*s,int w,int h){
    s->w=w; s->h=h;
    if(!s->px) s->px = (u32*)calloc((size_t)(w*h), sizeof(u32));
    for(int i=0;i<w*h;i++) s->px[i]=COL_KEY;
}
static void sp_put(Sprite*s,int x,int y,u32 c){
    if((unsigned)x<(unsigned)s->w && (unsigned)y<(unsigned)s->h) s->px[y*s->w+x]=c;
}
static void sp_rect(Sprite*s,int x,int y,int w,int h,u32 c){
    for(int dy=0;dy<h;dy++) for(int dx=0;dx<w;dx++) sp_put(s,x+dx,y+dy,c);
}

/* GBA 5-Tone Shaded Ellipsoid with Top-Left Directional Zenith Light & Lower Bounce Rim */
static void sp_gba_ell(Sprite*s,float cx,float cy,float rx,float ry,u32 base){
    GbaRamp rm = gba_ramp(base);
    int x0=(int)floorf(cx-rx-1), x1=(int)ceilf(cx+rx+1);
    int y0=(int)floorf(cy-ry-1), y1=(int)ceilf(cy+ry+1);
    for(int y=y0;y<=y1;y++) for(int x=x0;x<=x1;x++){
        float nx=(x-cx)/rx, ny=(y-cy)/ry;
        float d2 = nx*nx + ny*ny;
        if(d2 <= 1.0f){
            float nz = sqrtf(fmaxf(0.0f, 1.0f - d2));
            float ndotl = (-0.48f*nx - 0.62f*ny + 0.62f*nz);
            float lum = clampf(ndotl * 0.72f + 0.38f, 0.0f, 1.0f);
            if(ny > 0.55f && d2 > 0.60f && lum < 0.35f) lum = 0.28f;
            sp_put(s, x, y, gba_sample_ramp(&rm, lum, x, y));
        }
    }
}

/* Shaded capsule/limb segment between two points with GBA 5-tone ramp */
static void sp_gba_seg(Sprite*s,float x0,float y0,float x1,float y1,float rad,u32 base){
    GbaRamp rm = gba_ramp(base);
    int minx=(int)floorf(fminf(x0,x1)-rad-1), maxx=(int)ceilf(fmaxf(x0,x1)+rad+1);
    int miny=(int)floorf(fminf(y0,y1)-rad-1), maxy=(int)ceilf(fmaxf(y0,y1)+rad+1);
    float vx=x1-x0, vy=y1-y0, v2=vx*vx+vy*vy;
    for(int y=miny;y<=maxy;y++) for(int x=minx;x<=maxx;x++){
        float t = (v2>0.01f) ? clampf(((x-x0)*vx+(y-y0)*vy)/v2, 0.0f, 1.0f) : 0.0f;
        float px = x0 + vx*t, py = y0 + vy*t;
        float dx = (x-px)/rad, dy = (y-py)/rad;
        float d2 = dx*dx + dy*dy;
        if(d2 <= 1.0f){
            float nz = sqrtf(fmaxf(0.0f, 1.0f - d2));
            float lum = clampf((-0.45f*dx - 0.58f*dy + 0.65f*nz)*0.72f + 0.36f, 0.0f, 1.0f);
            sp_put(s, x, y, gba_sample_ramp(&rm, lum, x, y));
        }
    }
}

/* Selective Colored Outlining ("selout") */
static void sp_selout(Sprite*s){
    u32 tmp[MAX_SPR*MAX_SPR];
    for(int i=0;i<s->w*s->h;i++) tmp[i]=s->px[i];
    for(int y=0;y<s->h;y++) for(int x=0;x<s->w;x++){
        if(tmp[y*s->w+x]!=COL_KEY) continue;
        u32 nb = COL_KEY;
        if(y+1<s->h && tmp[(y+1)*s->w+x]!=COL_KEY) nb = tmp[(y+1)*s->w+x];
        else if(y>0 && tmp[(y-1)*s->w+x]!=COL_KEY) nb = tmp[(y-1)*s->w+x];
        else if(x+1<s->w && tmp[y*s->w+x+1]!=COL_KEY) nb = tmp[y*s->w+x+1];
        else if(x>0 && tmp[y*s->w+x-1]!=COL_KEY) nb = tmp[y*s->w+x-1];
        if(nb!=COL_KEY){
            if(y > (s->h*2)/3){
                s->px[y*s->w+x] = C3(16,11,24);
            } else {
                GbaRamp rm = gba_ramp(nb);
                s->px[y*s->w+x] = rm.t[0];
            }
        }
    }
}

/* ============================================================================
 * STAGE 1–4 SALD HERO SPRITES (24x24, 4 Frames per Character)
 *   frame 0: Idle / Attentive Poise
 *   frame 1: Left Stride / Timid Inquisitor Step
 *   frame 2: Right Stride / Cautious Gather
 *   frame 3: Hydraulic Strike / Pelagic Cast Pose
 * ============================================================================ */
static void build_hero(int ch, int frame){
    Sprite*s = &g_charSpr[ch][frame];
    sp_clear(s, 24, 24);

    if(ch == 0){
        /* ====================================================================
         * ORM — "the Timid Inquisitor"
         * Spec: 5'6" subaquatic hominid with scales and flowing robes over his
         * dihydroxyferric alloy armour, slim frame, attentive eyes, almost
         * childlike proportionally (~1:2.2 GBA head-to-body ratio), and movement
         * characteristics mimicking a timid inquisitor.
         * ==================================================================== */
        u32 cScale  = C3(82, 188, 185);  /* sea-teal hominid dermal scales */
        u32 cScaleHi= C3(155, 238, 228); /* iridescent scale catchlight */
        u32 cAlloy  = C3(148, 182, 202); /* dihydroxyferric Fe(OH)2 armour */
        u32 cRobe   = C3(212, 210, 232); /* flowing inquisitor outer surcoat/robe */
        u32 cRobeIn = C3(62,  74, 132);  /* deep indigo under-robe lining */
        u32 cStole  = C3(188, 52,  68);  /* inquisitor crimson stole & seal */
        u32 cGold   = C3(242, 196, 78);  /* brass trim & attentive amber iris */

        int hunchY = (frame==1 || frame==2) ? 1 : 0;
        int stepL  = (frame==1) ? -1 : (frame==2 ? 1 : 0);
        int stepR  = -stepL;
        int eyeShift = (frame==2) ? 0 : 1;

        /* Small scaled subaquatic tail peeking behind flowing robe hem */
        sp_gba_seg(s, 7, 18, 4, 19 - (frame&1), 1.4f, cScale);
        sp_put(s, 4, 18 - (frame&1), cScaleHi);

        /* Slim alloy-greaved legs & timid pigeon-toed boots beneath robe */
        sp_gba_seg(s, 10, 18, 9 + stepL, 21, 1.4f, cAlloy);
        sp_gba_seg(s, 13, 18, 14 + stepR, 21, 1.4f, cAlloy);
        sp_rect(s, 8 + stepL, 21, 3, 2, C3(68, 84, 102));
        sp_rect(s, 13 + stepR, 21, 3, 2, C3(68, 84, 102));

        /* Flowing inquisitor under-robe & flared outer robe skirt with dynamic wave */
        int flare = (frame==1) ? -1 : (frame==2 ? 1 : 0);
        sp_gba_ell(s, 11.5f + flare*0.4f, 16.8f, 5.2f, 3.8f, cRobeIn);
        sp_gba_ell(s, 11.5f + flare*0.3f, 15.2f + hunchY*0.5f, 4.6f, 4.2f, cRobe);

        /* Dihydroxyferric (Fe(OH)2) alloy breastplate & pauldrons visible under parted robe */
        sp_gba_ell(s, 11.8f, 13.0f + hunchY, 3.4f, 3.0f, cAlloy);
        sp_put(s, 11, 12+hunchY, C3(235, 248, 255));
        sp_put(s, 12, 13+hunchY, C3(210, 232, 245));
        /* Flowing robe lapels & shoulder mantle draped over the alloy armour */
        sp_gba_seg(s, 8.5f, 11.0f+hunchY, 8.0f+flare*0.5f, 18.5f, 1.6f, cRobe);
        sp_gba_seg(s, 14.5f, 11.0f+hunchY, 15.0f+flare*0.5f, 18.5f, 1.5f, cRobe);
        /* Alloy pauldrons peeking at shoulders */
        sp_gba_ell(s, 8.2f, 11.5f+hunchY, 1.8f, 1.5f, cAlloy);
        sp_gba_ell(s, 15.0f, 11.5f+hunchY, 1.8f, 1.5f, cAlloy);

        /* Crimson Inquisitor stole & brass-gold hydro-inquisition seal */
        sp_rect(s, 10, 11+hunchY, 1, 7, cStole);
        sp_rect(s, 13, 11+hunchY, 1, 7, cStole);
        sp_put(s, 10, 18+hunchY, cGold);
        sp_put(s, 13, 18+hunchY, cGold);
        sp_put(s, 11, 12+hunchY, cGold);
        sp_put(s, 12, 12+hunchY, cGold);

        /* Childlike GBA-proportioned scaled hominid head (slightly tilted forward) */
        sp_gba_ell(s, 11.8f, 7.0f+hunchY, 4.6f, 4.3f, cScale);
        sp_put(s, 9,  4+hunchY, cScaleHi);
        sp_put(s, 11, 4+hunchY, cScaleHi);
        sp_put(s, 13, 4+hunchY, cScaleHi);
        sp_put(s, 8,  7+hunchY, cScaleHi);
        sp_put(s, 15, 8+hunchY, C3(52, 140, 148));
        /* Small subaquatic lateral fin-ears */
        sp_put(s, 7,  6+hunchY, cScaleHi);
        sp_put(s, 6,  7+hunchY, cScale);
        sp_put(s, 16, 6+hunchY, cScaleHi);
        /* Short inquisitor cowl/circlet resting on crown */
        sp_gba_seg(s, 8.5f, 3.5f+hunchY, 14.5f, 3.5f+hunchY, 1.3f, cRobe);
        sp_put(s, 11, 3+hunchY, cGold);
        sp_put(s, 12, 3+hunchY, cStole);

        /* Wide, attentive, almost childlike golden-amber eyes with bright white catchlights */
        sp_rect(s, 9+eyeShift, 6+hunchY, 2, 3, C3(26, 22, 38));
        sp_put(s, 9+eyeShift, 6+hunchY, COL_WHITE);
        sp_put(s, 10+eyeShift, 7+hunchY, cGold);
        sp_put(s, 9+eyeShift, 8+hunchY, C3(210,150,45));

        sp_rect(s, 13+eyeShift, 6+hunchY, 2, 3, C3(26, 22, 38));
        sp_put(s, 13+eyeShift, 6+hunchY, COL_WHITE);
        sp_put(s, 14+eyeShift, 7+hunchY, cGold);
        sp_put(s, 13+eyeShift, 8+hunchY, C3(210,150,45));

        /* Timid left hand nervously clutching the crimson stole / robe chest */
        sp_put(s, 9, 13+hunchY, cScale);
        sp_put(s, 10, 13+hunchY, cScaleHi);

        /* Pressured Hydraulic Cleaver-Axe in right hand */
        if(frame != 3){
            int wy = hunchY;
            for(int y=6+wy;y<=19+wy;y++) sp_put(s, 18, y, C3(145, 115, 68));
            sp_put(s, 17, 13+wy, cScale);
            sp_rect(s, 17, 9+wy, 2, 3, cAlloy);
            sp_put(s, 17, 10+wy, C3(95, 240, 255));
            sp_gba_ell(s, 20.2f, 9.5f+wy, 2.2f, 3.6f, cAlloy);
            for(int by=7+wy;by<=12+wy;by++) sp_put(s, 21, by, C3(235, 250, 255));
        } else {
            sp_gba_seg(s, 15, 12, 20, 10, 1.3f, cScale);
            for(int x=14;x<=22;x++) sp_put(s, x, 11, C3(155, 120, 72));
            sp_gba_ell(s, 20.5f, 13.0f, 2.5f, 3.8f, cAlloy);
            sp_put(s, 20, 10, C3(95, 245, 255));
            sp_put(s, 22, 12, COL_WHITE);
            sp_put(s, 22, 13, COL_WHITE);
            sp_put(s, 22, 14, C3(150, 245, 255));
        }

        sp_selout(s);
        return;
    }

    if(ch == 1){
        /* HUL — "the Abyssal Piston" */
        u32 cArmor = C3(68, 142, 118);
        u32 cHelm  = C3(96, 132, 144);
        u32 cBrass = C3(242, 185, 68);
        u32 cSteel = C3(155, 185, 198);
        int bob = (frame==1 || frame==2) ? 1 : 0;
        int stL = (frame==1) ? -2 : (frame==2 ? 1 : 0);
        int stR = -stL;

        sp_gba_seg(s, 9, 17, 8+stL, 21, 2.0f, cHelm);
        sp_gba_seg(s, 14, 17, 15+stR, 21, 2.0f, cHelm);
        sp_rect(s, 7+stL, 21, 4, 2, cBrass);
        sp_rect(s, 13+stR, 21, 4, 2, cBrass);

        sp_gba_ell(s, 6.5f, 11.0f+bob, 2.2f, 4.2f, cBrass);
        sp_gba_ell(s, 16.5f, 11.0f+bob, 2.2f, 4.2f, cBrass);

        sp_gba_ell(s, 11.5f, 13.5f+bob, 6.2f, 5.0f, cArmor);
        sp_gba_ell(s, 7.0f, 11.5f+bob, 2.6f, 2.4f, cSteel);
        sp_gba_ell(s, 16.0f, 11.5f+bob, 2.6f, 2.4f, cSteel);
        sp_put(s, 9, 13+bob, cBrass); sp_put(s, 14, 13+bob, cBrass);
        sp_rect(s, 11, 13+bob, 2, 2, C3(95, 240, 255));

        sp_gba_ell(s, 11.5f, 6.8f+bob, 4.8f, 4.2f, cHelm);
        sp_rect(s, 9, 6+bob, 6, 2, C3(38, 24, 18));
        sp_rect(s, 10, 6+bob, 5, 2, cBrass);
        sp_put(s, 11, 6+bob, COL_WHITE);
        sp_put(s, 12, 6+bob, C3(255, 240, 150));

        if(frame != 3){
            for(int y=4+bob;y<=20+bob;y++) sp_put(s, 19, y, C3(135, 105, 62));
            sp_gba_ell(s, 19.5f, 6.5f+bob, 3.2f, 3.0f, cSteel);
            sp_rect(s, 18, 6+bob, 4, 2, cBrass);
            sp_put(s, 21, 5+bob, COL_WHITE);
        } else {
            for(int x=12;x<=21;x++) sp_put(s, x, 13, C3(135, 105, 62));
            sp_gba_ell(s, 20.0f, 15.5f, 3.4f, 3.2f, cSteel);
            sp_rect(s, 19, 15, 3, 2, C3(255, 220, 95));
        }

        sp_selout(s);
        return;
    }

    if(ch == 2){
        /* GED — "the Pelagic Conduit" */
        u32 cRobe = C3(76, 92, 182);
        u32 cSilk = C3(222, 236, 244);
        u32 cGlow = C3(95, 245, 225);
        u32 cAlloy= C3(145, 175, 195);
        int floatY = (frame==1) ? -1 : (frame==2 ? 1 : 0);

        sp_gba_ell(s, 11.5f, 16.5f+floatY*0.5f, 5.4f, 4.8f, cRobe);
        sp_gba_ell(s, 11.5f, 14.0f+floatY*0.5f, 4.0f, 3.8f, cSilk);
        sp_gba_ell(s, 11.5f, 11.5f+floatY, 3.6f, 2.0f, cAlloy);
        sp_rect(s, 9, 15+floatY, 6, 1, cGlow);

        sp_gba_ell(s, 11.5f, 6.5f+floatY, 4.6f, 4.4f, cRobe);
        sp_gba_seg(s, 9.0f, 4.0f+floatY, 13.5f, 2.5f+floatY, 1.5f, cSilk);
        sp_rect(s, 9, 6+floatY, 6, 3, C3(20, 22, 42));
        sp_put(s, 10, 7+floatY, COL_WHITE);
        sp_put(s, 11, 7+floatY, cGlow);
        sp_put(s, 13, 7+floatY, COL_WHITE);
        sp_put(s, 14, 7+floatY, cGlow);

        int sx = (frame==3) ? 20 : 18;
        for(int y=4+floatY;y<=21;y++) sp_put(s, sx, y, cAlloy);
        sp_gba_ell(s, (float)sx, 5.0f+floatY, 2.6f, 2.6f, cGlow);
        sp_put(s, sx, 4+floatY, COL_WHITE);
        sp_put(s, sx-1, 5+floatY, COL_WHITE);

        sp_selout(s);
        return;
    }

    /* DON — "the Reef-Lancer" */
    u32 cMail  = C3(42, 172, 162);
    u32 cScale = C3(140, 210, 198);
    u32 cCape  = C3(242, 108, 76);
    u32 cSpear = C3(205, 228, 235);
    int lean = (frame==1 || frame==3) ? 1 : 0;
    int stL  = (frame==1) ? -2 : (frame==2 ? 2 : 0);

    sp_gba_seg(s, 9.0f, 11.0f, 5.5f - (frame&1), 18.0f, 2.2f, cCape);
    sp_gba_seg(s, 10, 17, 9+stL, 21, 1.4f, C3(58, 98, 114));
    sp_gba_seg(s, 13, 17, 14-stL, 21, 1.4f, C3(58, 98, 114));
    sp_rect(s, 8+stL, 21, 3, 2, cCape);
    sp_rect(s, 13-stL, 21, 3, 2, cCape);

    sp_gba_ell(s, 11.5f+lean*0.5f, 13.5f, 3.8f, 3.8f, cMail);
    sp_put(s, 11, 12, C3(195, 248, 240));
    sp_put(s, 12, 14, C3(195, 248, 240));

    sp_gba_ell(s, 12.0f+lean*0.5f, 6.8f, 4.2f, 3.9f, cScale);
    sp_gba_seg(s, 8.0f, 3.5f, 14.5f, 2.5f, 1.4f, cMail);
    sp_put(s, 10, 2, cCape);
    sp_rect(s, 10+lean, 6, 2, 2, C3(24, 22, 36));
    sp_put(s, 10+lean, 6, COL_WHITE);
    sp_put(s, 11+lean, 7, cCape);
    sp_rect(s, 13+lean, 6, 2, 2, C3(24, 22, 36));
    sp_put(s, 13+lean, 6, COL_WHITE);
    sp_put(s, 14+lean, 7, cCape);

    if(frame != 3){
        for(int x=6;x<=21;x++) sp_put(s, x, 14, C3(130, 155, 168));
        sp_gba_seg(s, 18, 14, 22, 14, 1.4f, cSpear);
        sp_put(s, 22, 14, COL_WHITE);
    } else {
        for(int x=8;x<=22;x++) sp_put(s, x, 12, cSpear);
        sp_put(s, 23, 12, COL_WHITE);
        sp_put(s, 21, 11, C3(120, 255, 220));
        sp_put(s, 21, 13, C3(120, 255, 220));
    }

    sp_selout(s);
}

/* ============================================================================
 * GBA SQUARE-ENIX 32x32 CHARACTER PORTRAITS (For CharSelect, PartyUp, & HUD)
 * ============================================================================ */
static void build_portrait(int ch){
    Sprite*s = &g_charPortrait[ch];
    sp_clear(s, 32, 32);

    for(int y=1;y<31;y++) for(int x=1;x<31;x++){
        u32 bg = col_lerp(C3(28, 46, 78), C3(14, 22, 42), (float)y/30.0f);
        sp_put(s, x, y, bg);
    }

    if(ch == 0){
        u32 cScale   = C3(82, 188, 185);
        u32 cScaleHi = C3(165, 245, 235);
        u32 cAlloy   = C3(148, 184, 206);
        u32 cRobe    = C3(215, 214, 235);
        u32 cStole   = C3(192, 54, 70);
        u32 cGold    = C3(245, 200, 78);

        sp_gba_ell(s, 16.0f, 27.0f, 11.5f, 6.5f, cRobe);
        sp_gba_ell(s, 16.0f, 26.5f, 6.5f, 5.5f, cAlloy);
        sp_put(s, 14, 24, COL_WHITE); sp_put(s, 15, 25, C3(215, 238, 250));
        sp_gba_seg(s, 10.0f, 20.0f, 8.0f, 30.0f, 2.6f, cRobe);
        sp_gba_seg(s, 22.0f, 20.0f, 24.0f, 30.0f, 2.6f, cRobe);
        sp_rect(s, 12, 21, 2, 9, cStole);
        sp_rect(s, 18, 21, 2, 9, cStole);
        sp_rect(s, 15, 22, 2, 2, cGold);

        sp_gba_seg(s, 6.0f, 13.0f, 9.0f, 15.0f, 1.6f, cScale);
        sp_gba_seg(s, 26.0f, 13.0f, 23.0f, 15.0f, 1.6f, cScale);
        sp_gba_ell(s, 16.0f, 13.5f, 7.5f, 7.2f, cScale);
        sp_put(s, 13, 9, cScaleHi); sp_put(s, 16, 8, cScaleHi); sp_put(s, 19, 9, cScaleHi);
        sp_put(s, 15, 10, cScaleHi); sp_put(s, 17, 10, cScaleHi);
        sp_put(s, 10, 15, cScaleHi); sp_put(s, 22, 15, cScaleHi);

        sp_gba_seg(s, 10.0f, 7.5f, 22.0f, 7.5f, 2.0f, cRobe);
        sp_rect(s, 15, 6, 2, 3, cGold);
        sp_put(s, 16, 7, cStole);

        sp_rect(s, 11, 12, 3, 4, C3(20, 18, 32));
        sp_rect(s, 12, 13, 2, 3, cGold);
        sp_put(s, 11, 12, COL_WHITE); sp_put(s, 12, 12, COL_WHITE);
        sp_put(s, 13, 15, C3(255, 235, 150));

        sp_rect(s, 18, 12, 3, 4, C3(20, 18, 32));
        sp_rect(s, 19, 13, 2, 3, cGold);
        sp_put(s, 18, 12, COL_WHITE); sp_put(s, 19, 12, COL_WHITE);
        sp_put(s, 20, 15, C3(255, 235, 150));

        sp_rect(s, 15, 18, 2, 1, C3(42, 110, 118));
        sp_gba_ell(s, 26.0f, 19.0f, 2.5f, 4.0f, cAlloy);
        sp_put(s, 25, 19, C3(95, 245, 255));
    } else if(ch == 1){
        sp_gba_ell(s, 16.0f, 26.0f, 12.0f, 7.0f, C3(68, 142, 118));
        sp_gba_ell(s, 7.0f, 18.0f, 3.2f, 6.0f, C3(242, 185, 68));
        sp_gba_ell(s, 25.0f, 18.0f, 3.2f, 6.0f, C3(242, 185, 68));
        sp_gba_ell(s, 16.0f, 14.0f, 8.2f, 7.8f, C3(96, 132, 144));
        sp_rect(s, 10, 12, 12, 4, C3(36, 22, 18));
        sp_rect(s, 11, 13, 10, 2, C3(248, 192, 68));
        sp_rect(s, 12, 13, 3, 1, COL_WHITE);
    } else if(ch == 2){
        sp_gba_ell(s, 16.0f, 26.5f, 11.0f, 6.5f, C3(76, 92, 182));
        sp_gba_ell(s, 16.0f, 24.0f, 7.5f, 4.5f, C3(222, 236, 244));
        sp_gba_ell(s, 16.0f, 13.5f, 8.0f, 7.5f, C3(76, 92, 182));
        sp_gba_seg(s, 11.0f, 8.0f, 20.0f, 6.0f, 2.2f, C3(222, 236, 244));
        sp_rect(s, 11, 12, 10, 6, C3(18, 20, 38));
        sp_rect(s, 12, 14, 3, 2, C3(95, 245, 225));
        sp_put(s, 12, 14, COL_WHITE);
        sp_rect(s, 17, 14, 3, 2, C3(95, 245, 225));
        sp_put(s, 17, 14, COL_WHITE);
        sp_gba_ell(s, 26.0f, 12.0f, 3.0f, 3.0f, C3(95, 245, 225));
    } else {
        sp_gba_ell(s, 16.0f, 26.5f, 11.0f, 6.0f, C3(42, 172, 162));
        sp_gba_seg(s, 8.0f, 21.0f, 24.0f, 27.0f, 3.0f, C3(242, 108, 76));
        sp_gba_ell(s, 16.0f, 14.0f, 7.2f, 6.8f, C3(140, 210, 198));
        sp_gba_seg(s, 10.0f, 7.5f, 21.0f, 5.5f, 2.2f, C3(42, 172, 162));
        sp_rect(s, 11, 13, 3, 3, C3(24, 22, 36));
        sp_put(s, 11, 13, COL_WHITE); sp_put(s, 12, 14, C3(242, 108, 76));
        sp_rect(s, 18, 13, 3, 3, C3(24, 22, 36));
        sp_put(s, 18, 13, COL_WHITE); sp_put(s, 19, 14, C3(242, 108, 76));
    }

    for(int i=0;i<32;i++){
        sp_put(s,i,0,C3(18,14,28)); sp_put(s,i,31,C3(18,14,28));
        sp_put(s,0,i,C3(18,14,28)); sp_put(s,31,i,C3(18,14,28));
    }
    for(int i=1;i<31;i++){
        sp_put(s,i,1,C3(235,205,120)); sp_put(s,i,30,C3(150,120,65));
        sp_put(s,1,i,C3(215,185,105)); sp_put(s,30,i,C3(150,120,65));
    }
}

/* ============================================================================
 * SALD ENEMY & WORLD BOSS SPRITE GENERATOR (47 Varieties + 17 World Bosses)
 * ============================================================================ */
static void draw_arch(Sprite*s,int arch,u32 c1,u32 c2,u32 eye,int boss){
    int w=s->w, h=s->h;
    float cx=w*0.5f, cy=h*0.52f;
    float sc = w/20.0f;
    switch(arch){
    case AR_RAPTOR:
        sp_gba_seg(s, cx-4*sc, cy+1*sc, cx-8*sc, cy-2*sc, 1.6f*sc, c2);
        sp_gba_ell(s, cx-1*sc, cy+1*sc, 4.6f*sc, 3.2f*sc, c1);
        sp_gba_ell(s, cx,      cy,      3.0f*sc, 1.8f*sc, c2);
        sp_gba_ell(s, cx+4*sc, cy-3*sc, 3.2f*sc, 2.4f*sc, c1);
        sp_gba_seg(s, cx+2*sc, cy-5*sc, cx+5*sc, cy-6*sc, 1.1f*sc, c2);
        sp_gba_seg(s, cx-2*sc, cy+4*sc, cx-3*sc, cy+7*sc, 1.2f*sc, c2);
        sp_gba_seg(s, cx+2*sc, cy+4*sc, cx+3*sc, cy+7*sc, 1.2f*sc, c2);
        sp_put(s,(int)(cx+5*sc),(int)(cy-3*sc),eye);
        sp_put(s,(int)(cx+5*sc)-1,(int)(cy-3*sc)-1,COL_WHITE);
        break;
    case AR_BEETLE:
        sp_gba_ell(s, cx-1*sc, cy+1*sc, 5.2f*sc, 4.0f*sc, c1);
        sp_gba_ell(s, cx-1*sc, cy,      3.8f*sc, 2.6f*sc, c2);
        sp_gba_seg(s, cx+3*sc, cy,      cx+7*sc, cy-2*sc, 1.3f*sc, c2);
        for(int i=-1;i<=1;i++)
            sp_gba_seg(s, cx+i*2.5f*sc, cy+3*sc, cx+i*3.5f*sc, cy+7*sc, 1.0f*sc, c1);
        sp_put(s,(int)(cx+4*sc),(int)(cy),eye);
        break;
    case AR_SLIME:
        sp_gba_ell(s, cx,      cy+2*sc, 6.2f*sc, 4.6f*sc, c1);
        sp_gba_ell(s, cx-1*sc, cy,      4.0f*sc, 2.8f*sc, c2);
        sp_gba_ell(s, cx-2*sc, cy-1*sc, 1.5f*sc, 1.2f*sc, COL_WHITE);
        sp_put(s,(int)(cx-2*sc),(int)(cy+1*sc),eye);
        sp_put(s,(int)(cx+2*sc),(int)(cy+1*sc),eye);
        break;
    case AR_BIRD:
    case AR_BAT:
        sp_gba_ell(s, cx-5*sc, cy-1*sc, 3.8f*sc, 2.2f*sc, c2);
        sp_gba_ell(s, cx+5*sc, cy-1*sc, 3.8f*sc, 2.2f*sc, c2);
        sp_gba_ell(s, cx,      cy,      3.6f*sc, 3.6f*sc, c1);
        sp_gba_seg(s, cx+2*sc, cy-2*sc, cx+5*sc, cy-1*sc, 1.3f*sc, C3(250,210,80));
        sp_put(s,(int)(cx+1*sc),(int)(cy-2*sc),eye);
        break;
    case AR_BEAST:
        sp_gba_ell(s, cx-1*sc, cy+1*sc, 5.6f*sc, 3.8f*sc, c1);
        sp_gba_ell(s, cx+4*sc, cy-1*sc, 3.6f*sc, 3.2f*sc, c2);
        sp_gba_seg(s, cx+6*sc, cy+1*sc, cx+8*sc, cy+4*sc, 1.2f*sc, COL_WHITE);
        sp_put(s,(int)(cx+5*sc),(int)(cy-2*sc),eye);
        break;
    case AR_PLANT:
        sp_gba_ell(s, cx,      cy+3*sc, 4.2f*sc, 3.2f*sc, c1);
        sp_gba_ell(s, cx-3*sc, cy-1*sc, 2.8f*sc, 2.4f*sc, c2);
        sp_gba_ell(s, cx+3*sc, cy-1*sc, 2.8f*sc, 2.4f*sc, c2);
        sp_gba_ell(s, cx,      cy-2*sc, 3.6f*sc, 3.2f*sc, c2);
        sp_put(s,(int)(cx-1*sc),(int)(cy-2*sc),eye);
        sp_put(s,(int)(cx+1*sc),(int)(cy-2*sc),eye);
        break;
    case AR_SERPENT:
        sp_gba_ell(s, cx-3*sc, cy+3*sc, 4.2f*sc, 2.6f*sc, c1);
        sp_gba_ell(s, cx+1*sc, cy,      3.6f*sc, 3.2f*sc, c2);
        sp_gba_ell(s, cx+3*sc, cy-4*sc, 3.2f*sc, 2.4f*sc, c1);
        sp_put(s,(int)(cx+4*sc),(int)(cy-4*sc),eye);
        break;
    case AR_GOLEM:
        sp_gba_ell(s, cx,      cy,      6.0f*sc, 5.2f*sc, c1);
        sp_gba_ell(s, cx-6*sc, cy+1*sc, 2.4f*sc, 3.8f*sc, c2);
        sp_gba_ell(s, cx+6*sc, cy+1*sc, 2.4f*sc, 3.8f*sc, c2);
        sp_gba_ell(s, cx,      cy,      2.5f*sc, 2.2f*sc, c2);
        sp_put(s,(int)(cx-2*sc),(int)(cy-2*sc),eye);
        sp_put(s,(int)(cx+2*sc),(int)(cy-2*sc),eye);
        break;
    case AR_CAVEMAN:
        sp_gba_ell(s, cx,      cy+2*sc, 3.6f*sc, 4.2f*sc, c1);
        sp_gba_ell(s, cx,      cy-2*sc, 4.6f*sc, 4.2f*sc, c2);
        sp_gba_seg(s, cx-3*sc, cy-5*sc, cx+3*sc, cy-5*sc, 1.4f*sc, c1);
        sp_put(s,(int)(cx-2*sc),(int)(cy-2*sc),eye);
        sp_put(s,(int)(cx+2*sc),(int)(cy-2*sc),eye);
        break;
    case AR_CRAB:
        sp_gba_ell(s, cx,      cy+1*sc, 5.6f*sc, 3.8f*sc, c1);
        sp_gba_ell(s, cx-6*sc, cy-2*sc, 2.8f*sc, 2.4f*sc, c2);
        sp_gba_ell(s, cx+6*sc, cy-2*sc, 2.8f*sc, 2.4f*sc, c2);
        sp_put(s,(int)(cx-2*sc),(int)(cy-3*sc),eye);
        sp_put(s,(int)(cx+2*sc),(int)(cy-3*sc),eye);
        break;
    case AR_DRAKKIN: /* upright dragon-lizardman: horned head, frill, wings, tail, spear */
        sp_gba_ell(s, cx-6*sc, cy-3*sc, 3.6f*sc, 2.4f*sc, c2);              /* far wing */
        sp_gba_seg(s, cx-2*sc, cy+4*sc, cx-7*sc, cy+7*sc, 1.4f*sc, c2);    /* tail */
        sp_gba_seg(s, cx-1*sc, cy+4*sc, cx-2*sc, cy+8*sc, 1.3f*sc, c2);    /* legs */
        sp_gba_seg(s, cx+2*sc, cy+4*sc, cx+3*sc, cy+8*sc, 1.3f*sc, c2);
        sp_gba_ell(s, cx,      cy+1*sc, 3.2f*sc, 4.4f*sc, c1);              /* torso */
        sp_gba_ell(s, cx,      cy+2*sc, 1.8f*sc, 2.8f*sc, eye);             /* belly scutes */
        sp_gba_ell(s, cx+1*sc, cy-5*sc, 2.8f*sc, 2.2f*sc, c1);              /* head */
        sp_gba_seg(s, cx+2*sc, cy-5*sc, cx+5*sc, cy-4*sc, 1.1f*sc, c1);    /* snout */
        sp_gba_seg(s, cx-1*sc, cy-6*sc, cx-4*sc, cy-9*sc, 0.7f*sc, C3(240,230,200)); /* horns */
        sp_gba_seg(s, cx+1*sc, cy-7*sc, cx-1*sc, cy-9.5f*sc, 0.7f*sc, C3(240,230,200));
        sp_gba_ell(s, cx+5*sc, cy-2*sc, 3.4f*sc, 2.2f*sc, c2);              /* near wing */
        sp_gba_seg(s, cx+6*sc, cy+6*sc, cx+7*sc, cy-8*sc, 0.6f*sc, C3(200,205,215)); /* spear */
        sp_put(s,(int)(cx+7*sc),(int)(cy-8*sc)-1,COL_WHITE);
        sp_put(s,(int)(cx+2*sc),(int)(cy-6*sc),eye);
        sp_put(s,(int)(cx+2*sc)-1,(int)(cy-6*sc)-1,COL_WHITE);
        break;
    case AR_SPIRIT:
    default:
        sp_gba_ell(s, cx, cy-1*sc, 4.6f*sc, 4.6f*sc, c1);
        sp_gba_ell(s, cx, cy+3*sc, 3.2f*sc, 2.8f*sc, c2);
        sp_put(s,(int)(cx-2*sc),(int)(cy-1*sc),eye);
        sp_put(s,(int)(cx+2*sc),(int)(cy-1*sc),eye);
        break;
    }
    if(boss){
        sp_gba_ell(s, cx, 6.0f, 7.0f, 2.8f, C3(250, 212, 78));
        sp_put(s, (int)cx-4, 4, COL_WHITE);
        sp_put(s, (int)cx,   3, COL_WHITE);
        sp_put(s, (int)cx+4, 4, COL_WHITE);
    }
    sp_selout(s);
}

/* ============================================================================
 * GBA SQUARE-ENIX TILE GENERATOR (16x16 with 5-Tone Cluster Shading & Dither)
 * ============================================================================ */
static u32 h_hash(int x,int y,int v){
    u32 n = (u32)x*374761393u + (u32)y*668265263u + (u32)v*1442695041u;
    n = (n^(n>>13))*1274126177u;
    return n^(n>>16);
}

static void gen_tile(int t, int v){
    u32*px = g_tilePx[t][v];
    u32 base = COL_KEY;
    switch(t){
    case T_ABYSS:   base=C3(18,52,102); break;
    case T_RIVER:   base=C3(36,108,168); break;
    case T_SHALLOW: base=C3(64,162,196); break;
    case T_SAND:    base=C3(218,194,126); break;
    case T_GRASS:   base=C3(58,142,68); break;
    case T_FERN:    base=C3(42,118,62); break;
    case T_LAVA:    base=C3(228,78,28); break;
    case T_CHASM:   base=C3(18,16,30); break;
    case T_ICE:     base=C3(155,216,245); break;
    case T_SNOW:    base=C3(216,230,242); break;
    case T_TAR:     base=C3(42,36,48); break;
    case T_MUD:     base=C3(98,74,52); break;
    case T_ASH:     base=C3(84,68,66); break;
    case T_FUNGUS:  base=C3(64,112,96); break;
    case T_DUNE:    base=C3(228,184,108); break;
    case T_STEPPE:  base=C3(148,154,78); break;
    case T_PATH:    base=C3(168,142,98); break;
    case T_DFLOOR:  base=C3(68,64,84); break;
    case T_DWALL:   base=C3(42,38,56); break;
    case T_DGATE_OPEN: base=C3(76,72,92); break;
    case T_HFLOOR:  base=C3(58,76,104); break;
    case T_HWALL:   base=C3(34,46,68); break;
    case T_HRUG:    base=C3(146,52,68); break;
    default:        base=COL_KEY; break;
    }
    if(v==0) g_tileMapColor[t] = (base==COL_KEY)? C3(80,150,80) : base;

    if(base!=COL_KEY){
        GbaRamp rm = gba_ramp(base);
        for(int y=0;y<16;y++) for(int x=0;x<16;x++){
            u32 h = h_hash(x,y,v+t*7);
            float lum = 0.50f + ((int)(h&15)-8)*0.022f;
            u32 c = gba_sample_ramp(&rm, lum, x, y);
            if(t==T_GRASS || t==T_FERN || t==T_STEPPE){
                if(((x+v*3)&7)==2 && ((y+v*5)&7)==3) c = rm.t[4];
                else if(((x+v*3)&7)==2 && ((y+v*5)&7)==4) c = rm.t[1];
            }
            if(t==T_SAND || t==T_DUNE){
                if(((y + (x>>2) + v)&3)==0) c = rm.t[4];
                else if(((y + (x>>2) + v)&3)==2) c = rm.t[2];
            }
            if(t==T_ABYSS || t==T_RIVER || t==T_SHALLOW || t==T_LAVA){
                if(((x+y+v*3)&7)==0) c = rm.t[5];
                else if(((x-y+v*2)&7)==3) c = rm.t[2];
            }
            if((t==T_DFLOOR || t==T_HFLOOR || t==T_PATH) && (x==0||y==0)){
                c = ((x+y)&1) ? rm.t[1] : rm.t[2];
            }
            if(t==T_DWALL || t==T_HWALL){
                if(y<3) c = rm.t[4];
                else if(y>13 || x==0 || x==15 || (y==8 && (x&7)==0)) c = rm.t[0];
            }
            px[y*16+x]=c;
        }
        return;
    }

    Sprite sp = {0}; sp_clear(&sp,16,16);
    switch(t){
    case T_TREE:
        sp_gba_seg(&sp, 8, 9, 8, 15, 2.2f, C3(118,78,44));
        sp_gba_ell(&sp, 8, 6, 6.2f, 5.4f, C3(38,128,54));
        sp_gba_ell(&sp, 6, 4, 4.0f, 3.4f, C3(78,182,78));
        break;
    case T_PINE:
        sp_gba_seg(&sp, 8, 11, 8, 15, 1.8f, C3(104,70,42));
        sp_gba_ell(&sp, 8, 9, 5.5f, 3.0f, C3(44,108,78));
        sp_gba_ell(&sp, 8, 5, 4.0f, 3.0f, C3(188,224,238));
        break;
    case T_DEADTREE:
        sp_gba_seg(&sp, 8, 6, 8, 15, 1.8f, C3(108,82,58));
        sp_gba_seg(&sp, 8, 9, 4, 5,  1.2f, C3(108,82,58));
        sp_gba_seg(&sp, 8, 8, 12, 4, 1.2f, C3(108,82,58));
        break;
    case T_MUSHROOM:
        sp_gba_seg(&sp, 8, 9, 8, 15, 2.0f, C3(215,205,185));
        sp_gba_ell(&sp, 8, 6, 5.8f, 3.8f, C3(165,75,215));
        sp_put(&sp, 6, 5, C3(120,255,220)); sp_put(&sp, 10, 6, C3(120,255,220));
        break;
    case T_ROCK:
    case T_MESA:
        sp_gba_ell(&sp, 8, 9, 6.2f, 5.0f, C3(124,128,140));
        sp_gba_ell(&sp, 6, 7, 3.5f, 2.6f, C3(168,174,186));
        break;
    case T_ICEROCK:
        sp_gba_ell(&sp, 8, 8, 5.2f, 6.0f, C3(115,215,250));
        sp_put(&sp, 7, 4, COL_WHITE); sp_put(&sp, 7, 5, COL_WHITE);
        break;
    case T_CORAL:
        sp_gba_ell(&sp, 8, 9, 5.6f, 4.8f, C3(242,102,128));
        sp_gba_ell(&sp, 6, 7, 3.0f, 3.0f, C3(255,168,120));
        break;
    case T_BONES:
        sp_gba_ell(&sp, 8, 10, 5.5f, 3.8f, C3(222,216,198));
        break;
    case T_TOTEM: /* T_INN */
        sp_gba_ell(&sp, 8, 10, 6.2f, 4.6f, C3(156,112,68));
        sp_gba_ell(&sp, 8, 5,  6.8f, 3.4f, C3(52,146,198));
        sp_rect(&sp, 7, 10, 3, 4, C3(255,218,108));
        sp_put(&sp, 13, 9, C3(255,240,150));
        break;
    case T_CHEST:
    case T_CHEST_OPEN:
        sp_gba_ell(&sp, 8, 10, 5.5f, 4.0f, C3(168,108,46));
        sp_rect(&sp, 3, 9, 10, 1, C3(245,208,78));
        sp_rect(&sp, 7, 9, 2, 3, C3(255,235,120));
        break;
    case T_LAIR:
    case T_DGATE:
        sp_gba_ell(&sp, 8, 8, 6.8f, 6.5f, C3(76,56,74));
        sp_gba_ell(&sp, 8, 9, 4.2f, 4.5f, C3(24,10,22));
        sp_put(&sp, 6, 5, C3(255,68,68)); sp_put(&sp, 10, 5, C3(255,68,68));
        break;
    case T_HERB0: case T_HERB1: case T_HERB2: case T_HERB3: {
        u32 hc[4]={C3(75,225,95),C3(250,115,45),C3(95,205,255),C3(185,115,245)};
        u32 c=hc[t-T_HERB0];
        sp_gba_seg(&sp, 8, 8, 8, 14, 1.2f, C3(48,138,58));
        sp_gba_ell(&sp, 8, 7, 3.8f, 3.2f, c);
        sp_put(&sp, 8, 6, COL_WHITE);
        break; }
    case T_ORE0: case T_ORE1: case T_ORE2: case T_ORE3: {
        u32 oc[4]={C3(245,185,55),C3(55,215,135),C3(225,55,75),C3(135,215,255)};
        u32 c=oc[t-T_ORE0];
        sp_gba_ell(&sp, 8, 10, 5.6f, 4.2f, C3(92,94,106));
        sp_gba_ell(&sp, 7, 8,  2.8f, 2.8f, c);
        sp_put(&sp, 6, 7, COL_WHITE);
        break; }
    case T_SPRING0: case T_SPRING1: case T_SPRING2: {
        u32 sc[3]={C3(250,75,115),C3(75,215,255),C3(215,155,255)};
        sp_gba_ell(&sp, 8, 9, 6.2f, 4.6f, C3(98,104,118));
        sp_gba_ell(&sp, 8, 9, 4.4f, 3.2f, sc[t-T_SPRING0]);
        sp_put(&sp, 7, 8, COL_WHITE);
        break; }
    case T_OHMITE:
        sp_gba_ell(&sp, 8, 10, 5.5f, 4.0f, C3(64,74,64));
        sp_gba_ell(&sp, 8, 7,  3.6f, 4.6f, C3(95,255,85));
        sp_put(&sp, 7, 5, COL_WHITE);
        break;
    case T_DEPLETED:
        sp_gba_ell(&sp, 8, 11, 4.5f, 2.8f, C3(78,76,82));
        break;
    case T_DTORCH:
        sp_gba_seg(&sp, 8, 7, 8, 14, 1.5f, C3(126,86,48));
        sp_gba_ell(&sp, 8, 5, 2.8f, 3.2f, C3(255,175,48));
        sp_put(&sp, 8, 4, COL_WHITE);
        break;
    case T_DEXIT: case T_DPORTAL: case T_HPORTAL:
        sp_gba_ell(&sp, 8, 8, 6.4f, 6.4f, C3(86,205,248));
        sp_gba_ell(&sp, 8, 8, 4.0f, 4.0f, C3(188,246,255));
        break;
    case T_HMONO:
        sp_gba_ell(&sp, 8, 8, 4.6f, 6.6f, C3(112,92,168));
        sp_rect(&sp, 7, 4, 2, 8, C3(195,165,255));
        break;
    case T_HSKILL:
        sp_gba_ell(&sp, 8, 8, 4.8f, 6.4f, C3(168,112,64));
        sp_gba_ell(&sp, 8, 5, 3.0f, 2.6f, C3(95,235,255));
        break;
    case T_HFORGE:
        sp_gba_ell(&sp, 8, 10, 6.2f, 4.5f, C3(94,96,112));
        sp_gba_ell(&sp, 8, 8,  3.8f, 2.4f, C3(255,128,44));
        break;
    case T_HCAUL:
        sp_gba_ell(&sp, 8, 10, 5.6f, 4.4f, C3(64,68,82));
        sp_gba_ell(&sp, 8, 7,  4.0f, 2.0f, C3(125,245,145));
        break;
    case T_HJEWEL:
        sp_gba_ell(&sp, 8, 10, 6.0f, 4.0f, C3(148,104,64));
        sp_gba_ell(&sp, 8, 7,  2.8f, 2.6f, C3(115,228,255));
        break;
    case T_HALTAR:
    case T_HDECOR:
    default:
        sp_gba_ell(&sp, 8, 9, 6.0f, 4.8f, C3(96,76,128));
        sp_gba_ell(&sp, 8, 6, 3.0f, 2.8f, C3(135,255,125));
        break;
    }
    sp_selout(&sp);
    for(int i=0;i<16*16;i++) px[i]=sp.px[i];
    free(sp.px);
}

void gfx_draw_tile(int t,int baseGround,int x,int y,float animT){
    int v = ((x>>4)*3 + (y>>4)*5)&3;
    if(t==T_ABYSS || t==T_RIVER || t==T_SHALLOW || t==T_LAVA) v = ((int)(animT*4.0f)+v)&3;
    const u32*px = g_tilePx[t][v];
    if(px[0]==COL_KEY && t!=T_GRASS){
        int bg = (baseGround>=0 && baseGround<T_COUNT)? (baseGround&0xFF) : T_GRASS;
        int bv = (baseGround>>8)&3;
        const u32*gpx = g_tilePx[bg][bv];
        for(int ty=0;ty<16;ty++){
            int yy=y+ty; if((unsigned)yy>=(unsigned)SCR_H) continue;
            u32*row=&g_fb[yy*SCR_W];
            for(int tx=0;tx<16;tx++){
                int xx=x+tx; if((unsigned)xx>=(unsigned)SCR_W) continue;
                u32 c = px[ty*16+tx];
                row[xx] = (c==COL_KEY)? gpx[ty*16+tx] : c;
            }
        }
    } else {
        for(int ty=0;ty<16;ty++){
            int yy=y+ty; if((unsigned)yy>=(unsigned)SCR_H) continue;
            u32*row=&g_fb[yy*SCR_W];
            for(int tx=0;tx<16;tx++){
                int xx=x+tx; if((unsigned)xx>=(unsigned)SCR_W) continue;
                u32 c = px[ty*16+tx];
                if(c!=COL_KEY) row[xx] = c;
            }
        }
    }
}

void gfx_build_area_tiles(int bossIdx){
    const BossDef*b = &g_bosses[clampi(bossIdx,0,NUM_BOSSES-1)];
    for(int v=0;v<4;v++){
        GbaRamp rf = gba_ramp(b->c1);
        GbaRamp rw = gba_ramp(b->c2);
        for(int y=0;y<16;y++) for(int x=0;x<16;x++){
            u32 h = h_hash(x,y,v+bossIdx*13);
            float lum = 0.35f + ((int)(h&7)-4)*0.03f;
            u32 cf = gba_sample_ramp(&rf, lum*0.65f, x, y);
            if(x==0||y==0) cf = rf.t[0];
            g_tilePx[T_DFLOOR][v][y*16+x]=cf;
            u32 cw = gba_sample_ramp(&rw, lum*0.80f, x, y);
            if(y<2) cw = rw.t[4];
            if(y>13||x==0||x==15) cw = rw.t[0];
            g_tilePx[T_DWALL][v][y*16+x]=cw;
        }
    }
}

void gfx_build_hub_tiles(int charId){
    const CharDef*c = &g_chars[clampi(charId,0,NUM_CHARS-1)];
    for(int v=0;v<4;v++){
        GbaRamp rf = gba_ramp(c->pal[0]);
        GbaRamp rw = gba_ramp(c->pal[1]);
        for(int y=0;y<16;y++) for(int x=0;x<16;x++){
            u32 cf = gba_sample_ramp(&rf, 0.36f, x, y);
            if(x==0||y==0) cf = rf.t[1];
            if(x==8 && y==8) cf = col_lerp(cf, c->pal[3], 0.38f);
            g_tilePx[T_HFLOOR][v][y*16+x]=cf;
            u32 cw = gba_sample_ramp(&rw, 0.50f, x, y);
            if(y<2) cw = c->pal[3];
            if(y>13||x==0||x==15) cw = rw.t[0];
            g_tilePx[T_HWALL][v][y*16+x]=cw;
        }
    }
}

void gfx_lighting(float ambR,float ambG,float ambB,const Light*L,int nL,int camx,int camy){
    for(int y=0;y<SCR_H;y+=2){
        for(int x=0;x<SCR_W;x+=2){
            float wx = (float)(x+camx), wy = (float)(y+camy);
            if(g_pjActive) view_to_world((float)x,(float)y,&wx,&wy);
            float lr=ambR, lg=ambG, lb=ambB;
            for(int i=0;i<nL;i++){
                float dx=wx-L[i].x, dy=wy-L[i].y;
                float d2=dx*dx+dy*dy, r2=L[i].r*L[i].r;
                if(d2<r2){
                    float a = 1.0f - d2/r2; a*=a;
                    lr += L[i].cr*a; lg += L[i].cg*a; lb += L[i].cb*a;
                }
            }
            int ir=clampi((int)(lr*256.0f),0,380);
            int ig=clampi((int)(lg*256.0f),0,380);
            int ib=clampi((int)(lb*256.0f),0,380);
            for(int dy=0;dy<2;dy++){
                u32*row=&g_fb[(y+dy)*SCR_W+x];
                for(int dx=0;dx<2;dx++){
                    u32 c=row[dx];
                    int r=clampi((((c>>16)&255)*ir)>>8,0,255);
                    int g=clampi((((c>>8)&255)*ig)>>8,0,255);
                    int b=clampi(((c&255)*ib)>>8,0,255);
                    row[dx]=C3(r,g,b);
                }
            }
        }
    }
}

void gfx_vignette(int strength){
    float cx=SCR_W*0.5f, cy=SCR_H*0.5f;
    float inv=1.0f/(cx*cx+cy*cy);
    for(int y=0;y<SCR_H;y++){
        u32*row=&g_fb[y*SCR_W];
        float dy=y-cy;
        for(int x=0;x<SCR_W;x++){
            float dx=x-cx;
            float d=(dx*dx+dy*dy)*inv;
            int mul = clampi(256 - (int)(d*strength), 64, 256);
            u32 c=row[x];
            row[x]=C3((((c>>16)&255)*mul)>>8,(((c>>8)&255)*mul)>>8,((c&255)*mul)>>8);
        }
    }
}

void gfx_init(void){
    for(int c=0;c<NUM_CHARS;c++){
        for(int f=0;f<HERO_FRAMES;f++) build_hero(c,f);
        build_portrait(c);
    }
    for(int e=0;e<NUM_ENEMY_TYPES;e++){
        const EnemyDef*ed=&g_enemies[e];
        int sz = ed->big ? 24 : 18;
        sp_clear(&g_enemySpr[e],sz,sz);
        draw_arch(&g_enemySpr[e],ed->arch,ed->c1,ed->c2,ed->c3,0);
    }
    for(int b=0;b<NUM_BOSSES;b++){
        const BossDef*bd=&g_bosses[b];
        sp_clear(&g_bossSpr[b],48,48);
        draw_arch(&g_bossSpr[b],bd->arch,bd->c1,bd->c2,bd->c3,1);
    }
    for(int t=0;t<T_COUNT;t++)
        for(int v=0;v<4;v++) gen_tile(t,v);
    /* graphic-novel pass: same designs, re-inked */
    for(int c=0;c<NUM_CHARS;c++){
        for(int f=0;f<HERO_FRAMES;f++) gfx_inkify(g_charSpr[c][f].px,g_charSpr[c][f].w,g_charSpr[c][f].h,1,1);
        gfx_inkify(g_charPortrait[c].px,g_charPortrait[c].w,g_charPortrait[c].h,1,1);
    }
    for(int e=0;e<NUM_ENEMY_TYPES;e++) gfx_inkify(g_enemySpr[e].px,g_enemySpr[e].w,g_enemySpr[e].h,1,1);
    for(int b=0;b<NUM_BOSSES;b++) gfx_inkify(g_bossSpr[b].px,g_bossSpr[b].w,g_bossSpr[b].h,1,1);
    for(int t=0;t<T_COUNT;t++) for(int v=0;v<4;v++){
        int overlay = g_tilePx[t][v][0]==COL_KEY;
        gfx_inkify(g_tilePx[t][v],16,16,overlay,overlay);
    }
}
