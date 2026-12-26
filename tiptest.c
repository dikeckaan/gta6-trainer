#include <stdio.h>
#include <stdlib.h>
#include <math.h>
static float root(float x) { return sqrtf(x); }
static float dot(const float *a, const float *b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
#include "tip.h"
static float R(void){return (float)((double)rand()/RAND_MAX*2-1);}
int main(void){ int bad=0,mx=0,mo=0; float turnmax=0; for(int n=0;n<200000;n++){ float M[16]={0},*f=M+4,*u=M+8,k,h0[2];
  if(n<5){float A[5][6]={{0,1,0,0,0,-1},{1,0,0,0,0,-1},{0,1,0,0,0,1},{0,0,1,1,0,0},{0,0,-1,0,1,0}}; for(int i=0;i<3;i++){f[i]=A[n][i];u[i]=A[n][3+i];}}
  else { do{for(int i=0;i<3;i++){f[i]=R();u[i]=R();}}while(dot(f,f)<.1f||dot(u,u)<.1f); k=1/root(dot(u,u));for(int i=0;i<3;i++)u[i]*=k; k=dot(f,u);for(int i=0;i<3;i++)f[i]-=k*u[i]; if(dot(f,f)<1e-3f)continue; k=1/root(dot(f,f));for(int i=0;i<3;i++)f[i]*=k; }
  M[0]=f[1]*u[2]-f[2]*u[1];M[1]=f[2]*u[0]-f[0]*u[2];M[2]=f[0]*u[1]-f[1]*u[0];
  if(!upright(M)){bad++;continue;} h0[0]=f[0];h0[1]=f[1]; int c=0; float pz=u[2]; while(u[2]<.985f&&c<200){tip(M,.045f,0);c++; if(!upright(M)||u[2]<pz-1e-3f){bad++;break;} pz=u[2];} if(c>=200)bad++; if(c>mx)mx=c;
  k=h0[0]*h0[0]+h0[1]*h0[1]; float q=f[0]*f[0]+f[1]*f[1]; if(k>.8f){float cc=(h0[0]*f[0]+h0[1]*f[1])/sqrtf(k*q); if(acosf(cc>1?1:cc)>turnmax)turnmax=acosf(cc>1?1:cc);}
  c=0; while(u[2]>-.96f&&c<200){tip(M,.045f,1);c++; if(!upright(M)){bad++;break;}} if(c>=200)bad++; if(c>mo)mo=c; }
  printf("bozuk %d, duzeltme en cok %d adim (%.2f s), devirme en cok %d adim, burun yonu sapmasi en cok %.2f rad\n",bad,mx,mx*.009,mo,turnmax); return bad!=0; }
