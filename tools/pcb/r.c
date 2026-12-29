#include <stdlib.h>
#include <math.h>
void stamp(int*a,int NX,int NY,double X0,double Y0,double G,double x1,double y1,double x2,double y2,double r,int net){
 int li=(int)((fmin(x1,x2)-r-X0)/G), hi=(int)((fmax(x1,x2)+r-X0)/G)+1, lj=(int)((fmin(y1,y2)-r-Y0)/G), hj=(int)((fmax(y1,y2)+r-Y0)/G)+1;
 if(li<0)li=0; if(lj<0)lj=0; if(hi>NX-1)hi=NX-1; if(hj>NY-1)hj=NY-1;
 double dx=x2-x1,dy=y2-y1,L=dx*dx+dy*dy;
 for(int j=lj;j<=hj;j++)for(int i=li;i<=hi;i++){double px=X0+i*G,py=Y0+j*G,t=0; if(L>0){t=((px-x1)*dx+(py-y1)*dy)/L; t=t<0?0:t>1?1:t;}
  double ex=px-x1-t*dx,ey=py-y1-t*dy; if(ex*ex+ey*ey<r*r){int*c=a+j*NX+i; if(*c==0)*c=net; else if(*c!=net)*c=-1;}}
}
typedef struct{float d;int s;}E;
static E*h; static int hn,hc;
static void push(float d,int s){ if(hn==hc){hc=hc?hc*2:1<<16;h=realloc(h,hc*sizeof(E));} int i=hn++; while(i){int p=(i-1)/2; if(h[p].d<=d)break; h[i]=h[p]; i=p;} h[i]=(E){d,s};}
static E pop(void){E top=h[0],x=h[--hn]; int i=0; for(;;){int c=2*i+1; if(c>=hn)break; if(c+1<hn&&h[c+1].d<h[c].d)c++; if(h[c].d>=x.d)break; h[i]=h[c]; i=c;} h[i]=x; return top;}
/* returns path length (goal first) or 0 */
int astar(int*t0,int*t1,int*v,int NX,int NY,int c,int*st,int ns,char*goal,int*out){
 int N=NX*NY; int*t[2]={t0,t1}; float*dist=malloc(2*N*sizeof(float)); int*prev=malloc(2*N*sizeof(int));
 for(int i=0;i<2*N;i++){dist[i]=1e18f;prev[i]=-1;} hn=0; for(int k=0;k<ns;k++){dist[st[k]]=0;push(0,st[k]);}
 int found=-1; static const int D[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
 while(hn){E e=pop(); int s=e.s; if(e.d>dist[s])continue; if(goal[s]){found=s;break;}
  int l=s/N,i=s%N,x=i%NX,y=i/NX;
  for(int k=0;k<8;k++){int a=x+D[k][0],b=y+D[k][1]; if(a<0||a>=NX||b<0||b>=NY)continue; int j=b*NX+a; if(t[l][j]!=0&&t[l][j]!=c)continue;
   float nd=e.d+(k<4?1.0f:1.414f); int q=l*N+j; if(nd<dist[q]){dist[q]=nd;prev[q]=s;push(nd,q);}}
  if((v[i]==0||v[i]==c)&&(t[0][i]==0||t[0][i]==c)&&(t[1][i]==0||t[1][i]==c)){int q=(1-l)*N+i; float nd=e.d+8; if(nd<dist[q]){dist[q]=nd;prev[q]=s;push(nd,q);}}
 }
 int n=0; for(int s=found;s>=0;s=prev[s])out[n++]=s; free(dist);free(prev); return n;
}
int astar2(float*p0,float*p1,float*pv,int*t0,int*t1,int*v,int NX,int NY,int c,int*st,int ns,char*goal,int*out){
 int N=NX*NY; int*t[2]={t0,t1}; float*pp[2]={p0,p1}; float*dist=malloc(2*N*sizeof(float)); int*prev=malloc(2*N*sizeof(int));
 for(int i=0;i<2*N;i++){dist[i]=1e18f;prev[i]=-1;} hn=0; for(int k=0;k<ns;k++){dist[st[k]]=0;push(0,st[k]);}
 int found=-1; static const int D[8][2]={{1,0},{-1,0},{0,1},{0,-1},{1,1},{-1,1},{1,-1},{-1,-1}};
 while(hn){E e=pop(); int s=e.s; if(e.d>dist[s])continue; if(goal[s]){found=s;break;}
  int l=s/N,i=s%N,x=i%NX,y=i/NX;
  for(int k=0;k<8;k++){int a=x+D[k][0],b=y+D[k][1]; if(a<0||a>=NX||b<0||b>=NY)continue; int j=b*NX+a; if(t[l][j]!=0&&t[l][j]!=c)continue;
   float nd=e.d+(k<4?1.0f:1.414f)*(1+pp[l][j]); int q=l*N+j; if(nd<dist[q]){dist[q]=nd;prev[q]=s;push(nd,q);}}
  if((v[i]==0||v[i]==c)&&(t[0][i]==0||t[0][i]==c)&&(t[1][i]==0||t[1][i]==c)){int q=(1-l)*N+i; float nd=e.d+8+pv[i]+pp[1-l][i]; if(nd<dist[q]){dist[q]=nd;prev[q]=s;push(nd,q);}}
 }
 int n=0; for(int s=found;s>=0;s=prev[s])out[n++]=s; free(dist);free(prev); return n;
}
