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
#include "mote_scene3d.h"
#include "mote_pipe.h"
#include "mote_arena.h"
#include "mote_ui.h"
static MoteApi A; static MoteInput In; uint16_t fb[128*128]; static int16_t snd[1024];
static const MoteInput *inp(void){return &In;} static uint64_t mic(void){static uint64_t t=1234;return t+=33000;} static void nop(void){}
static int ld(int a,void*b,int c){return 0;} static int kv(const char*k,void*d,int m){return 0;} static uint32_t af(void){return 200000;}
static uint8_t s_mem[600000] __attribute__((aligned(8))); extern int mote_raster_configure(MoteArena*,int); extern uint16_t *mote_depth_buffer(void);
extern const MoteFont *mote_ui_font(int); extern int mote_font_draw_aa(uint16_t*,const MoteFont*,const char*,int,int,uint16_t);
__attribute__((noinline,used)) void h_keys(int m,int ms){MoteButtons b; uint8_t*q=(uint8_t*)&b; for(int i=0;i<9;i++)q[i]=m>>i&1; mote_input_update(&In,&b,ms);}
__attribute__((noinline,used)) void h_init(void){ mote_audio_init(); static MoteArena ar; mote_arena_init(&ar,s_mem,sizeof s_mem); const MoteConfig *c=&k_vtbl.config; mote_raster_configure(&ar,1);
  mote_scene_configure(&ar,c->max_tris,c->max_spheres,c->max_points,c->max_lines,c->max_discs,c->max_tex_spheres,c->max_shadows,c->max_rings,c->max_billboards,c->max_tex_tris);
  void **q=(void**)&A; for(unsigned i=0;i<sizeof A/4;i++)q[i]=(void*)nop; A.input=inp; A.micros=mic; A.load=(void*)ld; A.kv_load=(void*)kv; A.arena_free=af; A.ui_font=mote_ui_font; A.text_font=(void*)mote_font_draw_aa; A.blit=(void*)mote_blit; A.blit_ex=(void*)mote_blit_ex;
  A.draw_rect=(void*)mote_draw_rect; A.draw_line=(void*)mote_draw_line; A.draw_circle=(void*)mote_draw_circle; A.draw_pixel=(void*)mote_draw_pixel; A.audio_play_sfx=(void*)mote_audio_play_sfx;
  A.scene_camera=(void*)mote_scene_camera; A.scene_set_near=(void*)mote_pipe_set_near; A.scene_set_sun=(void*)mote_pipe_set_sun; A.set_background_cb=(void*)mote_scene_set_background_cb; A.scene_add_tri=(void*)mote_scene_add_tri; A.scene_add_line=(void*)mote_scene_add_line; A.scene_add_disc=(void*)mote_scene_add_disc;
  A.scene_add_point=(void*)mote_scene_add_point; A.scene_add_billboard=(void*)mote_scene_add_billboard; A.scene_add_shadow=(void*)mote_scene_add_shadow; A.scene_add_ring=(void*)mote_scene_add_ring; A.depth_buffer=(void*)mote_depth_buffer; mote=&A; k_vtbl.init(); }
__attribute__((noinline,used)) void h_update(float dt){mote_scene_clear(); k_vtbl.update(dt);}
__attribute__((noinline,used)) void h_draw(void){mote_scene_raster(fb,0,128);}
__attribute__((noinline,used)) void h_over(void){k_vtbl.overlay(fb);}
__attribute__((noinline,used)) void h_sound(int n){while(n>0){int c=n>128?128:n;mote_audio_render(snd,c);n-=c;}}
int _open(){return -1;} void _exit(int a){for(;;);} void *_sbrk(int n){static char h[4096];static int p;p+=n;return h+p-n;} int _write(){return 0;} int _read(){return 0;} int _close(){return 0;} int _lseek(){return 0;} int _fstat(){return 0;} int _isatty(){return 0;} int _kill(){return 0;} int _getpid(){return 1;}
void _init(){} void _fini(){} int main(){return 0;}
