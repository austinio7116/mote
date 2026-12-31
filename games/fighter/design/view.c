// a plain picture of a mesh, for looking at work in progress
#include <math.h>
#include <stdlib.h>
#include <string.h>
void view(const float*V,int nv,const int*F,int nf,const float*C,const float*N,const float*cam,int W,int H,unsigned char*out,float*zb){
 // cam: 12 floats rows right,up,fwd + pos ; cam[12]=scale (ortho, pixels per metre)
 for(int i=0;i<W*H;i++){zb[i]=1e9;out[i*3]=58;out[i*3+1]=62;out[i*3+2]=70;}
 float*P=malloc(nv*12);
 for(int i=0;i<nv;i++){float d[3]={V[i*3]-cam[9],V[i*3+1]-cam[10],V[i*3+2]-cam[11]};
  P[i*3]=W/2+cam[12]*(d[0]*cam[0]+d[1]*cam[1]+d[2]*cam[2]);P[i*3+1]=H/2-cam[12]*(d[0]*cam[3]+d[1]*cam[4]+d[2]*cam[5]);P[i*3+2]=d[0]*cam[6]+d[1]*cam[7]+d[2]*cam[8];}
 for(int f=0;f<nf;f++){const int*t=F+f*3;float*a=P+t[0]*3,*b=P+t[1]*3,*c=P+t[2]*3;
  float ar=(b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]); if(fabsf(ar)<1e-9)continue;
  int x0=fmaxf(0,floorf(fminf(a[0],fminf(b[0],c[0])))),x1=fminf(W-1,ceilf(fmaxf(a[0],fmaxf(b[0],c[0])))),y0=fmaxf(0,floorf(fminf(a[1],fminf(b[1],c[1])))),y1=fminf(H-1,ceilf(fmaxf(a[1],fmaxf(b[1],c[1]))));
  for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){float px=x+.5f,py=y+.5f;
   float w1=((px-a[0])*(c[1]-a[1])-(py-a[1])*(c[0]-a[0]))/ar,w2=((b[0]-a[0])*(py-a[1])-(b[1]-a[1])*(px-a[0]))/ar,w0=1-w1-w2;
   if(w0<0||w1<0||w2<0)continue; float z=w0*a[2]+w1*b[2]+w2*c[2]; if(z>=zb[y*W+x])continue; zb[y*W+x]=z;
   float n[3]; for(int k=0;k<3;k++)n[k]=w0*N[t[0]*3+k]+w1*N[t[1]*3+k]+w2*N[t[2]*3+k];
   float l=1/sqrtf(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]+1e-9f); if((n[0]*cam[6]+n[1]*cam[7]+n[2]*cam[8])>0)l=-l;
   float s=l*(n[0]*(-.45f*cam[0]+.6f*cam[3]-.65f*cam[6])+n[1]*(-.45f*cam[1]+.6f*cam[4]-.65f*cam[7])+n[2]*(-.45f*cam[2]+.6f*cam[5]-.65f*cam[8])); s=.28f+.85f*fmaxf(0,s);
   for(int k=0;k<3;k++){float v=(w0*C[t[0]*3+k]+w1*C[t[1]*3+k]+w2*C[t[2]*3+k])*s*255; out[(y*W+x)*3+k]=v>255?255:v;}}}
 free(P);}
