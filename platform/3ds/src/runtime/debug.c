#include "pq_debug.h"
void pq_debug_init(PqDebug *d){
    uint32_t i;d->opened=0;d->selected=0;d->music=1;d->graphics=1;d->previous=0;d->captured=0;d->submenu=0;d->repeat=0;d->error=0;
    for(i=0;i<3;i++){d->cursor[i]=0;d->count[i]=0;d->active[i]=PQ_DEBUG_NONE;d->requested[i]=PQ_DEBUG_NONE;}
}
uint32_t pq_debug_input(PqDebug *d,uint32_t held,uint32_t *game_pressed){
    uint32_t pressed=held&~d->previous,changes=0,dir=held&(PQ_KEY_UP|PQ_KEY_DOWN|PQ_KEY_LEFT|PQ_KEY_RIGHT);
    if(d->opened && dir && dir==(d->previous&(PQ_KEY_UP|PQ_KEY_DOWN|PQ_KEY_LEFT|PQ_KEY_RIGHT))){if(++d->repeat>=22u){pressed|=dir;d->repeat=17u;}}else d->repeat=0;
    d->previous=held;d->captured&=held;*game_pressed=0;
    if(pressed&PQ_KEY_START){d->opened^=1u;d->submenu=0;d->captured|=held;return PQ_DEBUG_REDRAW|PQ_DEBUG_VISIBILITY;}
    if(!d->opened){*game_pressed=(held&~d->captured)&pressed;return 0;}
    d->captured|=held;
    if(pressed&PQ_KEY_B){if(d->submenu){d->submenu=0;d->error=0;return PQ_DEBUG_REDRAW;}d->opened=0;return PQ_DEBUG_REDRAW|PQ_DEBUG_VISIBILITY;}
    if(d->submenu){
        uint32_t k=d->submenu-1,n=d->count[k],v=d->cursor[k];if(!n)return 0;
        if(pressed&PQ_KEY_UP)v=v?v-1:n-1;else if(pressed&PQ_KEY_DOWN)v=(v+1==n)?0:v+1;
        else if(pressed&PQ_KEY_LEFT)v=v>PQ_DEBUG_PAGE?v-PQ_DEBUG_PAGE:0;
        else if(pressed&PQ_KEY_RIGHT)v=v+PQ_DEBUG_PAGE<n?v+PQ_DEBUG_PAGE:n-1;
        if(v!=d->cursor[k]){d->cursor[k]=v;d->error=0;changes|=PQ_DEBUG_REDRAW;}
        if(pressed&PQ_KEY_A){d->requested[k]=v;d->error=0;changes|=PQ_DEBUG_REDRAW|(k==2?PQ_DEBUG_PICK_MODEL:k?PQ_DEBUG_PICK_GRAPHICS:PQ_DEBUG_PICK_MUSIC);}
        return changes;
    }
    if(pressed&PQ_KEY_UP){d->selected=(d->selected+4u)%5u;changes|=PQ_DEBUG_REDRAW;}
    else if(pressed&PQ_KEY_DOWN){d->selected=(d->selected+1u)%5u;changes|=PQ_DEBUG_REDRAW;}
    if(d->selected<2u && (pressed&(PQ_KEY_A|PQ_KEY_LEFT|PQ_KEY_RIGHT))){
        uint32_t *value=d->selected?&d->graphics:&d->music;
        uint32_t next=(pressed&PQ_KEY_A)?(*value^1u):((pressed&PQ_KEY_RIGHT)?1u:0u);
        if(next!=*value){*value=next;changes|=PQ_DEBUG_REDRAW|(d->selected?PQ_DEBUG_GRAPHICS:PQ_DEBUG_MUSIC);}
    }else if(d->selected>=2u && (pressed&PQ_KEY_A)){d->submenu=d->selected-1;d->error=0;changes|=PQ_DEBUG_REDRAW;}
    return changes;
}
uint32_t pq_debug_read_pad(const volatile uint32_t *shared,uint32_t fallback){
    uint32_t i,index,held;
    if(!shared)return fallback;
    for(i=0;i<3;i++){
        index=shared[4];if(index>7u)return fallback;
        held=shared[10u+index*4u];
        if(index==shared[4])return held;
    }
    return fallback;
}
/* Rosalina-style font rasterization and menu positioning adapted from
 * Luma3DS sysmodules/rosalina/source/draw.c and menu.c.
 * Copyright (C) 2016-2020 Aurora Wright, TuxSH.
 * GPL-3.0-or-later; additional terms 7.b and 7.c apply. See the
 * preserved notices and license in include/third_party/luma3ds/.
 * Modified for Persona Q: RGB8 application framebuffer, clipped pixels,
 * two local toggles, no privileged GPU access or system menu features.
 */
