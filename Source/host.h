static ClockInfo transport(int sr,int flags,double bpm,double pos,int num,int den){
 ClockInfo t={sr,4,4,0,0};
 if((flags&1024)&&bpm>=20&&bpm<=500)t.bpm=bpm;
 if((flags&512)&&isfinite(pos))t.ppq=pos;
 if((flags&8192)&&num>=1&&num<=64&&den>=1&&den<=64){t.num=num;t.den=den;}
 return t;
}
#ifndef V3
static void processR(FX*f,float**in,float**out,int n,int add){
 Studio*r=(Studio*)f;Unit*u=&r->base;
 Time*t=u->host?(Time*)u->host(f,7,0,9728,NULL,0):NULL;
 ClockInfo clock=t?transport(u->sr,t->flags,t->bpm,t->ppq,t->num,t->den):(ClockInfo){u->sr,4,4,0,0};
 audioBlock(r,in,out,n,clock,add);
}
static void pr(FX*f,float**in,float**out,int n){processR(f,in,out,n,0);}
static void ac(FX*f,float**in,float**out,int n){processR(f,in,out,n,1);}
static intptr_t control(FX*f,int op,int i,intptr_t val,void*p,float v){
 Studio*r=(Studio*)f;
 switch(op){
 case 1:dispose(r);return 1;
 case 5:strcpy(p,"Pulse Riser");return 1;
 case 10:if(v>=44100&&v<=192000){r->base.sr=v;r->time.sr=v;}return 1;
 case 12:return 1;
 case 13:*(short**)p=r->bounds;return 1;
 case 14:return attach(r,p);
 case 15:if(r->base.win)DestroyWindow(r->base.win);return 1;
 case 23:return pack(r,p);
 case 24:return unpack(r,p,val);
 case 44:r->base.bypass=!!val;return 1;
 case 26:case 52:return 0;
 case 45:case 48:strcpy(p,"Pulse Riser");return 1;
 case 49:return 2000;
 case 51:return p&&(!strcmp(p,"receiveVstTimeInfo")||!strcmp(p,"bypass"));
 default:return dispatch(f,op,i,val,p,v);}
}
__declspec(dllexport) FX* VSTPluginMain(Call host){
 Studio*r=makeStudio();if(!r)return NULL;
 r->base.host=host;r->base.fx=(FX){.magic=0x56737450,.dispatch=control,.legacy=ac,.set=set,.get=get,.programs=1,.inputs=2,.outputs=2,.flags=49,.ratio=1,.id=0x50725232,.version=2000,.process=pr};return &r->base.fx;
}
#else
#include "vst3.h"
#define V(a) Steinberg_Vst_##a
#define B(a) Steinberg_##a
typedef struct Bundle Bundle;
typedef struct{void*vt;Bundle*owner;} Face;
struct Bundle{Face comp,proc,edit,view,req;LONG refs;Studio*r;int sr,side;};
#define OBJ ((Face*)p)->owner
#define INST OBJ->r
#define MATCH(a) !memcmp(iid,a,16)
static unsigned retain(void*p){return InterlockedIncrement(&OBJ->refs);}
static unsigned dropRef(void*p){Bundle*o=OBJ;LONG n=InterlockedDecrement(&o->refs);if(!n){dispose(o->r);free(o);}return n;}
static int query(void*p,const char*iid,void**out){
 *out=NULL;if(p==&OBJ->view){if(MATCH(B(IPlugView_iid))||MATCH(B(FUnknown_iid)))*out=p;}
 else if(MATCH(B(FUnknown_iid))||MATCH(B(IPluginBase_iid))||MATCH(V(IComponent_iid)))*out=&OBJ->comp;
 else if(MATCH(V(IAudioProcessor_iid)))*out=&OBJ->proc;
 else if(MATCH(V(IEditController_iid)))*out=&OBJ->edit;
 else if(MATCH(V(IProcessContextRequirements_iid)))*out=&OBJ->req;
 if(!*out)return Steinberg_kNoInterface;retain(p);return 0;
}
static int ok3(void*p){return 0;}
static int init3(void*p,B(FUnknown)*ctx){return 0;}
static int flag3(void*p,uint8_t on){return 0;}
static int noid(void*p,char*id){return 1;}
static int ioMode(void*p,int m){return 0;}
static int countBus(void*p,int type,int dir){return type==0?(dir==0?2:1):0;}
static int busInfo(void*p,int type,int dir,int i,struct V(BusInfo)*b){
 if(type||i<0||i>(dir==0))return 1;memset(b,0,sizeof(*b));b->direction=dir;b->channelCount=2;b->flags=1;
 if(i){b->busType=1;b->flags=0;memcpy(b->name,L"Duck key",18);}else memcpy(b->name,L"Stereo",14);return 0;}
