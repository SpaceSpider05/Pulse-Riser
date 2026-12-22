// Build from repository root with Zig 0.13.0:
// zig cc -target wasm32-wasi -mexec-model=reactor -O3 Source/web.c -o docs/pulse.wasm
#include <math.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
static float clip(float x){return fminf(1,fmaxf(0,x));}
static float clean(float x){return isfinite(x)?fmaxf(-32,fminf(32,x)):0;}
#include "engine.h"

static float input[48000*2*5];
static Clip result;
__attribute__((export_name("source"))) float *source(void){return input;}
__attribute__((export_name("frames"))) int frames(void){return result.n;}

__attribute__((export_name("render")))
float *render(int n,int mode,int bpm,int len,int mix,int depth,int pitch){
 if(n<1 || n>240000 || mode<0 || mode>2 || bpm<70 || bpm>180 ||
    len<3 || len>6 || mix<0 || mix>100 || depth<0 || depth>100 ||
    pitch < -12 || pitch>12)return NULL;
 Clip raw={.data=input,.n=n,.sr=48000};
 Settings s=preset((int[]){0,2,3}[mode]);
 s.len=len;
 s.p[WET]=mix*.01f;
 s.p[DEPTH]=depth*.01f;
 s.p[PITCH]=pitch;
 ClockInfo clock={48000,4,4,bpm,0};
 return generate(&raw,&result,s,clock)?result.data:NULL;
}

