/* How a chip ends, for the shooter FROM the goal and the keeper OUT from his line.   gcc -O2 -w -Isrc design/chip.c -lm -o chip && ./chip */
#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#define KNOB(n, v) static float n = v; __attribute__((constructor)) static void n##_set(void) { if (getenv(#n)) n = atof(getenv(#n)); }
#include "play.inc"
#define DBG(k, p)
static void event(int e, float v) {}
#include "brain.inc"
#include "tick.inc"
/* shooter FROM the goal, keeper OUT from his line; how it ends, how long it takes */
int main(void){ for(int out=4;out<=40;out+=9){ printf("keeper %2d out:",out); for(int from=35;from<=95;from+=15){ if(from-out<11){printf("  %-37s","-");continue;} int in=0,sv=0,ov=0;float tt=0,sp=0; const int N=300; for(int k=0;k<N;k++){ s_rng=77+k*7919;for(int i=0;i<9;i++)rnd32(); Side a={0,0,0,3,6,6,6,6},b={0,0,1,4,6,6,6,6}; match_start(a,b,240); memset(s_pad,0,sizeof s_pad); for(int i=1;i<22;i++)if(i!=11){P[i].x=95;P[i].y=130;P[i].st=RUN;} G.state=ST_PLAY; P[10].x=(rnd()-.5f)*40; P[10].y=-(HY-from); P[11].x=P[10].x*out/from; P[11].y=-(HY-out); P[11].st=RUN; B=(Ball){P[10].x,P[10].y-3}; G.owner=10; G.ctl[0]=10; chip(10,rnd()<.5f?-.6f:.6f); sp+=len2(B.vx,B.vy); float t=0; while(t<3&&G.state==ST_PLAY&&G.owner<0){match_tick(1/120.f);t+=1/120.f;} tt+=t; if(G.score[0])in++; else if(G.owner==11)sv++; else ov++; } printf("  from %2d: in %3d%% saved %3d%% %.2fs v%3.0f",from,in*100/N,sv*100/N,tt/N,sp/N);} puts(""); } }