#include "third_party/luma3ds/font.h"
#define PQ_ROSALINA_SPACING_X 6u
#define PQ_ROSALINA_SPACING_Y 11u
/* Expand Rosalina COLOR_TITLE RGB565(0,0x26,0x1f) to RGB8. */
#define PQ_ROSALINA_TITLE 0x009affu
#define PQ_ROSALINA_WHITE 0xffffffu
static void rosalina_character(uint8_t *fb,uint32_t posX,uint32_t posY,uint32_t color,unsigned char c){
    uint32_t y;int32_t bit;
    for(y=0;y<FONT_HEIGHT&&posY+y<240u;y++){
        unsigned char charPos=font[(uint32_t)c*FONT_HEIGHT+y];
        for(bit=6;bit>=1;bit--){
            /* Preserve Draw_DrawCharacter's native column positioning. */
            int32_t x=(int32_t)posX+5-bit;
            uint32_t rgb;
            uint8_t *p;
            if(x<0||x>=320)continue;
            rgb=((charPos>>bit)&1u)?color:0u;
            p=fb+3u*((uint32_t)x*240u+239u-posY-y);
            p[0]=(uint8_t)rgb;p[1]=(uint8_t)(rgb>>8);p[2]=(uint8_t)(rgb>>16);
        }
    }
}
static void rosalina_string(uint8_t *fb,uint32_t x,uint32_t y,uint32_t color,const char *s){
    for(;*s&&x<320u;s++,x+=PQ_ROSALINA_SPACING_X)
        rosalina_character(fb,x,y,color,(unsigned char)*s);
}
static void clear(uint8_t *fb){uint32_t i;for(i=0;i<320u*240u*3u;i++)fb[i]=0;}
uint32_t pq_debug_read_circle(const volatile uint32_t *shared){uint32_t i,index,pos;if(!shared)return 0;for(i=0;i<3;i++){index=shared[4];if(index>7)return 0;pos=shared[13u+index*4u];if(index==shared[4])return pos;}return 0;}
void pq_debug_draw_missing(uint8_t *fb,const char *path){char line[49];uint32_t y=64,i;clear(fb);rosalina_string(fb,10,10,PQ_ROSALINA_TITLE,"Required asset missing");rosalina_string(fb,10,30,PQ_ROSALINA_WHITE,"The game cannot continue.");rosalina_string(fb,10,46,PQ_ROSALINA_WHITE,"Requires:");while(*path&&y<190){for(i=0;i<48&&*path;i++)line[i]=*path++;line[i]=0;rosalina_string(fb,10,y,PQ_ROSALINA_WHITE,line);y+=11;}rosalina_string(fb,10,200,PQ_ROSALINA_WHITE,"Rebuild with the required asset");rosalina_string(fb,10,211,PQ_ROSALINA_WHITE,"and restart the application.");}
void pq_debug_draw(uint8_t *fb,const PqDebug *d,uint32_t audio_ok){
    (void)audio_ok;clear(fb);
    rosalina_string(fb,10,10,PQ_ROSALINA_TITLE,"Debug menu");
    rosalina_string(fb,30,30,PQ_ROSALINA_WHITE,d->music?"Test music: [On]":"Test music: [Off]");
    rosalina_string(fb,30,41,PQ_ROSALINA_WHITE,d->graphics?"Test graphics: [On]":"Test graphics: [Off]");
    rosalina_string(fb,30,52,PQ_ROSALINA_WHITE,"Music Test...");
    rosalina_string(fb,30,63,PQ_ROSALINA_WHITE,"Graphic Test...");
    rosalina_string(fb,30,74,PQ_ROSALINA_WHITE,"Model Test...");
    rosalina_character(fb,10,30+d->selected*PQ_ROSALINA_SPACING_Y,PQ_ROSALINA_TITLE,'>');
}
void pq_debug_draw_catalog(uint8_t *fb,const PqDebug *d,const PqDebugEntry *entries){
    uint32_t k=d->submenu-1,n=d->count[k],v=d->cursor[k],start=v-(v%PQ_DEBUG_PAGE),i;
    clear(fb);rosalina_string(fb,10,10,PQ_ROSALINA_TITLE,k==2?"Model Test":k?"Graphic Test":"Music Test");
    if(!n){rosalina_string(fb,30,30,PQ_ROSALINA_WHITE,"No compatible files");return;}
    for(i=0;i<PQ_DEBUG_PAGE&&start+i<n;i++){
        uint32_t index=start+i,y=30+i*PQ_ROSALINA_SPACING_Y;
        if(index==v)rosalina_character(fb,10,y,PQ_ROSALINA_TITLE,'>');
        if(index==d->active[k])rosalina_character(fb,20,y,PQ_ROSALINA_WHITE,'*');
        rosalina_string(fb,30,y,PQ_ROSALINA_WHITE,entries[index].label);
    }
    if(d->error)rosalina_string(fb,10,229,PQ_ROSALINA_WHITE,"Unable to load selected file");
}