static int routing(void*p,struct V(RoutingInfo)*a,struct V(RoutingInfo)*b){return 1;}
static int activate(void*p,int t,int d,int i,uint8_t on){if(t||i<0||i>(d==0))return 1;if(i)OBJ->side=on;return 0;}
static int readState(void*p,B(IBStream)*s){
 int n=0,read=0;if(!s||s->lpVtbl->read(s,&n,4,&read)||read!=4||n<sizeof(Snapshot)||n>465000000)return 1;
 void*buf=malloc(n);if(!buf)return 1;
 int success=!s->lpVtbl->read(s,buf,n,&read)&&read==n&&unpack(INST,buf,n);free(buf);return !success;}
static int writeState(void*p,B(IBStream)*s){
 void*buf;int n=pack(INST,&buf),w=0;return !s||!n||s->lpVtbl->write(s,&n,4,&w)||w!=4||s->lpVtbl->write(s,buf,n,&w)||w!=n;}
static V(IComponentVtbl) compVT={query,retain,dropRef,init3,ok3,noid,ioMode,countBus,busInfo,routing,activate,flag3,readState,writeState};
static int buses(void*p,uint64_t*in,int ni,uint64_t*out,int no){return (ni!=1&&ni!=2)||no!=1||*in!=3||*out!=3||(ni==2&&in[1]!=3);}
static int arrangement(void*p,int dir,int i,uint64_t*a){*a=3;return i<0||i>(dir==0);}
static int sampleSize(void*p,int size){return !!size;}
static unsigned zero3(void*p){return 0;}
static int setup3(void*p,struct V(ProcessSetup)*s){
 if(s->symbolicSampleSize||!(s->sampleRate>=44100&&s->sampleRate<=192000))return 1;
 OBJ->sr=(int)s->sampleRate;INST->time.sr=OBJ->sr;return 0;}
static int process3(void*p,struct V(ProcessData)*d){
 V(IParameterChanges)*changes=d->inputParameterChanges;
 if(changes)for(int i=0;i<changes->lpVtbl->getParameterCount(changes);i++){
 V(IParamValueQueue)*q=changes->lpVtbl->getParameterData(changes,i);
 if(q&&q->lpVtbl->getParameterId(q)==1){int count=q->lpVtbl->getPointCount(q),offset;double val;
 if(count>0&&!q->lpVtbl->getPoint(q,count-1,&offset,&val))INST->base.bypass=val>=.5;}}
 if(d->numSamples<=0||!d->numInputs||!d->numOutputs)return 0;
 if(d->symbolicSampleSize||d->inputs->numChannels!=2||d->outputs->numChannels!=2)return 1;
 struct V(ProcessContext)*c=d->processContext;
 ClockInfo t=c?transport(OBJ->sr,c->state,c->tempo,c->projectTimeMusic,c->timeSigNumerator,c->timeSigDenominator):(ClockInfo){OBJ->sr,4,4,0,0};
 INST->side=OBJ->side&&d->numInputs>=2&&d->inputs[1].numChannels==2?d->inputs[1].Steinberg_Vst_AudioBusBuffers_channelBuffers32:NULL;
 if(INST->side&&(!INST->side[0]||!INST->side[1]))INST->side=NULL;
 audioBlock(INST,d->inputs->Steinberg_Vst_AudioBusBuffers_channelBuffers32,d->outputs->Steinberg_Vst_AudioBusBuffers_channelBuffers32,d->numSamples,t,0);
 INST->side=NULL;d->outputs->silenceFlags=0;return 0;}
