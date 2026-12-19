#define WIN32_LEAN_AND_MEAN
#define COBJMACROS
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <ole2.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
typedef struct FX FX;
typedef intptr_t (*Call)(FX*,int,int,intptr_t,void*,float);
typedef void (*Audio)(FX*,float**,float**,int);
struct FX {
 int magic; Call dispatch; Audio legacy;
 void (*set)(FX*,int,float); float (*get)(FX*,int);
 int programs,params,inputs,outputs,flags;
 void *reserved[2]; int latency,rq,oq; float ratio;
 void *obj,*user; int id,version; Audio process; void *dbl; char future[56];
};
typedef struct {double pos,sr,ns,ppq,bpm,bar,start,end;int num,den,offset,fps,clock,flags;} Time;
#ifdef VERB
#define NAME "Bloom Reverb"
#define ID 0x426d5239
#define ACC RGB(194,166,255)
static const char *labels[]={"Open","Rise","Decay","Tone","Mix"};
static float init[]={1,.38,.49,.6,.45};
#else
#define NAME "Slice Stutter"
#define ID 0x536c5339
#define ACC RGB(98,237,196)
static const char *labels[]={"Repeat","Rate","Gate","Edge","Mix"};
static float init[]={0,.5,.82,.25,1};
static const char *rates[]={"1/4","1/8","1/8 T","1/16","1/16 T","1/32","1/64"};
static float beats[]={1,.5,1.f/3,.25,1.f/6,.125,.0625};
#endif
typedef struct {
 FX fx; float*take; SRWLOCK lock; volatile LONG frames,armed; int rate,mode,err; double tempo; wchar_t path[MAX_PATH];
 Call host; volatile float p[5]; volatile int bypass;
 HBITMAP bg; int startY,count;float startV,peak; volatile LONG wave[256],head; HWND win; int drag; float sr,mix,env; double bpm;
#ifdef VERB
 float line[8][16384],lp[8]; int idx[8],len[8];
#else
 float loop[2][576000]; int pos,active,size,held,captured;
#endif
} Unit;
static float clean(float x){return isfinite(x)?fmaxf(-32,fminf(32,x)):0;}
static float clip(float v){return v>1?1:v>0?v:0;}
static void set(FX*f,int i,float v){if((unsigned)i<5)((Unit*)f)->p[i]=clip(v);}
static float get(FX*f,int i){return (unsigned)i<5?((Unit*)f)->p[i]:0;}
static void reset(Unit*u){
 u->env=0;u->mix=u->p[4];
#ifdef VERB
 static const float ms[]={23.47,27.83,31.13,34.31,37.93,41.71,44.59,49.37};
 memset(u->line,0,sizeof(u->line));memset(u->lp,0,sizeof(u->lp));
 for(int i=0;i<8;i++){u->idx[i]=0;u->len[i]=(int)(ms[i]*.001*u->sr)|1;}
#else
 u->pos=u->active=u->held=0;
#endif
}
static void capture(Unit*u,float**in,int n){
 if(!u->armed||!TryAcquireSRWLockExclusive(&u->lock))return;
 if(u->armed&&u->rate==u->sr){
 int j=0;
 if(!u->frames){
 while(j<n&&fabsf(in[0][j])+fabsf(in[1][j])<.0001f)j++;
 if(j<n)u->tempo=u->bpm;
 }
 int pos=u->frames;
 for(;j<n&&pos<u->rate*30;j++,pos++){
 u->take[2*pos]=clean(in[0][j]);u->take[2*pos+1]=clean(in[1][j]);
 }
 u->frames=pos;if(pos==u->rate*30)u->armed=0;
 }else u->armed=0;
 ReleaseSRWLockExclusive(&u->lock);
}
static void listen(Unit*u){
 AcquireSRWLockExclusive(&u->lock);
 if(u->armed)u->armed=0;
 else{
 int rate=(int)u->sr;float*p=malloc((size_t)rate*30*8);
 if(!p)u->err=1;
 else{free(u->take);u->take=p;u->rate=rate;u->frames=0;u->err=0;u->path[0]=0;u->armed=1;}
 }
 ReleaseSRWLockExclusive(&u->lock);
}
static void render(FX*f,float**in,float**out,int n,int add){
 Unit*u=(Unit*)f;float sr=u->sr,sm=1/(.004f*sr);
 float a=get(f,0),b=get(f,1),c=get(f,2),d=get(f,3),mix=get(f,4);
 if(u->bypass)a=0;
#ifdef VERB
 Time*bt=u->host?(Time*)u->host(f,7,0,1024,NULL,0):NULL;
 if(bt&&(bt->flags&1024)&&bt->bpm>=20&&bt->bpm<=500)u->bpm=bt->bpm;
#endif
#ifdef VERB
 float rise=1/(sr*(.01f+5.99f*b*b)),fall=1/(sr*.08f);
 float gain[8],tone=1-expf(-6.283185f*(600+15000*d*d)/sr);
 for(int i=0;i<8;i++)gain[i]=powf(.001f,u->len[i]/(sr*(.4f+11.6f*c*c)));
#else
 Time*t=u->host?(Time*)u->host(f,7,0,1024,NULL,0):NULL;
 if(t&&(t->flags&1024)&&t->bpm>=20&&t->bpm<=500)u->bpm=t->bpm;
 int size=(int)(sr*60/u->bpm*beats[(int)(6*b+.5f)]+.5);
 if(a>=.5f&&!u->held){u->active=1;u->pos=0;u->size=u->captured=size;u->env=0;}
 u->held=a>=.5f;
 int end=(int)(u->size*(.15+.85*c)),edge=(int)(sr*(.0005+.0145*d*d));
 if(edge>end/2)edge=end/2;
#endif
 if(u->armed)capture(u,in,n);
 for(int j=0;j<n;j++){
 float l=clean(in[0][j]),r=clean(in[1][j]),x=l,y=r;
 u->mix+=sm*(mix-u->mix);
#ifdef VERB
 u->env+=fmaxf(-fall,fminf(rise,a-u->env));
 float sum=0,L=0,R=0;
 for(int i=0;i<8;i++){
 float z=u->line[i][u->idx[i]];
 u->lp[i]+=tone*(z-u->lp[i]);
 if(fabsf(u->lp[i])<1e-25f)u->lp[i]=0;
 sum+=u->lp[i]; L+=(i&2)?z:-z;R+=(i&4)?z:-z;
 }
 for(int i=0;i<8;i++){
 float input=(i&1?r:l)*.31f;
 u->line[i][u->idx[i]]=input+gain[i]*(u->lp[i]-.25f*sum);
 if(++u->idx[i]>=u->len[i])u->idx[i]=0;
 }
 float wet=u->mix*u->env;
 x=l*(1-wet)+.44f*L*wet;y=r*(1-wet)+.44f*R*wet;
#else
 if(u->active){
 int p=u->pos;
 if(u->active==1){u->loop[0][p]=l;u->loop[1][p]=r;}
 float g=clip((float)p/edge)*clip((float)(end-p)/edge);
 u->env=clip(u->env+(u->held?sm:-sm));
 x+=u->mix*u->env*(g*u->loop[0][p]-l);
 y+=u->mix*u->env*(g*u->loop[1][p]-r);
 if(++u->pos>=u->size){u->pos=0;u->active=2;u->size=size<u->captured?size:u->captured;end=(int)(u->size*(.15+.85*c));}
 if(!u->held&&u->env==0)u->active=0;
 }
#endif
 float pk=fmaxf(fabsf(x),fabsf(y));if(pk>u->peak)u->peak=pk;
 if(++u->count>=(int)(sr/140)){u->wave[u->head]=(LONG)(1000*clip(u->peak));u->head=(u->head+1)&255;u->peak=0;u->count=0;}
 out[0][j]=x+(add?out[0][j]:0);out[1][j]=y+(add?out[1][j]:0);
 }
}
static void process(FX*f,float**a,float**b,int n){render(f,a,b,n,0);}
static int applyTake(Unit*u){
 AcquireSRWLockExclusive(&u->lock);u->armed=0;int n=u->frames;ReleaseSRWLockExclusive(&u->lock);
 if(!n)return 0;
 u->path[0]=0;
 Unit*v=calloc(1,sizeof(Unit));if(!v)return 0;
 v->sr=u->rate;v->bpm=u->tempo;
 for(int i=0;i<5;i++)v->p[i]=u->p[i];
 int total=n,period=n;
#ifdef VERB
 total+=(int)((.4+11.6*v->p[2]*v->p[2])*v->sr);
#else
 v->p[0]=1;
 if(u->mode)period=(int)(v->sr*60/v->bpm+.5);
 int slice=(int)(v->sr*60/v->bpm*beats[(int)(6*v->p[1]+.5)]+.5);
 if(n<2*slice){total=4*slice;period=total;}
#endif
 reset(v);
 float*pcm=malloc((size_t)total*8);if(!pcm){free(v);return 0;}
 float a[512],b[512],*io[]={a,b};
 for(int pos=0;pos<total;){
 int len=total-pos;if(len>512)len=512;
#ifndef VERB
 if(period-pos%period<len)len=period-pos%period;
 if(!(pos%period))reset(v);
#endif
 for(int j=0;j<len;j++){
 int at=pos+j;
#ifdef VERB
 if(u->mode)at=n-1-at;
#endif
 a[j]=at>=0&&at<n?u->take[2*at]:0;b[j]=at>=0&&at<n?u->take[2*at+1]:0;
 }
 process(&v->fx,io,io,len);
 for(int j=0;j<len;j++){
 int at=pos+j;
#ifdef VERB
 if(u->mode)at=total-1-at;
#endif
 float fade=clip((total-1-at)/(.003f*v->sr));
 pcm[2*at]=a[j]*fade;pcm[2*at+1]=b[j]*fade;
 }
 pos+=len;
 }
 free(v);
 wchar_t dir[MAX_PATH]={0},file[MAX_PATH];
#ifdef TEST_CAPTURE
 GetFullPathNameW(L"work",MAX_PATH,dir,NULL);
#else
 if(FAILED(SHGetFolderPathW(NULL,CSIDL_PERSONAL,NULL,SHGFP_TYPE_CURRENT,dir))||wcslen(dir)>175){free(pcm);return 0;}
#endif
 wcscat(dir,L"\\Pulse FX Renders");CreateDirectoryW(dir,NULL);
 SYSTEMTIME t;GetLocalTime(&t);
 HANDLE h=INVALID_HANDLE_VALUE;
 for(int i=0;i<100&&h==INVALID_HANDLE_VALUE;i++){
 swprintf(file,MAX_PATH,L"%ls\\%hs %04d-%02d-%02d %02d%02d%02d-%03d-%02d.wav",dir,NAME,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,i);
 h=CreateFileW(file,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
 }
 if(h==INVALID_HANDLE_VALUE){free(pcm);return 0;}
 DWORD size=total*8,w=0;
 DWORD hdr[]={0x46464952,36+size,0x45564157,0x20746d66,16,0x20003,u->rate,8*u->rate,0x200008,0x61746164,size};
 int ok=WriteFile(h,hdr,44,&w,NULL)&&w==44&&WriteFile(h,pcm,size,&w,NULL)&&w==size;
 CloseHandle(h);free(pcm);
 if(ok)wcscpy(u->path,file);else DeleteFileW(file);
 return ok;
}
static void dragWav(Unit*u){
 if(!u->path[0])return;
 HRESULT co=OleInitialize(NULL);
 PIDLIST_ABSOLUTE id=ILCreateFromPathW(u->path);
 IShellFolder*folder=NULL;PCUITEMID_CHILD item=NULL;IDataObject*data=NULL;DWORD effect=0;
 if(id&&SUCCEEDED(SHBindToParent(id,&IID_IShellFolder,(void**)&folder,&item))){
 if(SUCCEEDED(IShellFolder_GetUIObjectOf(folder,u->win,1,&item,&IID_IDataObject,NULL,(void**)&data))){
 SHDoDragDrop(u->win,data,NULL,DROPEFFECT_COPY,&effect);IDataObject_Release(data);
 }
 IShellFolder_Release(folder);}
 if(id)ILFree(id);
 if(SUCCEEDED(co))OleUninitialize();
}
static void legacy(FX*f,float**a,float**b,int n){render(f,a,b,n,1);}
static void display(int i,float v,char*s){
#ifdef VERB
 if(i==1||i==2){snprintf(s,8,"%.2fs",i==1?.01+5.99*v*v:.4+11.6*v*v);return;}
#else
 if(i==0){strcpy(s,v>=.5?"ON":"OFF");return;}
 if(i==1){strcpy(s,rates[(int)(6*v+.5)]);return;}
 if(i==2)v=.15f+.85f*v;
 if(i==3){snprintf(s,8,"%.1fms",.5+14.5*v*v);return;}
#endif
 snprintf(s,8,"%.0f%%",100*v);
}
#define W 560
#define H 648
#define S 2
#define WHITE RGB(246,247,255)
#define MUTED RGB(170,177,201)
#define TRACK RGB(62,66,86)
#ifdef VERB
#define MAIN 0
#define TINT RGB(155,141,255)
#else
#define MAIN 1
#define TINT RGB(85,224,199)
#endif
static short rect[]={0,0,H,W};
static COLORREF blend(COLORREF a,COLORREF b,float t){
 t=clip(t);
 return RGB(GetRValue(a)*(1-t)+GetRValue(b)*t,GetGValue(a)*(1-t)+GetGValue(b)*t,GetBValue(a)*(1-t)+GetBValue(b)*t);
}
static void pill(HDC dc,int x,int y,int w,int h,int r,COLORREF c){
 SetDCBrushColor(dc,c);RoundRect(dc,x*S,y*S,(x+w)*S,(y+h)*S,r*2*S,r*2*S);
}
static void txt(HDC dc,int x,int y,int size,int bold,const char*s,COLORREF color,int align){
 HFONT ft=CreateFontA(-size*S,0,0,0,bold,0,0,0,1,0,0,ANTIALIASED_QUALITY,0,"Segoe UI");
 HGDIOBJ old=SelectObject(dc,ft);SetTextColor(dc,color);SetTextAlign(dc,align|TA_TOP);
 TextOutA(dc,x*S,y*S,s,(int)strlen(s));SelectObject(dc,old);DeleteObject(ft);
}
static void line(HDC dc,float x,float y,float xx,float yy,float weight,COLORREF c){
 HPEN p=CreatePen(PS_SOLID,(int)(weight*S),c);HGDIOBJ old=SelectObject(dc,p);
 MoveToEx(dc,(int)(S*x),(int)(S*y),NULL);LineTo(dc,(int)(S*xx),(int)(S*yy));SelectObject(dc,old);DeleteObject(p);
}
static void radial(HDC dc,float v,float r,float end,float width,COLORREF c){
 double a=(v*1.5+.75)*3.14159265;float x=cos(a),y=sin(a);
 line(dc,280+r*x,297+r*y,280+end*x,297+end*y,width,c);
}
static void backdrop(Unit*u,HDC dc){
 if(u->bg)return;
 BITMAPINFO info={0};info.bmiHeader=(BITMAPINFOHEADER){sizeof(BITMAPINFOHEADER),W*S,-H*S,1,32,BI_RGB};
 DWORD*p=NULL;u->bg=CreateDIBSection(dc,&info,DIB_RGB_COLORS,(void**)&p,NULL,0);if(!p)return;
 for(int j=0;j<H*S;j++)for(int i=0;i<W*S;i++){
 float x=i*.5f-280,y=j*.5f-297,r=sqrtf(x*x+y*y),ny=j*.5f;
 COLORREF c=blend(RGB(19,20,30),RGB(65,68,87),1-r/306);
 if(ny<194&&r>112)c=RGB(14,15,24);
 if(ny<59)c=RGB(23,24,35);
 if(ny>437)c=RGB(25,26,38);
 if(ny>64&&ny<185)c=blend(c,TINT,.25f*expf(-x*x/18500-(ny-127)*(ny-127)/630));
 if(r<112)c=blend(RGB(36,38,54),RGB(71,74,97),.5-y/224);
 if(r<88)c=blend(RGB(8,9,16),c,(r-79)/9);
 if(r<79)c=blend(RGB(107,114,142),RGB(215,219,245),.5f-y/160);
 if(r<77)c=blend(RGB(26,28,43),RGB(103,110,138),.5f+y/154);
 if(r<75)c=blend(RGB(32,34,50),RGB(93,99,127),powf(.5f+y/151,1.45f));
 p[j*W*S+i]=RGB(GetBValue(c),GetGValue(c),GetRValue(c));
 }
}
static void draw(Unit*u,HDC dc){
 backdrop(u,dc);HDC src=CreateCompatibleDC(dc);HGDIOBJ before=SelectObject(src,u->bg);
 BitBlt(dc,0,0,W*S,H*S,src,0,0,SRCCOPY);SelectObject(src,before);DeleteDC(src);
 SetBkMode(dc,TRANSPARENT);SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
 for(int k=0;k<5;k++){int h=(int[]){9,19,29,16,8}[k];pill(dc,23+6*k,30-h/2,4,h,2,TINT);}
 txt(dc,65,13,23,700,NAME,WHITE,TA_LEFT);
 txt(dc,428,21,12,700,"P U L S E   F X",MUTED,TA_RIGHT);
 pill(dc,457,14,80,31,15,RGB(45,47,64));txt(dc,497,20,13,600,"Reset",WHITE,TA_CENTER);
 txt(dc,23,71,11,700,"O U T P U T",MUTED,TA_LEFT);
 txt(dc,537,71,11,700,"S T E R E O",MUTED,TA_RIGHT);
 int idx=u->head;
 line(dc,25,127,535,127,1,blend(TRACK,TINT,.35f));
 for(int k=0;k<168;k++){
 float amp=u->wave[(idx-168+k)&255]*.001f;
 float h=45*sqrtf(amp);int x=29+k*3;
 if(h>1){line(dc,x,127-h,x,127+h,2,blend(TINT,WHITE,.35f*k/168));}
 }
 float v=get(&u->fx,MAIN);
 for(int k=0;k<=36;k++)radial(dc,k/36.f,98,k%6?100:104,2,k<=36*v?WHITE:RGB(115,122,151));
 for(int k=0;k<=400;k++)radial(dc,k/400.f,84,88,1.5,k<=400*v?TINT:RGB(69,73,97));
 radial(dc,v,54,70,4,WHITE);
 char s[12];display(MAIN,v,s);
 txt(dc,280,270,33,700,s,WHITE,TA_CENTER);
 txt(dc,280,314,12,700,MAIN?"R A T E":"O P E N",ACC,TA_CENTER);
 txt(dc,280,399,13,500,"Drag vertically   /   Shift for fine control",MUTED,TA_CENTER);
 for(int j=0;j<4;j++){
 int i=j?j+1:1-MAIN,x=24+132*j;float val=get(&u->fx,i);display(i,val,s);
 if(j)line(dc,x-12,459,x-12,518,1,RGB(48,51,68));
 txt(dc,x,453,14,600,labels[i],MUTED,TA_LEFT);
#ifndef VERB
 if(i==0){
 pill(dc,x,481,108,35,17,val>=.5?TINT:TRACK);
 pill(dc,x+(val>=.5?78:5),486,25,25,13,WHITE);
 txt(dc,x+(val>=.5?34:70),488,14,700,s,val>=.5?RGB(13,43,44):WHITE,TA_CENTER);continue;
 }
#endif
 txt(dc,x,473,20,600,s,WHITE,TA_LEFT);
 pill(dc,x,508,108,5,2,TRACK);int px=(int)(val*108);
 if(px)pill(dc,x,508,px,5,2,TINT);
 pill(dc,x+px-5,505,11,11,6,WHITE);
 }
 line(dc,20,535,540,535,1,TRACK);
 char msg[90];
 snprintf(msg,sizeof msg,"%s   %.2f s",u->err?"Could not save":u->armed?(u->frames?"Recording":"Waiting for audio"):u->path[0]?"WAV ready":u->frames?"Captured":"Capture",u->rate?(double)u->frames/u->rate:0.);
 txt(dc,23,548,14,600,msg,u->armed?RGB(255,147,153):WHITE,TA_LEFT);
#ifdef VERB
 const char*mode=u->mode?"Reverse swell":"Forward tail";
#else
 const char*mode=u->mode?"Every beat":"First slice";
#endif
 pill(dc,216,544,146,29,12,TRACK);txt(dc,289,549,13,600,mode,WHITE,TA_CENTER);
 txt(dc,536,549,13,600,"Open folder",u->path[0]?ACC:MUTED,TA_RIGHT);
 for(int k=0;k<3;k++){
 int x=23+174*k,hot=k==0?!u->frames||u->armed:k==1?u->frames&&!u->path[0]:!!u->path[0];
 pill(dc,x,585,166,43,12,hot?TINT:TRACK);
 txt(dc,x+83,596,16,700,k==0?(u->armed?"Stop":"Listen"):k==1?"Apply":"Drag WAV",hot?RGB(14,15,24):WHITE,TA_CENTER);
 }
}
static void paint(Unit*u,HWND w){
 PAINTSTRUCT ps;HDC screen=BeginPaint(w,&ps),dc=CreateCompatibleDC(screen);
 HBITMAP bm=CreateCompatibleBitmap(screen,W*S,H*S);HGDIOBJ old=SelectObject(dc,bm);
 draw(u,dc);SetStretchBltMode(screen,HALFTONE);SetBrushOrgEx(screen,0,0,NULL);
 StretchBlt(screen,0,0,W,H,dc,0,0,W*S,H*S,SRCCOPY);
 SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);EndPaint(w,&ps);
}
static void change(Unit*u,int i,float v){
 v=clip(v);
#ifndef VERB
 if(i==1)v=roundf(v*6)/6;
#endif
 set(&u->fx,i,v);InvalidateRect(u->win,NULL,0);
 if(u->host)u->host(&u->fx,0,i,0,NULL,v);
}
static LRESULT CALLBACK editor(HWND w,UINT m,WPARAM wp,LPARAM lp){
 Unit*u=(Unit*)GetWindowLongPtrA(w,GWLP_USERDATA);
 if(!u)return DefWindowProcA(w,m,wp,lp);
 int x=(short)LOWORD(lp),y=(short)HIWORD(lp);
 switch(m){
 case WM_PAINT:paint(u,w);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_LBUTTONDOWN:{
 if(y>=535){
 if(y>=544&&y<=575){
 if(x>=216&&x<=362){u->mode=!u->mode;u->path[0]=0;}
 if(x>=421&&u->path[0]){wchar_t dir[MAX_PATH];wcscpy(dir,u->path);*wcsrchr(dir,L'\\')=0;ShellExecuteW(w,L"open",dir,NULL,NULL,SW_SHOW);}
 }
 if(y>=585&&y<629){
 if(x>=23&&x<189)listen(u);
 if(x>=197&&x<363&&u->frames){SetCursor(LoadCursor(NULL,IDC_WAIT));u->err=!applyTake(u);SetCursor(LoadCursor(NULL,IDC_ARROW));}
 if(x>=371&&x<537)dragWav(u);
 }
 InvalidateRect(w,NULL,0);return 0;}

 if(y<60&&x>=457&&x<=537){
 for(int i=0;i<5;i++){if(u->host)u->host(&u->fx,43,i,0,NULL,0);change(u,i,init[i]);if(u->host)u->host(&u->fx,44,i,0,NULL,0);}return 0;}
 int j=(x-12)/132;
 int i=(x-280)*(x-280)+(y-297)*(y-297)<=112*112?MAIN:(y>=438&&j>=0&&j<4?(j?j+1:1-MAIN):-1);
 if(i<0)return 0;
 u->drag=i;u->startY=y;u->startV=get(&u->fx,i);SetCapture(w);
 if(u->host)u->host(&u->fx,43,i,0,NULL,0);
#ifndef VERB
 if(!i){change(u,i,get(&u->fx,0)<.5f);return 0;}
#endif
 if(i!=MAIN)change(u,i,(x-24-132*j)/108.f);
 return 0;}
 case WM_MOUSEMOVE:if(u->drag>=0&&(wp&MK_LBUTTON)){
#ifndef VERB
 if(!u->drag)return 0;
#endif
 if(u->drag==MAIN)change(u,MAIN,u->startV+(u->startY-y)/(wp&MK_SHIFT?950.f:180.f));
 else change(u,u->drag,(x-24-132*(u->drag<2?0:u->drag-1))/108.f);
 }return 0;
 case WM_TIMER:InvalidateRect(w,NULL,0);return 0;
 case WM_LBUTTONUP:if(GetCapture()==w)ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:if(u->drag>=0&&u->host)u->host(&u->fx,44,u->drag,0,NULL,0);u->drag=-1;return 0;
 case WM_NCDESTROY:u->win=NULL;break;
 }
 return DefWindowProcA(w,m,wp,lp);
}
static intptr_t dispatch(FX*f,int op,int i,intptr_t val,void*ptr,float v){
 Unit*u=(Unit*)f;
 switch(op){
 case 0:return 1;
 case 1:if(u->win)DestroyWindow(u->win);free(u->take);if(u->bg)DeleteObject(u->bg);HeapFree(GetProcessHeap(),0,u);return 1;
 case 5:strcpy(ptr,"Default");return 1;
 case 6:*(char*)ptr=0;return 1;
 case 7:if((unsigned)i<5)display(i,get(f,i),ptr);return 1;
 case 8:if((unsigned)i<5)strcpy(ptr,labels[i]);return 1;
 case 10:if(v>=8000&&v<=192000){u->sr=v;reset(u);}return 1;
 case 11:return 1;
 case 12:if(val)reset(u);return 1;
 case 13:*(short**)ptr=rect;return 1;
 case 14:{
 if(!ptr)return 0;
 if(u->win)DestroyWindow(u->win);
 HWND w=CreateWindowExA(0,"STATIC","",WS_CHILD,0,0,W,H,ptr,NULL,GetModuleHandleA(NULL),NULL);
 if(!w)return 0;
 u->win=w;u->drag=-1;SetWindowLongPtrA(w,GWLP_USERDATA,(LONG_PTR)u);
 SetWindowLongPtrA(w,GWLP_WNDPROC,(LONG_PTR)editor);SetTimer(w,1,40,NULL);ShowWindow(w,SW_SHOW);return 1;}
 case 15:if(u->win)DestroyWindow(u->win);return 1;
 case 19:return 1;
 case 26:return (unsigned)i<5;
 case 35:return 1;
 case 44:u->bypass=!!val;return 1;
 case 45:case 48:strcpy(ptr,NAME);return 1;
 case 47:strcpy(ptr,"Pulse FX");return 1;
 case 49:return 1200;
 case 51:return ptr&&(!strcmp(ptr,"receiveVstTimeInfo")||!strcmp(ptr,"bypass"));
#ifdef VERB
 case 52:return (int)(u->sr*12);
#endif
 case 58:return 2400;
 default:return 0;
 }
}
#ifndef RISER
__declspec(dllexport) FX* VSTPluginMain(Call host){
 Unit*u=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,sizeof(Unit));if(!u)return NULL;
 u->fx=(FX){.magic=0x56737450,.dispatch=dispatch,.legacy=legacy,.set=set,.get=get,.programs=1,.params=5,.inputs=2,.outputs=2,.flags=17,.ratio=1,.id=ID,.version=1200,.process=process};
 u->sr=44100;u->bpm=120;u->host=host;for(int i=0;i<5;i++)set(&u->fx,i,init[i]);reset(u);return &u->fx;
}






#endif
