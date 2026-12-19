#define RISER
#define VERB
#include "effects.c"
#include "engine.h"
#include <assert.h>
int main(){
 Clip x={.n=44100,.sr=44100,.data=calloc(44100,8)},y={0};
 Settings s=preset(0);ClockInfo t={44100,4,4,120,0};
 assert(!generate(&x,&y,s,t));
 for(int i=0;i<x.n;i++)x.data[i*2]=x.data[i*2+1]=.35*sin(i*.032)*exp(-i/8000.);
 for(int j=0;j<15;j++){
 s=preset(j);assert(generate(&x,&y,s,t));assert(y.n==framesFor(&s,t)&&y.peak>1e-6&&y.peak<=1.001);
 assert(y.data[0]==0&&y.data[y.n*2-1]==0);
 printf("%s %d peak %.4f\n",presets[j],y.n,y.peak);}
 for(int sr=44100;sr<=192000;sr=sr==44100?48000:sr*2){
 t=(ClockInfo){sr,7,8,137.5,1.2};s=preset(2);assert(generate(&x,&y,s,t));assert(y.n==llround(1.75*60*sr/137.5));}
 puts("PASS");return 0;
}
