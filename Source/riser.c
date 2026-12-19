#define RISER
#define VERB
#include "effects.c"
#include <commdlg.h>
#include "engine.h"
#define RW 790
#define RH 646
#define MAXSECONDS 120
typedef struct {
 Unit base;
 Settings s,ab,hist[48],job;
 Clip raw,edit,next;
 ClockInfo time,clock;
 int page,histpos,histmax,other,rawView;volatile LONG mono,loop;int format,zoom,anchor,dragIndex,originY,dirty,dragging,advanced;
 volatile LONG play;int fade,stopping;int dryFade;double playStart,playEnd; volatile LONG clockID;ClockInfo shown;int tick;
 volatile double cursor;
 unsigned fav;
 uint64_t locks;
 float dragValue;
 HANDLE thread;
 int action,ok;
 wchar_t file[MAX_PATH],result[MAX_PATH];
 char info[120];
 void*chunk;float*key;float**side;int keyed;
 short bounds[4];
} Studio;
static int loadAudio(const wchar_t*path,Clip*d){
 FILE*f=_wfopen(path,L"rb");if(!f)return 0;
 uint32_t head[3],pair[2];uint16_t fmt[24]={0};int off=0,len=0;
 if(fread(head,4,3,f)!=3||head[0]!=0x46464952||head[2]!=0x45564157)goto bad;
 while(fread(pair,4,2,f)==2){
 if(pair[1]>400000000||ftell(f)>500000000)goto bad;
 long end=ftell(f)+pair[1]+(pair[1]&1);
 if(pair[0]==0x20746d66&&pair[1]>=16){
 int bytes=pair[1]>48?48:pair[1];if(fread(fmt,1,bytes,f)!=bytes)goto bad;
 if(fmt[0]==65534&&bytes>=40)fmt[0]=fmt[12];}
 if(pair[0]==0x61746164){off=ftell(f);len=pair[1];}
 if(off&&fmt[0])break;if(fseek(f,end,SEEK_SET))goto bad;
 }
 int sr=fmt[2]+((unsigned)fmt[3]<<16),ch=fmt[1],bits=fmt[7],stride=fmt[6];
 if(!off||sr<8000||sr>192000||ch<1||ch>2||stride!=ch*bits/8||
 !((fmt[0]==1&&(bits==16||bits==24||bits==32))||(fmt[0]==3&&bits==32)))goto bad;
 int n=len/stride;if(n<1||n>sr*MAXSECONDS||fseek(f,off,SEEK_SET))goto bad;
 float*y=malloc(n*8);if(!y)goto bad;
 for(int i=0;i<n;i++){
 for(int k=0;k<ch;k++){
 unsigned u=0;if(fread(&u,1,bits/8,f)!=bits/8){free(y);goto bad;}
 float z;if(fmt[0]==3)memcpy(&z,&u,4);else z=(int32_t)(u<<(32-bits))/2147483648.f;
 y[2*i+k]=clean(z);}
 if(ch==1)y[i*2+1]=y[i*2];}
 fclose(f);*d=(Clip){.data=y,.n=n,.sr=sr};analyse(d);
 if(d->peak<1e-9){free(y);*d=(Clip){0};return 0;}return 1;
 bad:fclose(f);return 0;
}
static int saveAudio(const wchar_t*path,Clip*d,int pcm){
 if(!d->n)return 0;
 FILE*f=_wfopen(path,L"wb");if(!f)return 0;
 DWORD bytes=pcm?6:8,size=d->n*bytes;
 DWORD hdr[]={0x46464952,36+size,0x45564157,0x20746d66,16,pcm?0x20001:0x20003,d->sr,bytes*d->sr,pcm?0x180006:0x200008,0x61746164,size};
 int ok=fwrite(hdr,1,44,f)==44;
 if(!pcm)ok=ok&&fwrite(d->data,8,d->n,f)==d->n;
 else{
 unsigned rng=9817;
 for(int i=0;i<d->n*2&&ok;i++){
 rng=rng*1664525+1013904223;float a=(rng>>8)/16777216.f;
 rng=rng*1664525+1013904223;
 int val=(int)lrintf(bound(d->data[i]*8388608.f+a-(rng>>8)/16777216.f,-8388608,8388607));
 ok=fwrite(&val,1,3,f)==3;}}
 return fclose(f)==0&&ok;
}
static void message(Studio*r,const char*s){snprintf(r->info,sizeof r->info,"%s",s);}
static void remember(Studio*r){
 if(!memcmp(&r->s,&r->hist[r->histpos],sizeof(Settings)))return;
 if(r->histpos==47){memmove(r->hist,r->hist+1,47*sizeof(Settings));r->histpos--;}
 r->histmax=++r->histpos;r->hist[r->histpos]=r->s;r->dirty=1;
}
static void region(Studio*r,int mode){
 Clip*c=&r->raw;if(!c->n)return;
 int a=0,b=c->n;
 if(mode==1){a=c->onset;b=a+c->sr/3;}
 if(mode==2){a=c->vowel-c->sr/12;b=c->vowel+c->sr/5;}
 if(mode==3){
 a=c->vowel-c->sr/6;b=c->vowel+c->sr/4;
 if(a<c->onset&&c->onset<=c->vowel)a=c->onset;}
 r->s.start=clip((float)a/c->n);r->s.end=clip((float)b/c->n);r->zoom=0;remember(r);
}
static void stopPreview(Studio*r){
 AcquireSRWLockExclusive(&r->base.lock);r->play=0;r->cursor=0;r->fade=r->stopping=0;ReleaseSRWLockExclusive(&r->base.lock);
}
static void audition(Studio*r){
 AcquireSRWLockExclusive(&r->base.lock);
 if(r->play)r->stopping=1;
 else if(!r->base.armed){
 r->play=r->rawView?1:2;r->playStart=r->rawView?r->s.start*r->raw.n:0;r->playEnd=r->rawView?r->s.end*r->raw.n:r->edit.n;r->cursor=r->playStart;r->fade=r->stopping=0;
 if(!(r->rawView?r->raw.n:r->edit.n))r->play=0;}
 ReleaseSRWLockExclusive(&r->base.lock);
}
static void audioBlock(Studio*r,float**in,float**out,int n,ClockInfo t,int add){
 Unit*u=&r->base;
 int access=TryAcquireSRWLockExclusive(&u->lock);
 if(access){
 InterlockedIncrement(&r->clockID);r->time=t;InterlockedIncrement(&r->clockID);
 if(u->armed&&u->rate!=t.sr)u->armed=0;
 if(u->armed){
 int pos=u->frames;
 for(int i=0;i<n&&pos<t.sr*30;i++){
 float l=clean(in[0][i]),z=clean(in[1][i]);
 if(!pos&&fabsf(l)+fabsf(z)<1e-6)continue;
 if(r->key&&r->side){r->keyed=1;r->key[pos]=fmaxf(fabsf(clean(r->side[0][i])),fabsf(clean(r->side[1][i])));}
 u->take[pos*2]=l;u->take[pos*2+1]=z;pos++;}
 u->frames=pos;if(pos==t.sr*30)u->armed=0;}}
 for(int i=0;i<n;i++){
 float a=clean(in[0][i]),b=clean(in[1][i]);
 if(u->bypass){if(r->dryFade<128)r->dryFade++;}else if(r->dryFade>0)r->dryFade--;
 if(access&&r->play){
 Clip*c=r->play==1?&r->raw:&r->edit;
 double end=r->playEnd,start=r->playStart;
 if(r->cursor>=end){if(r->loop&&!r->stopping)r->cursor=start;else r->stopping=1;}
 if(r->stopping){if(--r->fade<=0)r->play=r->stopping=r->fade=0;}
 else if(r->fade<128)r->fade++;
 float g=r->fade/128.f*(1-r->dryFade/128.f);
 float l=readAt(c->data,c->n,r->cursor,0),z=readAt(c->data,c->n,r->cursor,1);
 if(r->mono)l=z=.5f*(l+z);
 if(r->play==1){float e=clip((end-r->cursor)/100)*clip((r->cursor-start)/100);l*=e;z*=e;}
 if(g>=1){a=l;b=z;}else{a+=g*(l-a);b+=g*(z-b);}r->cursor+=(double)c->sr/t.sr;
 }
 out[0][i]=a+(add?out[0][i]:0);out[1][i]=b+(add?out[1][i]:0);}
 if(access)ReleaseSRWLockExclusive(&u->lock);
}
static DWORD WINAPI runJob(void*arg){
 Studio*r=arg;r->ok=0;
 if(r->action==1)r->ok=loadAudio(r->file,&r->next);
 if(r->action==2){
 r->ok=generate(&r->raw,&r->next,r->job,r->clock);
 if(r->ok){
 wchar_t dir[MAX_PATH];GUID id={0};CoCreateGuid(&id);
 if(SUCCEEDED(SHGetFolderPathW(NULL,CSIDL_PERSONAL,NULL,SHGFP_TYPE_CURRENT,dir))&&wcslen(dir)<150){
 wcscat(dir,L"\\Pulse FX Renders");CreateDirectoryW(dir,NULL);
 double bpm=r->clock.bpm>0?r->clock.bpm:r->job.p[BPM];
 swprintf(r->result,MAX_PATH,L"%ls\\Pulse %hs %hs %hs %.2fBPM v%02d %08lx%04x.wav",dir,modes[r->job.mode],(const char*[]){"1-32","1-16","1-8","1-4","half-bar","1bar","2bars","4bars","8bars"}[r->job.len],feels[r->job.feel],bpm,r->job.var,id.Data1,id.Data2);
 if(!saveAudio(r->result,&r->next,r->format))r->result[0]=0;
 }}}
 if(r->action==3)r->ok=saveAudio(r->file,&r->edit,r->format);
 if(r->action==4){analyse(&r->next);r->ok=r->next.peak>1e-9;}
 return 0;
}
static ClockInfo clockNow(Studio*r){
 ClockInfo t;LONG seq;
 do{seq=InterlockedCompareExchange(&r->clockID,0,0);t=r->time;MemoryBarrier();}
 while((seq&1)||seq!=r->clockID);return t;
}
static void startJob(Studio*r,int action){
 if(r->thread)return;
 stopPreview(r);
 if(action==2&&!r->raw.n){message(r,"Capture or import a WAV first.");return;}
 r->job=r->s;r->action=action;r->result[0]=0;
 r->clock=clockNow(r);
 r->thread=CreateThread(NULL,0,runJob,r,0,NULL);
 if(!r->thread){free(r->next.key);free(r->next.data);r->next=(Clip){0};message(r,"Cannot start worker.");}
 else message(r,action==2?"Rendering...":"Processing...");
}
static void finishJob(Studio*r,DWORD wait){
 if(!r->thread||WaitForSingleObject(r->thread,wait)!=WAIT_OBJECT_0)return;
 CloseHandle(r->thread);r->thread=NULL;
 if(!r->ok){free(r->next.key);free(r->next.data);r->next=(Clip){0};message(r,r->action==2?"Check silence, range and duration (max 120 s).":"Check WAV format, content and file access.");return;}
 if(r->action==3){wcscpy(r->base.path,r->file);message(r,"Saved WAV");return;}
 stopPreview(r);
 if(r->action==2){
 free(r->edit.data);r->edit=r->next;r->rawView=r->zoom=r->dirty=0;wcscpy(r->base.path,r->result);
 message(r,r->result[0]?"Ready to drag":"Use Save WAV");}
 else{
 free(r->raw.key);free(r->raw.data);r->raw=r->next;free(r->edit.data);r->edit=(Clip){0};r->base.path[0]=0;
 r->rawView=1;region(r,0);message(r,"Drag across the source to select a region.");}
 r->next=(Clip){0};
}
static void finishCapture(Studio*r){
 Unit*u=&r->base;AcquireSRWLockExclusive(&u->lock);u->armed=0;
 int n=u->frames;u->frames=0;float*p=u->take;u->take=NULL;ReleaseSRWLockExclusive(&u->lock);
 if(!n){free(p);message(r,"No audio detected.");return;}
 r->next=(Clip){.data=p,.key=r->keyed?r->key:NULL,.n=n,.sr=u->rate};if(r->keyed)r->key=NULL;r->keyed=0;startJob(r,4);
}
typedef struct {uint32_t magic,version;Settings s,ab;int n,sr,m,rate,format;unsigned fav;uint64_t locks;} Snapshot;
static int pack(Studio*r,void**out){
 finishJob(r,INFINITE);
 Snapshot h={0x32524650,1,r->s,r->ab,r->raw.n,r->raw.sr,r->edit.n,r->edit.sr,r->format|(r->base.bypass?2:0)|(r->raw.key?4:0),r->fav,r->locks};
 int len=sizeof h+8*(h.n+h.m)+((h.format&4)?4*h.n:0);
 free(r->chunk);r->chunk=malloc(len);if(!r->chunk)return 0;
 char*p=r->chunk;memcpy(p,&h,sizeof h);p+=sizeof h;
 if(h.n)memcpy(p,r->raw.data,h.n*8);if(h.m)memcpy(p+h.n*8,r->edit.data,h.m*8);if(r->raw.key)memcpy(p+(h.n+h.m)*8,r->raw.key,h.n*4);
 *out=r->chunk;return len;
}
static int valid(Settings*s){
 for(int i=0;i<NPAR;i++)if(!isfinite(s->p[i])||s->p[i]<spec[i].lo||s->p[i]>spec[i].hi)return 0;
 return s->start>=0&&s->end<=1&&s->start<s->end&&(unsigned)s->mode<3&&(unsigned)s->preset<15&&(unsigned)s->len<9&&(unsigned)s->feel<3&&(unsigned)s->room<8&&s->var>=1&&s->var<100000;
}
static int unpack(Studio*r,const void*p,int len){
 Snapshot h;if(!p||len<(int)sizeof h)return 0;memcpy(&h,p,sizeof h);
 if(h.magic!=0x32524650||h.version!=1||!valid(&h.s)||!valid(&h.ab)||(unsigned)h.n>23040000||(unsigned)h.m>23040000||
 (h.n&&(h.sr<8000||h.sr>192000))||(h.m&&(h.rate<44100||h.rate>192000))||len!=sizeof h+8*(h.n+h.m)+((h.format&4)?4*h.n:0))return 0;
 Clip a={.n=h.n,.sr=h.sr},b={.n=h.m,.sr=h.rate};
 a.data=malloc(h.n*8);b.data=malloc(h.m*8);
 if((h.n&&!a.data)||(h.m&&!b.data)){free(a.data);free(b.data);return 0;}
 const char*q=(const char*)p+sizeof h;
 if(h.n)memcpy(a.data,q,h.n*8);if(h.m)memcpy(b.data,q+h.n*8,h.m*8);
 if(h.format&4){a.key=malloc(h.n*4);if(!a.key){free(a.data);free(b.data);return 0;}memcpy(a.key,q+(h.n+h.m)*8,h.n*4);for(int i=0;i<h.n;i++)a.key[i]=fabsf(clean(a.key[i]));}
 for(int i=0;i<2*h.n;i++)a.data[i]=clean(a.data[i]);for(int i=0;i<2*h.m;i++)b.data[i]=clean(b.data[i]);
 analyse(&a);analyse(&b);finishJob(r,INFINITE);stopPreview(r);
 AcquireSRWLockExclusive(&r->base.lock);r->base.armed=0;r->base.frames=0;ReleaseSRWLockExclusive(&r->base.lock);
 free(r->raw.key);free(r->raw.data);free(r->edit.data);r->raw=a;r->edit=b;r->base.path[0]=0;r->dirty=0;
 r->tick=1;r->histpos=r->histmax=0;r->s=r->hist[0]=h.s;r->ab=h.ab;r->format=h.format&1;r->base.bypass=!!(h.format&2);r->fav=h.fav;r->locks=h.locks;r->rawView=!h.m;r->zoom=0;
 message(r,"Restored. Save WAV to enable dragging.");return 1;
}
static Studio*makeStudio(void){
 Studio*r=calloc(1,sizeof(Studio));if(!r)return NULL;
 r->base.sr=44100;r->base.bpm=120;r->time=(ClockInfo){44100,4,4,0,0};
 r->s=r->hist[0]=r->ab=preset(0);r->rawView=1;r->dragIndex=-1;
 r->bounds[2]=RH;r->bounds[3]=RW;message(r,"Import a WAV or capture the mixer input.");return r;
}
static void dispose(Studio*r){
 if(r->base.win)DestroyWindow(r->base.win);
 finishJob(r,INFINITE);free(r->key);free(r->base.take);free(r->raw.key);free(r->raw.data);free(r->edit.data);free(r->chunk);free(r);
}
#ifndef ENGINE_ONLY
#include "studio.h"
#include "host.h"
#endif
