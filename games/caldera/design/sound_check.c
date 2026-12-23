#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include "mote_audio.h"
#include "mote_api.h"
#define HOT_(n) __attribute__((noinline))
static MoteApi api; static MoteApi *mote=&api;
static inline float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
#include "sounds.inc"
static double now(){struct timespec t;clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t);return t.tv_sec+t.tv_nsec*1e-9;}
static int16_t b[22050*5];
int main(int c,char**v){ api.audio_play_sfx=mote_audio_play_sfx;
#ifdef NEW
 sines();
#endif
 for(int i=0;i<NSND;i++){ double best=9; int n; for(int r=0;r<5;r++){ mote_audio_init(); mote_audio_sfx_clear();
#ifdef NEW
 mote_audio_set_stream(syn_fill);
#endif
 double t=now(); sfx(i,.5f); for(n=0;n+128<22050*2;n+=128){ mote_audio_render(b+n,128); sfx_tick(128/22050.f);} t=now()-t; if(t<best)best=t;} printf("%d %.0f\n",i,best*1e6); char p[200]; sprintf(p,"%s/%02d.raw",v[1],i); FILE*f=fopen(p,"wb"); fwrite(b,2,n,f); fclose(f);} }