static V(IAudioProcessorVtbl) procVT={query,retain,dropRef,buses,arrangement,sampleSize,zero3,setup3,flag3,process3,zero3};
static unsigned needs(void*p){return 0x4c4;}
static V(IProcessContextRequirementsVtbl) reqVT={query,retain,dropRef,needs};
static int platform(void*p,const char*t){return !t||strcmp(t,"HWND")!=0;}
static int mount(void*p,void*parent,const char*t){return platform(p,t)||!attach(INST,parent);}
static int detach(void*p){if(INST->base.win)DestroyWindow(INST->base.win);return 0;}
static int wheel(void*p,float v){return 1;}
static int key3(void*p,int16_t k,int16_t code,int16_t mod){return 1;}
static int getSize(void*p,struct B(ViewRect)*b){*b=(struct B(ViewRect)){0,0,INST->bounds[3],INST->bounds[2]};return 0;}
static int constrain(void*p,struct B(ViewRect)*b){b->right=b->left+bound(b->right-b->left,640,1975);b->bottom=b->top+(int)round((b->right-b->left)*RH/(double)RW);return 0;}
static int resize3(void*p,struct B(ViewRect)*b){
 int w=b->right-b->left,h=b->bottom-b->top;if(w<1||w>4096||h<1||h>4096)return 1;
 INST->bounds[3]=w;INST->bounds[2]=h;if(INST->base.win)MoveWindow(INST->base.win,0,0,w,h,TRUE);return 0;}
static int frame3(void*p,B(IPlugFrame)*f){return 0;}
static B(IPlugViewVtbl) viewVT={query,retain,dropRef,platform,mount,detach,wheel,key3,key3,getSize,resize3,flag3,frame3,ok3,constrain};
static int emptyState(void*p,B(IBStream)*s){return 1;}
static int countParam(void*p){return 1;}
static int pInfo(void*p,int i,struct V(ParameterInfo)*info){if(i)return 1;memset(info,0,sizeof(*info));info->id=1;info->stepCount=1;info->flags=65537;memcpy(info->title,L"Bypass",14);memcpy(info->shortTitle,L"Bypass",14);return 0;}
static int pString(void*p,unsigned id,double v,int16_t*s){if(id!=1)return 1;memcpy(s,v>=.5?L"On":L"Off",v>=.5?6:8);return 0;}
static int pValue(void*p,unsigned id,int16_t*s,double*v){if(id!=1||!s)return 1;*v=(s[0]==49||s[1]==110);return 0;}
static double normal(void*p,unsigned id,double v){return v;}
static double getNorm(void*p,unsigned id){return id==1?INST->base.bypass:0;}
static int setNorm(void*p,unsigned id,double v){if(id!=1)return 1;INST->base.bypass=v>=.5;return 0;}
static int handler(void*p,V(IComponentHandler)*h){return 0;}
static B(IPlugView)*view3(void*p,const char*name){if(!name||strcmp(name,"editor"))return NULL;retain(p);return (void*)&OBJ->view;}
static V(IEditControllerVtbl) editorVT={query,retain,dropRef,init3,ok3,emptyState,emptyState,emptyState,countParam,pInfo,pString,pValue,normal,normal,getNorm,setNorm,handler,view3};
static const B(TUID) riserID=SMTG_INLINE_UID(0x5761352A,0x34484102,0xBB1F5372,0x50525332);
static int fq(void*p,const char*iid,void**out){*out=MATCH(B(FUnknown_iid))||MATCH(B(IPluginFactory_iid))?p:NULL;return *out?0:Steinberg_kNoInterface;}
static unsigned keep(void*p){return 1;}
static int factoryInfo(void*p,struct B(PFactoryInfo)*i){memset(i,0,sizeof(*i));strcpy(i->vendor,"Pulse FX");return 0;}
static int classes(void*p){return 1;}
static int klass(void*p,int idx,struct B(PClassInfo)*i){
 if(idx)return 1;memset(i,0,sizeof(*i));memcpy(i->cid,riserID,16);i->cardinality=0x7fffffff;strcpy(i->name,"Pulse Riser");strcpy(i->category,"Audio Module Class");return 0;}
static int create3(void*p,const char*cid,const char*iid,void**out){
 *out=NULL;if(memcmp(cid,riserID,16))return 1;
 Bundle*o=calloc(1,sizeof(*o));if(!o)return 1;o->refs=1;o->sr=44100;o->r=makeStudio();if(!o->r){free(o);return 1;}
 o->comp=(Face){&compVT,o};o->proc=(Face){&procVT,o};o->edit=(Face){&editorVT,o};o->view=(Face){&viewVT,o};o->req=(Face){&reqVT,o};
 int rc=query(&o->comp,iid,out);dropRef(&o->comp);return rc;}
static B(IPluginFactoryVtbl) factoryVT={fq,keep,keep,factoryInfo,classes,klass,create3};
static B(IPluginFactory) factory={&factoryVT};
__declspec(dllexport) B(IPluginFactory)*GetPluginFactory(void){return &factory;}
__declspec(dllexport) _Bool InitDll(void){return 1;}
__declspec(dllexport) _Bool ExitDll(void){return 1;}
#endif
