// thinning a mesh by joining corners, cheapest first (quadric errors); K: how much a corner matters
#include <stdlib.h>
#include <string.h>
#include <math.h>
typedef double D;
typedef struct{D c;int a,b,va,vb;D p[3];}E;
static E*h;static int hn,hc;
static void push(E e){if(hn==hc){hc=hc?hc*2:1024;h=realloc(h,hc*sizeof(E));}int i=hn++;while(i&&h[(i-1)/2].c>e.c){h[i]=h[(i-1)/2];i=(i-1)/2;}h[i]=e;}
static E pop(void){E r=h[0],e=h[--hn];int i=0;for(;;){int c=2*i+1;if(c>=hn)break;if(c+1<hn&&h[c+1].c<h[c].c)c++;if(h[c].c>=e.c)break;h[i]=h[c];i=c;}h[i]=e;return r;}
static D*V,*Q,*K;static int*T,*ver,nt;static int**inc,*ni,*ci;static char*dead;
static void addi(int v,int t){if(ni[v]==ci[v]){ci[v]=ci[v]?ci[v]*2:8;inc[v]=realloc(inc[v],ci[v]*4);}inc[v][ni[v]++]=t;}
static void plane(D*q,const D*n,D d,D w){D p[4]={n[0],n[1],n[2],d};int k=0;for(int i=0;i<4;i++)for(int j=i;j<4;j++)q[k++]+=w*p[i]*p[j];}
static D ev(const D*q,const D*p){D x=p[0],y=p[1],z=p[2];return q[0]*x*x+2*q[1]*x*y+2*q[2]*x*z+2*q[3]*x+q[4]*y*y+2*q[5]*y*z+2*q[6]*y+q[7]*z*z+2*q[8]*z+q[9];}
static void nrm(const D*a,const D*b,const D*c,D*n){D u[3],v[3];for(int i=0;i<3;i++){u[i]=b[i]-a[i];v[i]=c[i]-a[i];}n[0]=u[1]*v[2]-u[2]*v[1];n[1]=u[2]*v[0]-u[0]*v[2];n[2]=u[0]*v[1]-u[1]*v[0];}
static void edge(int a,int b){E e;e.a=a;e.b=b;e.va=ver[a];e.vb=ver[b];D q[10];for(int i=0;i<10;i++)q[i]=Q[a*10+i]+Q[b*10+i];
 D A[9]={q[0],q[1],q[2],q[1],q[4],q[5],q[2],q[5],q[7]},r[3]={-q[3],-q[6],-q[8]};D det=A[0]*(A[4]*A[8]-A[5]*A[7])-A[1]*(A[3]*A[8]-A[5]*A[6])+A[2]*(A[3]*A[7]-A[4]*A[6]);D best=1e300;
 D L=0;for(int i=0;i<3;i++)L+=(V[a*3+i]-V[b*3+i])*(V[a*3+i]-V[b*3+i]);
 D c[4][3];int nc=0;D tr=A[0]+A[4]+A[8];if(fabs(det)>1e-4*tr*tr*tr){D p[3];
  p[0]=(r[0]*(A[4]*A[8]-A[5]*A[7])-A[1]*(r[1]*A[8]-A[5]*r[2])+A[2]*(r[1]*A[7]-A[4]*r[2]))/det;
  p[1]=(A[0]*(r[1]*A[8]-A[5]*r[2])-r[0]*(A[3]*A[8]-A[5]*A[6])+A[2]*(A[3]*r[2]-r[1]*A[6]))/det;
  p[2]=(A[0]*(A[4]*r[2]-r[1]*A[7])-A[1]*(A[3]*r[2]-r[1]*A[6])+r[0]*(A[3]*A[7]-A[4]*A[6]))/det;
  D m=0;for(int i=0;i<3;i++){D g=p[i]-(V[a*3+i]+V[b*3+i])/2;m+=g*g;}if(m<L*1.0){memcpy(c[nc++],p,24);}}
 for(int i=0;i<3;i++){c[nc][i]=(V[a*3+i]+V[b*3+i])/2;c[nc+1][i]=V[a*3+i];c[nc+2][i]=V[b*3+i];}nc+=3;
 for(int i=0;i<nc;i++){D v=ev(q,c[i]);if(v<best-1e-15){best=v;memcpy(e.p,c[i],24);}}
 e.c=(fabs(best)+1e-9*L)*(K[a]>K[b]?K[a]:K[b]);push(e);}
