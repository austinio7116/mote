#include <string.h>
#include <stdlib.h>
#include <stdint.h>
static const char *EV_[24][2]; static int nE;
__attribute__((noinline,used)) void set_env(const char *k,const char *v){EV_[nE][0]=k;EV_[nE++][1]=v;}
static char *genv(const char *k){for(int i=0;i<nE;i++)if(!strcmp(EV_[i][0],k))return (char*)EV_[i][1];return 0;}
#define getenv genv
#include <stdio.h>
#undef stderr
#define stderr 0
#define fprintf(...) 0
#define fflush(...) 0
#include "game.c"
#include "mote_audio.h"
#include "mote_input.h"
static MoteApi A; static MoteInput In; uint16_t fb[128*128]; static int16_t snd[1024];
static const MoteInput *inp(void){return &In;} static uint64_t mic(void){static uint64_t t=1234;return t+=33000;} static void nop(void){}
static int ld(int a,void*b,int c){return 0;} static int kv(const char*k,void*d,int m){return 0;}
static void *al(uint32_t n){static uint8_t m[300000] __attribute__((aligned(8)));static uint32_t p;void*r=m+p;p+=(n+7)&~7u;return p>sizeof m?0:r;}
static uint32_t af(void){return 200000;} extern int mote_font_draw(uint16_t*,const char*,int,int,uint16_t); extern int mote_font_draw_2x(uint16_t*,const char*,int,int,uint16_t);
__attribute__((noinline,used)) void h_keys(int m,int ms){MoteButtons b; uint8_t*q=(uint8_t*)&b; for(int i=0;i<9;i++)q[i]=m>>i&1; mote_input_update(&In,&b,ms);}
static void bl(uint16_t*f,const MoteImage*im,int cx,int cy,int fx,int fy,int fw,int fh,float an,float sc,int bm,int y0,int y1){ mote_blit_ex(f,im,cx,cy,fx,fy,fw,fh,an,sc,bm,y0,y1);}
extern const MoteFont *mote_ui_font(int); extern int mote_font_draw_aa(uint16_t*,const MoteFont*,const char*,int,int,uint16_t);
__attribute__((noinline,used)) void h_init(void){ mote_audio_init(); void **q=(void**)&A; for(unsigned i=0;i<sizeof A/4;i++)q[i]=(void*)nop; A.input=inp; A.micros=mic; A.load=(void*)ld; A.blit_ex=(void*)bl; A.ui_font=mote_ui_font; A.blit=(void*)mote_blit; A.text_font=(void*)mote_font_draw_aa; A.alloc=(void*)al; A.arena_free=af; A.kv_load=(void*)kv; A.text=(void*)mote_font_draw; A.text_2x=(void*)mote_font_draw_2x; A.audio_play_sfx=(void*)mote_audio_play_sfx; A.audio_set_stream=(void*)mote_audio_set_stream; mote=&A; k_vtbl.init(); }
__attribute__((noinline,used)) void h_update(float dt){k_vtbl.update(dt);}
__attribute__((noinline,used)) void h_draw(void){if(k_vtbl.render_band)k_vtbl.render_band(fb,0,128); if(k_vtbl.overlay)k_vtbl.overlay(fb);}
__attribute__((noinline,used)) void h_sound(int n){while(n>0){int c=n>128?128:n;mote_audio_render(snd,c);n-=c;}}
int _open(){return -1;} void _exit(int a){for(;;);} void *_sbrk(int n){static char h[4096];static int p;p+=n;return h+p-n;} int _write(){return 0;} int _read(){return 0;} int _close(){return 0;} int _lseek(){return 0;} int _fstat(){return 0;} int _isatty(){return 0;} int _kill(){return 0;} int _getpid(){return 1;}
void _init(){} void _fini(){} int main(){return 0;}
__attribute__((noinline,used)) void h_boss(void){ run_new(5); R.first=0; R.world=1; R.row=ROWS; R.col=0; rogue_match(N_BOSS,1); R.hearts=R.max=200; R.fh=R.fmax=200; s_bot=B_PERSON; s_person=3; }      /* a boss match, learning (VOLLEY_BOSS=1) */
