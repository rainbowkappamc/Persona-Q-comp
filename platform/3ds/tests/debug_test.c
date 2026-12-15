#include "pq_debug.h"
#include "pq_dsp.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define font_size reference_font_size
#include "third_party/luma3ds/font.h"
#undef font_size
static uint8_t frame[320*240*3+2], original[320*240*3];
static unsigned pixel(unsigned x,unsigned y){uint8_t *p=frame+1+3*(x*240+239-y);return p[0]|(unsigned)p[1]<<8|(unsigned)p[2]<<16;}
/* Independent RGB565 reference based on Rosalina Draw_DrawCharacter. */
static uint16_t ref[320*240];
static void reference_string(int x,int y,uint16_t color,const char *s){
 for(;*s;s++,x+=6)for(int j=0;j<10;j++)for(int bit=6;bit>=1;bit--){
  int pos=(x+5-bit)*240+239-y-j;
  ref[pos]=(font[(unsigned char)*s*10+j]&(1<<bit))?color:0;
 }
}
static void check_layout(PqDebug *d){
 memset(ref,0,sizeof(ref));
 reference_string(10,10,0x04df,"Debug menu");
 reference_string(30,30,0xffff,d->music?"Test music: [On]":"Test music: [Off]");
 reference_string(30,41,0xffff,d->graphics?"Test graphics: [On]":"Test graphics: [Off]");
 reference_string(30,52,0xffff,"Music Test...");
 reference_string(30,63,0xffff,"Graphic Test...");
 reference_string(30,74,0xffff,"Model Test...");
 reference_string(10,30+11*d->selected,0x04df,">");
 memset(frame,0x5a,sizeof(frame));pq_debug_draw(frame+1,d,1);
 assert(frame[0]==0x5a&&frame[sizeof(frame)-1]==0x5a);
 for(unsigned x=0;x<320;x++)for(unsigned y=0;y<240;y++){
  uint16_t p=ref[x*240+239-y];unsigned r=p>>11,g=(p>>5)&63,b=p&31;
  assert(pixel(x,y)==(((r<<3|r>>2)<<16)|((g<<2|g>>4)<<8)|(b<<3|b>>2)));
 }
}
int main(void){
 PqDebug d;uint32_t g,shared[42]={0},source[48]={0};
 pq_debug_init(&d);assert(!d.opened&&d.music&&d.graphics);
 assert(!pq_debug_input(&d,PQ_KEY_A,&g)&&g==PQ_KEY_A);
 assert(pq_debug_input(&d,PQ_KEY_START|PQ_KEY_A,&g)==(PQ_DEBUG_REDRAW|PQ_DEBUG_VISIBILITY)&&d.opened&&!g&&d.music);
 assert(!pq_debug_input(&d,PQ_KEY_START|PQ_KEY_A,&g)&&!g);
 pq_debug_input(&d,0,&g);assert(pq_debug_input(&d,PQ_KEY_A,&g)==(PQ_DEBUG_REDRAW|PQ_DEBUG_MUSIC)&&!d.music&&!g);
 assert(!pq_debug_input(&d,PQ_KEY_A,&g)&&!d.music);
 pq_debug_input(&d,0,&g);assert(pq_debug_input(&d,PQ_KEY_DOWN,&g)==PQ_DEBUG_REDRAW&&d.selected==1&&!g);
 pq_debug_input(&d,0,&g);assert(pq_debug_input(&d,PQ_KEY_A,&g)==(PQ_DEBUG_REDRAW|PQ_DEBUG_GRAPHICS)&&!d.graphics&&!g);
 memset(frame,0x5a,sizeof(frame));memset(original,0x42,sizeof(original));
 pq_debug_draw(frame+1,&d,1);assert(frame[0]==0x5a&&frame[sizeof(frame)-1]==0x5a);
 check_layout(&d);
 { PqDebug sample=d; for(unsigned i=0;i<20;i++){sample.selected=i%5;sample.music=(i/5)&1;sample.graphics=(i/10)&1;check_layout(&sample);} }
 assert(pixel(0,0)==0&&pixel(319,239)==0);
 assert(original[0]==0x42&&original[sizeof(original)-1]==0x42);
 pq_debug_input(&d,0,&g);assert(pq_debug_input(&d,PQ_KEY_START|PQ_KEY_A,&g)==(PQ_DEBUG_REDRAW|PQ_DEBUG_VISIBILITY)&&!d.opened&&!g);
 assert(!pq_debug_input(&d,PQ_KEY_A,&g)&&!g);pq_debug_input(&d,0,&g);pq_debug_input(&d,PQ_KEY_A,&g);assert(g==PQ_KEY_A);
 pq_debug_input(&d,0,&g);pq_debug_input(&d,PQ_KEY_START,&g);pq_debug_input(&d,0,&g);assert(pq_debug_input(&d,PQ_KEY_B,&g)==(PQ_DEBUG_REDRAW|PQ_DEBUG_VISIBILITY)&&!d.opened&&!g);
 assert(!d.music&&!d.graphics);
 shared[4]=7;shared[38]=PQ_KEY_START;assert(pq_debug_read_pad(shared,0)==PQ_KEY_START);shared[4]=8;assert(pq_debug_read_pad(shared,7)==7);
 pq_dsp_source((uint8_t*)source,0x20080000,3049740,831936,1);
 {uint32_t address=source[43],count=source[44];pq_dsp_enable((uint8_t*)source,0);assert(source[0]==0x10000&&!(source[40]&0xffff)&&source[43]==address&&source[44]==count);pq_dsp_enable((uint8_t*)source,1);assert(source[0]==0x10000&&(source[40]&0xffff)==1&&source[43]==address&&source[44]==count);}
 {static PqDebugEntry entries[400];PqDebug m;uint32_t changes;
 pq_debug_init(&m);m.count[0]=397;m.count[1]=760;m.active[0]=0;m.active[1]=0;
 pq_debug_input(&m,PQ_KEY_START,&g);pq_debug_input(&m,0,&g);
 pq_debug_input(&m,PQ_KEY_DOWN,&g);pq_debug_input(&m,0,&g);pq_debug_input(&m,PQ_KEY_DOWN,&g);pq_debug_input(&m,0,&g);
 assert(m.selected==2);pq_debug_input(&m,PQ_KEY_A,&g);assert(m.submenu==1&&!g);pq_debug_input(&m,0,&g);
 pq_debug_input(&m,PQ_KEY_RIGHT,&g);assert(m.cursor[0]==18);pq_debug_input(&m,0,&g);
 changes=pq_debug_input(&m,PQ_KEY_A,&g);assert((changes&PQ_DEBUG_PICK_MUSIC)&&m.requested[0]==18&&!g);
 strcpy(entries[18].label,"BGM_TEST");memset(frame,0x5a,sizeof(frame));pq_debug_draw_catalog(frame+1,&m,entries);
 assert(frame[0]==0x5a&&frame[sizeof(frame)-1]==0x5a);
 pq_debug_input(&m,0,&g);pq_debug_input(&m,PQ_KEY_B,&g);assert(m.opened&&!m.submenu);pq_debug_input(&m,0,&g);
 pq_debug_input(&m,PQ_KEY_DOWN,&g);pq_debug_input(&m,0,&g);pq_debug_input(&m,PQ_KEY_A,&g);assert(m.submenu==2);pq_debug_input(&m,0,&g);
 pq_debug_input(&m,PQ_KEY_UP,&g);assert(m.cursor[1]==759);pq_debug_input(&m,0,&g);
 assert(pq_debug_input(&m,PQ_KEY_A,&g)&PQ_DEBUG_PICK_GRAPHICS);assert(m.requested[1]==759&&!g);
 pq_debug_input(&m,0,&g);pq_debug_input(&m,PQ_KEY_B,&g);pq_debug_input(&m,0,&g);pq_debug_input(&m,PQ_KEY_DOWN,&g);pq_debug_input(&m,0,&g);m.count[2]=2;assert(m.selected==4);pq_debug_input(&m,PQ_KEY_A,&g);assert(m.submenu==3);pq_debug_input(&m,0,&g);assert(pq_debug_input(&m,PQ_KEY_A,&g)&PQ_DEBUG_PICK_MODEL);assert(m.requested[2]==0);
 shared[4]=7;shared[41]=0xffb00060;assert(pq_debug_read_circle(shared)==0xffb00060);
 memset(frame,0x5a,sizeof(frame));pq_debug_draw_missing(frame+1,"sound/dsp_component.bin");assert(frame[0]==0x5a&&frame[sizeof(frame)-1]==0x5a&&pixel(0,0)==0&&pixel(319,239)==0);
 }
 puts("Debug menu: modal input, held keys, independent toggles, framebuffer bounds, HID ring and DSP enable: PASS");return 0;
}
