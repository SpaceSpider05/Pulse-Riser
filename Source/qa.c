#define ENGINE_ONLY
#include "riser.c"
#include <assert.h>
static double now(){LARGE_INTEGER n,f;QueryPerformanceCounter(&n);QueryPerformanceFrequency(&f);return (double)n.QuadPart/f.QuadPart;}
int main(int argc,char**argv){
 Studio*r=makeStudio(),*b=makeStudio();Clip x={0};ClockInfo t={48000,4,4,128,0};
 assert(r&&b);float a[2048]={0},z[2048]={0};float*io[]={a,z};
 r->base.sr=48000;listen(&r->base);audioBlock(r,io,io,128,t,0);assert(!r->base.frames);
 for(int i=0;i<2048;i++)a[i]=z[i]=sin(i*.036)*.1;
 a[44]=NAN;z[202]=INFINITY;
 for(int k=0;k<100;k++)audioBlock(r,io,io,512,t,0);
 finishCapture(r);finishJob(r,INFINITE);assert(r->raw.n==51199);
 if(argc>1){assert(loadAudio(L"input.wav",&x));free(r->raw.data);r->raw=x;}
 for(int k=0;k<3;k++){
 r->s=preset(k==1?2:k==2?3:0);
 double begin=now();assert(generate(&r->raw,&r->edit,r->s,t));
 printf("%s at 128 BPM: %.2f ms, %d samples peak %.4f\n",modes[r->s.mode],1000*(now()-begin),r->edit.n,r->edit.peak);
 assert((r->edit.n==(int[]){90000,45000,22500}[k]));
 for(int bits=0;bits<2;bits++){
 wchar_t path[128];swprintf(path,128,L"%hs-%d.wav",modes[r->s.mode],bits?24:32);
 assert(saveAudio(path,&r->edit,bits));
 wchar_t full[MAX_PATH];assert(GetFullPathNameW(path,MAX_PATH,full,NULL));HRESULT hr=OleInitialize(NULL);
 PIDLIST_ABSOLUTE pid=ILCreateFromPathW(full);assert(pid);
 IShellFolder*folder;PCUITEMID_CHILD item;IDataObject*obj;
 assert(SUCCEEDED(SHBindToParent(pid,&IID_IShellFolder,(void**)&folder,&item)));
 assert(SUCCEEDED(IShellFolder_GetUIObjectOf(folder,NULL,1,&item,&IID_IDataObject,NULL,(void**)&obj)));
 FORMATETC fmt={CF_HDROP,NULL,DVASPECT_CONTENT,-1,TYMED_HGLOBAL};assert(IDataObject_QueryGetData(obj,&fmt)==S_OK);
 IDataObject_Release(obj);IShellFolder_Release(folder);ILFree(pid);if(SUCCEEDED(hr))OleUninitialize();Clip c={0};assert(loadAudio(path,&c));assert(c.n==r->edit.n);
 for(int j=0;j<c.n*2;j++)assert(fabsf(c.data[j]-r->edit.data[j])<2e-7);free(c.data);}
 }
 void*data;int len=pack(r,&data);assert(len>0&&!unpack(b,data,len-1)&&unpack(b,data,len));
 assert(!memcmp(b->edit.data,r->edit.data,r->edit.n*8)&&!memcmp(b->raw.data,r->raw.data,r->raw.n*8));
 b->rawView=0;audition(b);audioBlock(b,io,io,512,t,0);
 for(int j=128;j<512;j++)assert(fabsf(a[j]-b->edit.data[j*2])<1e-6);
 double begin=now();
 for(int i=0;i<20000;i++)audioBlock(r,io,io,(int[]){1,17,64,127,256,512,1024,2048}[i%8],t,0);
 printf("20000 callback blocks %.2f ms\n",1000*(now()-begin));
 int checked=0;
 for(int sr=44100;sr<=192000;sr=sr==44100?48000:2*sr)
 for(int lenID=0;lenID<9;lenID++)for(int feelID=0;feelID<3;feelID++){
 Settings s=preset(0);s.len=lenID;s.feel=feelID;
 ClockInfo tc={sr,5,8,132.75,5.125};
 double q=lenID<4?pow(2,lenID-3):2.5*pow(2,lenID-5);
 assert(framesFor(&s,tc)==llround(sr*60*q*(double[]){1,1.5,2./3}[feelID]/132.75));checked++;}
 printf("%d independent frame counts passed\n",checked);
 float pair[2]={.9,.9};Clip tiny={.n=1,.sr=44100,.data=pair},o={0};
 for(int j=0;j<3;j++){Settings s=preset(0);s.mode=j;s.len=0;s.feel=2;
 assert(generate(&tiny,&o,s,t));assert(o.peak>0&&o.peak<=1);}
 Settings loud=preset(2);loud.p[CEIL]=-12;loud.p[GAIN]=9;loud.p[DRIVE]=1;
 for(int i=0;i<r->raw.n*2;i++)r->raw.data[i]*=32;
 assert(generate(&r->raw,&o,loud,t));assert(peak4(o.data,o.n,o.peak)<=amp(-12)+.0001);
 assert(fabs(peak4(o.data,o.n,o.peak)-amp(-12))<.001);
 printf("Capped intersample estimate %.4f\n",peak4(o.data,o.n,o.peak));
 for(int i=0;i<r->raw.n*2;i++)r->raw.data[i]*=1e-6;
 assert(generate(&r->raw,&o,loud,t)&&o.peak>0&&o.peak<.01);free(o.data);
 listen(&r->base);for(int i=0;i<2048;i++)a[i]=z[i]=.1*sin(i*.06);
 for(int i=0;i<705;i++)audioBlock(r,io,io,2048,t,0);
 assert(r->base.frames==30*48000&&!r->base.armed);finishCapture(r);finishJob(r,INFINITE);
 assert(r->raw.n==1440000);r->s=preset(2);
 b->base.bypass=1;audioBlock(b,io,io,512,t,0);assert(b->dryFade==128);
 b->base.bypass=0;audioBlock(b,io,io,512,t,0);assert(!b->dryFade);
 dispose(b);dispose(r);puts("PASS");return 0;
}
