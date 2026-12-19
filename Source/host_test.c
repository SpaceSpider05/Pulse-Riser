#define RISER
#define VERB
#include "effects.c"
#include "vst3.h"
#include <assert.h>
#define V(a) Steinberg_Vst_##a
#define B(a) Steinberg_##a
static char*blob;static int cap,at;
static int put(void*p,void*data,int len,int*done){
 blob=realloc(blob,cap+len);assert(blob);memcpy(blob+cap,data,len);cap+=len;*done=len;return 0;}
static int pull(void*p,void*data,int len,int*done){
 if(len>cap-at)return 1;memcpy(data,blob+at,len);at+=len;*done=len;return 0;}
static B(IBStreamVtbl) streamOps={.read=pull,.write=put};
static B(IBStream) stream={&streamOps};
static HWND parent;
static void click(HWND w,int x,int y){
 SendMessage(w,WM_LBUTTONDOWN,MK_LBUTTON,MAKELPARAM(x,y));SendMessage(w,WM_LBUTTONUP,0,MAKELPARAM(x,y));}
static void test3(){
 HMODULE dll=LoadLibraryW(L"PulseRiser.vst3");assert(dll);
 B(IPluginFactory)*(*fn)(void)=(void*)GetProcAddress(dll,"GetPluginFactory");assert(fn);
 B(IPluginFactory)*f=fn();struct B(PClassInfo) meta;assert(!f->lpVtbl->getClassInfo(f,0,&meta));
 V(IComponent)*c;assert(!f->lpVtbl->createInstance(f,meta.cid,V(IComponent_iid),(void**)&c));assert(c);
 V(IAudioProcessor)*a;V(IEditController)*ed;
 assert(!c->lpVtbl->initialize(c,NULL));
 assert(!c->lpVtbl->queryInterface(c,V(IAudioProcessor_iid),(void**)&a));
 assert(!c->lpVtbl->queryInterface(c,V(IEditController_iid),(void**)&ed));
 B(IPlugView)*v=ed->lpVtbl->createView(ed,"editor");assert(v);
 assert(!v->lpVtbl->attached(v,parent,"HWND"));
 HWND w=GetWindow(parent,GW_CHILD);assert(w);
 struct V(ProcessSetup) setup={.sampleRate=48000,.maxSamplesPerBlock=512};
 assert(!a->lpVtbl->setupProcessing(a,&setup));
 float l[512],r[512];float*io[]={l,r};
 struct V(AudioBusBuffers) bus={.numChannels=2,.Steinberg_Vst_AudioBusBuffers_channelBuffers32=io};
 float key[512];for(int i=0;i<512;i++)key[i]=.37f;float*keyIO[]={key,key};
 struct V(AudioBusBuffers) ins[2]={bus,{.numChannels=2,.Steinberg_Vst_AudioBusBuffers_channelBuffers32=keyIO}};
 assert(c->lpVtbl->getBusCount(c,0,0)==2&&!c->lpVtbl->activateBus(c,0,0,1,1));
 struct V(ProcessContext) ctx={.state=9728,.tempo=135,.timeSigNumerator=3,.timeSigDenominator=4,.sampleRate=48000};
 struct V(ProcessData) d={.numSamples=512,.inputs=ins,.outputs=&bus,.numInputs=2,.numOutputs=1,.processContext=&ctx};
 click(w,43,250);
 for(int k=0;k<150;k++){for(int i=0;i<512;i++)l[i]=r[i]=.28*cos((i+512*k)*.037);
 assert(!a->lpVtbl->process(a,&d));}
 click(w,43,250);
 assert(!c->lpVtbl->getState(c,&stream));assert(cap>76000*12);assert(!c->lpVtbl->setState(c,&stream));
 assert(!ed->lpVtbl->setParamNormalized(ed,1,1));assert(ed->lpVtbl->getParamNormalized(ed,1)==1);
 assert(!ed->lpVtbl->setParamNormalized(ed,1,0));
 click(w,611,256);assert(!a->lpVtbl->process(a,&d));assert(fabs(l[250]-.28*cos(250*.037))<1e-5);
 assert(!v->lpVtbl->removed(v));v->lpVtbl->release(v);ed->lpVtbl->release(ed);a->lpVtbl->release(a);c->lpVtbl->terminate(c);c->lpVtbl->release(c);
 free(blob);FreeLibrary(dll);puts("VST3 factory, component, editor, capture, state and audition passed");
}
int main(){
 parent=CreateWindowExA(0,"STATIC","",WS_POPUP,0,0,800,700,NULL,NULL,GetModuleHandleA(NULL),NULL);assert(parent);
 test3();
 HMODULE dll=LoadLibraryA("PulseRiser.dll");assert(dll);FX*(*fn)(Call)=(void*)GetProcAddress(dll,"VSTPluginMain");assert(fn);
 FX*f=fn(NULL);assert(f->dispatch(f,14,0,0,parent,0));void*state;
 int n=f->dispatch(f,23,0,0,&state,0);assert(n>0&&f->dispatch(f,24,0,n,state,0));
 f->dispatch(f,15,0,0,NULL,0);f->dispatch(f,1,0,0,NULL,0);FreeLibrary(dll);DestroyWindow(parent);puts("VST2 editor and chunks passed");return 0;
}