int thin(D*V_,int nv,int*T_,int nt_,D*K_,int goal){V=V_;T=T_;nt=nt_;K=K_;Q=calloc(nv*10,8);ver=calloc(nv,4);inc=calloc(nv,sizeof(int*));ni=calloc(nv,4);ci=calloc(nv,4);dead=calloc(nt,1);hn=0;
 for(int t=0;t<nt;t++){int*f=T+t*3;D n[3];nrm(V+f[0]*3,V+f[1]*3,V+f[2]*3,n);D l=sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);for(int k=0;k<3;k++)addi(f[k],t);if(l<1e-14)continue;for(int i=0;i<3;i++)n[i]/=l;D d=-(n[0]*V[f[0]*3]+n[1]*V[f[0]*3+1]+n[2]*V[f[0]*3+2]);for(int k=0;k<3;k++)plane(Q+f[k]*10,n,d,l/6);}
 for(int t=0;t<nt;t++)for(int k=0;k<3;k++){int a=T[t*3+k],b=T[t*3+(k+1)%3],c=0;for(int i=0;i<ni[a];i++){int*g=T+inc[a][i]*3;if(g[0]==b||g[1]==b||g[2]==b)c++;}
  if(c==1){D n[3],e[3],m[3],l=0;nrm(V+T[t*3]*3,V+T[t*3+1]*3,V+T[t*3+2]*3,n);for(int i=0;i<3;i++)e[i]=V[b*3+i]-V[a*3+i];m[0]=e[1]*n[2]-e[2]*n[1];m[1]=e[2]*n[0]-e[0]*n[2];m[2]=e[0]*n[1]-e[1]*n[0];for(int i=0;i<3;i++)l+=m[i]*m[i];l=sqrt(l);if(l>1e-14){for(int i=0;i<3;i++)m[i]/=l;D L=e[0]*e[0]+e[1]*e[1]+e[2]*e[2],d=-(m[0]*V[a*3]+m[1]*V[a*3+1]+m[2]*V[a*3+2]);plane(Q+a*10,m,d,L*2);plane(Q+b*10,m,d,L*2);}}
  if(a<b||c==1)edge(a,b);}
 int live=nt;while(live>goal&&hn){E e=pop();int a=e.a,b=e.b;if(ver[a]!=e.va||ver[b]!=e.vb||ver[a]<0||ver[b]<0)continue;
  // both ends may share at most two neighbours
  int sh=0,nb=0;static int mark[1<<20];static int st=0;st++;for(int i=0;i<ni[a];i++)if(!dead[inc[a][i]])for(int k=0;k<3;k++)mark[T[inc[a][i]*3+k]]=st;
  int seen=++st;for(int i=0;i<ni[b];i++)if(!dead[inc[b][i]])for(int k=0;k<3;k++){int x=T[inc[b][i]*3+k];if(x!=a&&x!=b&&mark[x]==seen-1){mark[x]=seen;sh++;}}
  for(int i=0;i<ni[a];i++){int t=inc[a][i];if(!dead[t]&&(T[t*3]==b||T[t*3+1]==b||T[t*3+2]==b))nb++;}
  if(sh!=nb)continue; int bad=0;
  for(int s=0;s<2&&!bad;s++){int v=s?b:a,o=s?a:b;for(int i=0;i<ni[v]&&!bad;i++){int t=inc[v][i];if(dead[t])continue;int*f=T+t*3;if(f[0]==o||f[1]==o||f[2]==o)continue;D n0[3],n1[3];const D*p[3];for(int k=0;k<3;k++)p[k]=V+f[k]*3;nrm(p[0],p[1],p[2],n0);for(int k=0;k<3;k++)if(f[k]==v)p[k]=e.p;nrm(p[0],p[1],p[2],n1);
   D d=n0[0]*n1[0]+n0[1]*n1[1]+n0[2]*n1[2],l0=n0[0]*n0[0]+n0[1]*n0[1]+n0[2]*n0[2],l1=n1[0]*n1[0]+n1[1]*n1[1]+n1[2]*n1[2];if(l0>1e-18&&d<.2*sqrt(l0*l1))bad=1;}}
  if(bad)continue; memcpy(V+a*3,e.p,24);for(int i=0;i<10;i++)Q[a*10+i]+=Q[b*10+i];if(K[b]>K[a])K[a]=K[b];
  for(int i=0;i<ni[b];i++){int t=inc[b][i];if(dead[t])continue;int*f=T+t*3;if(f[0]==a||f[1]==a||f[2]==a){dead[t]=1;live--;continue;}for(int k=0;k<3;k++)if(f[k]==b)f[k]=a;addi(a,t);}
  ver[b]=-1;int w=0;for(int i=0;i<ni[a];i++)if(!dead[inc[a][i]])inc[a][w++]=inc[a][i];ni[a]=w;ver[a]++;
  static int done[1<<20];static int ds=0;ds++;for(int i=0;i<ni[a];i++)for(int k=0;k<3;k++){int x=T[inc[a][i]*3+k];if(x!=a&&done[x]!=ds){done[x]=ds;ver[a]=ver[a];edge(a,x);}}}
 int w=0;for(int t=0;t<nt;t++)if(!dead[t]){memmove(T+w*3,T+t*3,12);w++;}
 for(int i=0;i<nv;i++)free(inc[i]);free(inc);free(ni);free(ci);free(Q);free(ver);free(dead);free(h);h=0;hc=0;return w;}
