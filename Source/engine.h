// Pulse Riser - sample lengths, presets and offline processing
#define PI 3.141592653589793
enum {DEC,PRE,ROOM,DIFF,EARLY,WET,
 HP,LP,DAMP,BASS,WIDTH,MOD,
 FREEZE,SHIM,GAIN,CURVE,FI,FO,
 RATE,DEPTH,PHASE,SHAPE,SMOOTH,TMIX,
 PHONE,LO,HI,RES,SAT,DRIVE,
 TONE,TRIM,CHORUS,SPEED,DEP,FB,
 SPREAD,ECHO,PITCH,GRAIN,PAN,GATE,
 BPM,OFFSET,CEIL,FORM,DUCK,TIMEFL,
 NPAR};
typedef struct{const char*name;float lo,hi,def;const char*unit;}Param;
static const Param spec[NPAR]={
 {"Decay",.15,18,4,"s"},{"Pre-delay",0,180,6,"ms"},{"Room",0,1,.65},{"Diffusion",0,1,.86},{"Early",0,1,.13},{"Reverb mix",0,1,1},
 {"High pass",30,1400,140,"Hz"},{"Low pass",1600,20000,12500,"Hz"},{"HF damping",0,1,.38},{"LF damping",0,1,.3},{"Width",0,1.8,1.15},{"Modulation",0,1,.4},
 {"Freeze",0,1,0},{"Shimmer",0,1,0},{"Output",-24,9,0,"dB"},{"Crescendo",.25,5,1.15,"x"},{"Fade in",.2,300,12,"ms"},{"Fade out",.2,100,7,"ms"},
 {"Rate",0,5,2},{"Depth",0,1,.83},{"Phase",0,1,0},{"Shape",0,4,0},{"Smoothing",.2,50,2,"ms"},{"Tremolo",0,1,0},
 {"Phone",0,1,0},{"Low cut",100,1600,400,"Hz"},{"High cut",1800,7500,3200,"Hz"},{"Resonance",0,1,.3},{"Phone sat",0,1,.2},{"Drive",0,1,0},
 {"Drive tone",0,1,.7},{"Drive trim",-12,6,0,"dB"},{"Chorus",0,1,0},{"Rate",.05,5,.41,"Hz"},{"Depth",0,1,.6},{"Feedback",-.75,.75,.12,"x"},
 {"Spread",0,1,.72},{"Reverse echo",0,1,0},{"Pitch",-12,12,0,"st"},{"Grains",0,1,0},{"Auto pan",0,1,0},{"Step gate",0,1,0},
 {"Manual BPM",20,300,120,"bpm"},{"End offset",-100,100,0,"ms"},{"4x peak cap",-18,0,0,"dB"},{"Formant",-7,7,0,"st"},{"Ducking",0,1,0},{"Trem feel",0,2,0}};
static const char*pages[]={"Space","Filters","Contour","Tremolo","Colour","Chorus","Motion","Timing"};
static const char*lengths[]={"1/32","1/16","1/8","1/4","1/2 bar","1 bar","2 bars","4 bars","8 bars"};
static const char*modes[]={"Classic","Rhythmic","Direct"};
static const char*feels[]={"Straight","Dotted","Triplet"};
static const char*shapes[]={"Sine","Triangle","Square","Saw","Steps"};
static const char*rooms[]={"Studio Plate","Clean Hall","Dark Space","Airy Atmosphere","Cinematic","Shimmer","Short Room","Dream Vocal"};
static const char*presets[]={"Classic Vocal Reverse","UK Drill Riser","Half-Bar Tremolo","Short Rap Transition","Trap Vocal Swell","Afrobeat Groove","Cinematic Entrance","Dark Atmospheric Vocal","Dreamy Pop Vocal","Telephone Reverse","Wide Chorus Riser","Aggressive Distorted Riser","Shimmer Transition","Reverse Delay Throw","Long Ambient Build"};
typedef struct {float p[NPAR];int mode,len,feel,room,preset,var,steps,driveFirst;float start,end;}Settings;
typedef struct{int sr,num,den;double bpm,ppq;}ClockInfo;
typedef struct{float*data;float*key;int n,sr;float peaks[2048],peak;int onset,vowel;}Clip;
static float bound(float x,float lo,float hi){return isfinite(x)?fminf(hi,fmaxf(lo,x)):lo;}
static float amp(float db){return powf(10,db*.05f);}
#include "spectrum.h"
static void room(Settings*s,int i){
 static const float rows[][8]={{2.2,3,.36,.96,.25,.28,.18,.32},{4,12,.66,.88,.16,.36,.32,.44},{7,31,.84,.94,.09,.78,.44,.64},{5,2,.79,.76,.14,.13,.55,.55},{9,45,.97,.9,.32,.45,.2,.4},{6,8,.77,.91,.1,.19,.35,.7},{.65,2,.15,.68,.5,.48,.28,.07},{5.8,19,.67,.98,.08,.39,.49,.73}};
 float*p=s->p;for(int k=0;k<5;k++)p[k]=rows[i][k];p[DAMP]=rows[i][5];p[BASS]=rows[i][6];p[MOD]=rows[i][7];p[SHIM]=i==5?.48:0;s->room=i;
}
static Settings preset(int i){
 Settings s={.len=5,.preset=i,.var=1,.steps=0xb5,.end=1};
 float*p=s.p;for(int j=0;j<NPAR;j++)p[j]=spec[j].def;
 room(&s,(int[]){1,2,0,6,0,3,4,2,7,0,1,0,5,6,4}[i]);
 switch(i){
 case 1:s.len=4;s.mode=1;p[TMIX]=1;p[SHAPE]=2;p[DRIVE]=.34;p[RATE]=1;break;
 case 2:s.len=4;s.mode=1;p[TMIX]=1;break;
 case 3:s.len=3;s.mode=2;p[CURVE]=.6;p[FI]=4;break;
 case 4:p[CURVE]=2;p[DRIVE]=.22;p[ECHO]=.28;break;
 case 5:s.mode=1;p[TMIX]=.8;p[SHAPE]=4;p[TIMEFL]=2;p[PAN]=.27;break;
 case 6:s.len=6;p[WIDTH]=1.42;p[CURVE]=1.8;break;
 case 7:s.len=6;p[LP]=4800;p[MOD]=.74;p[PITCH]=-3;break;
 case 8:p[FORM]=1.4;p[CHORUS]=.35;p[SHIM]=.19;break;
 case 9:p[PHONE]=1;p[SAT]=.43;p[RES]=.52;break;
 case 10:p[CHORUS]=.53;p[WIDTH]=1.5;p[SPREAD]=1;break;
 case 11:p[DRIVE]=.86;p[TRIM]=-3;p[TONE]=.86;break;
 case 12:s.len=6;p[SHIM]=.6;break;
 case 13:p[ECHO]=.82;p[WET]=.37;p[CURVE]=.7;break;
 case 14:s.len=7;p[DEC]=17;p[GRAIN]=.22;p[FREEZE]=1;p[PAN]=.23;break;
 }return s;
}
static double feel(int i){return i==1?1.5:i==2?2./3:1;}
static int framesFor(Settings*s,ClockInfo t){
 double q=s->len<4?.125*(1<<s->len):.5*(1<<(s->len-4))*t.num*4./t.den;
 double sec=q*feel(s->feel)*60./(t.bpm>0?t.bpm:s->p[BPM])+s->p[OFFSET]*.001;
 return sec>0&&sec<=120?(int)llround(sec*t.sr):0;
}
static void analyse(Clip*c){
 c->peak=0;c->onset=c->vowel=0;memset(c->peaks,0,sizeof(c->peaks));
 int block=c->sr/50;float prev=0,best=0,attack=0;
 for(int i=0;i<c->n;i+=block){
 double e=0;int z=0;float last=0;
 for(int j=i;j<c->n&&j<i+block;j++){
 float l=c->data[j*2],r=c->data[j*2+1],v=fmaxf(fabsf(l),fabsf(r));
 e+=l*l+r*r;z+=l*last<0;last=l;
 int bin=(int)((int64_t)j*2048/c->n);c->peaks[bin]=fmaxf(c->peaks[bin],v);c->peak=fmaxf(v,c->peak);
 }
 float rms=sqrt(e/(2*block));
 if(rms-prev>attack){attack=rms-prev;c->onset=i;}
 float score=fminf(prev,rms)/(1+z*.026f);
 if(score>best){best=score;c->vowel=i;}prev=rms;
 }
}
static float readAt(const float*x,int n,double a,int ch){
 if(a<0||a>=n)return 0;int i=(int)a;float f=a-i;int j=i+1<n?i+1:i;
 return x[2*i+ch]*(1-f)+x[2*j+ch]*f;
}
// Stereo linked overlap-add. Search the same offset for both channels.
static void stretch(Clip*c,int start,int end,float*y,int n,int sr){
 int hop=sr/50;double step=(double)c->sr/sr;
 for(int i=0;i<n;i+=hop){
 int offs=start+(int)((double)i*(end-start)/n);
 int top=end-(int)(2*hop*step)-1;if(top<start)top=start;
 if(offs>top)offs=top;
 if(i&&top>start){
 double best=-2;int pick=offs;
 for(int k=-c->sr/160;k<=c->sr/160;k+=1+c->sr/24000){
 int at=offs+k;if(at<start||at>top)continue;
 double dot=0,a=1e-14,b=1e-14;
 for(int j=0;j<hop&&i+j<n;j+=8){
 float u=y[(i+j)*2],v=readAt(c->data,end,at+j*step,0);
 dot+=u*v;a+=u*u;b+=v*v;}
 double sc=dot/sqrt(a*b)-.03*abs(k)*160/c->sr;
 if(sc>best){best=sc;pick=at;}
 }offs=pick;}
 for(int j=0;j<hop*2&&i+j<n;j++){
 float w=i&&j<hop?.5-.5*cos(PI*j/hop):1;
 for(int ch=0;ch<2;ch++){
 int k=2*(i+j)+ch;double at=offs+j*step;
 if(at>=end)at=start+fmod(at-start,end-start);
 y[k]+=w*(readAt(c->data,end,at,ch)-y[k]);}
 }
 }
}
static float one(float hz,int sr){return 1-expf(-6.2831853f*fminf(hz,.45f*sr)/sr);}
static float ring(float*x,int len,int pos,float delay){
 float t=pos-delay;if(t<0)t+=len;int k=(int)t;if(k>=len||k<0)return 0;
 return x[k]+(t-k)*(x[k+1==len?0:k+1]-x[k]);
}
static void reverseFrames(float*x,int n){
 for(int i=0;i<n/2;i++)for(int ch=0;ch<2;ch++){
 int a=i*2+ch,b=(n-1-i)*2+ch;float z=x[a];x[a]=x[b];x[b]=z;}
}
// Sixteen orthogonal feedback paths with two-band decay and slow delay modulation.
static int diffuse(float*y,int n,int sr,Settings*s){
 float*p=s->p;int len=sr/8;float*mem=calloc(16*len,sizeof(float));if(!mem)return 0;
 float*source=malloc(n*8);if(!source){free(mem);return 0;}memcpy(source,y,n*8);
 float lo[16]={0},hi[16]={0},gain[16],d[16],v[16],mod[16]={0},inc[16]={0};
 float hf=one(17500*powf(.095,p[DAMP]),sr),lf=one(240,sr);
 int pre=(int)fmin(n/5,sr*p[PRE]*.001),pos=0;
 for(int k=0;k<16;k++){
 d[k]=sr*(.014+.00347*k+.00027*(k*k%7))*(.51+p[ROOM]*1.1);
 gain[k]=p[FREEZE]>.5?.9996f:powf(.001,d[k]/(sr*p[DEC]));
 }
 float dry[2]={0};int first=(int)d[0];
 if(first>n/3)pre=0;
 float delayed[2]={0};
 for(int i=0;i<n+first;i++){
 for(int k=0;k<16;k++){
 if(!(i&63)){
 float target=sr*.00076f*p[MOD]*sinf((i+64)*(.77f+.127f*k)/sr+k*1.81f+s->var*.34f);
 inc[k]=(target-mod[k])/64;}
 mod[k]+=inc[k];float z=ring(mem+k*len,len,pos,d[k]+mod[k]);
 hi[k]+=hf*(z-hi[k]);lo[k]+=lf*(hi[k]-lo[k]);v[k]=hi[k]-p[BASS]*.28f*lo[k];
 }
 float wet[2]={0};
 for(int k=0;k<16;k++){wet[0]+=v[k]*(k&2?-.25f:.25f);wet[1]+=v[k]*(k&4?-.25f:.25f);}
 for(int h=1;h<16;h*=2)for(int k=0;k<16;k+=2*h)for(int j=k;j<k+h;j++){
 float a=v[j],b=v[j+h];v[j]=a+b;v[j+h]=a-b;}
 int at=i-pre;
 for(int ch=0;ch<2;ch++)dry[ch]=at>=0&&at<n?source[2*at+ch]:0;
 for(int k=0;k<16;k++){
 float x=dry[k&1]*(k&8?-1:1);
 if(k>=2)x*=p[DIFF];
 float val=x*.28f+gain[k]*.25f*v[k];
 mem[k*len+pos]=fabsf(val)<1e-23?0:val;}
 if(++pos==len)pos=0;
 if(i>=first)for(int ch=0;ch<2;ch++){
 int a=(i-first)*2+ch;
 delayed[ch]+=.42f*(y[a]-delayed[ch]);y[a]=y[a]*(1-p[WET])+p[WET]*(wet[ch]*1.41f+delayed[ch]*p[EARLY]*.45f);}
 }
 free(source);free(mem);return 1;
}
static float pitchTap(float*x,int n,int i,int ch,double ratio,int w){
 double a=fmod((double)i*(1-ratio)/w+100000,1),b=a<.5?a+.5:a-.5;
 float g=.5-.5*cos(2*PI*a);
 return readAt(x,n,i-a*w,ch)*g+readAt(x,n,i-b*w,ch)*(1-g);
}
static float modValue(float t,int shape,int steps){
 t-=floorf(t);switch(shape){
 case 1:return fabsf(t*2-1);
 case 2:return .5+.5*tanhf(8*cosf(2*PI*t));
 case 3:return 1-t;
 case 4:return (steps>>((int)(t*8)&7))&1;
 default:return .5+.5*cosf(2*PI*t);
 }}
static float soft4(float x,float last,float g){
 float sum=0;for(int k=1;k<=4;k++)sum+=tanhf(g*(last+(x-last)*(.25f*k)));return sum*.25f;
}
// Inter-sample estimate with normalized windowed-sinc interpolation.
// A linked, constant gain protects transients without pumping.
static float peak4(const float*x,int n,float current){
 double kernel[3][16];
 for(int f=0;f<3;f++){
 double sum=0;
 for(int k=0;k<16;k++){double a=(k-7)-(f+1)*.25;
 kernel[f][k]=sin(PI*a)/(PI*a)*(.5+.5*cos(PI*a/8));sum+=kernel[f][k];}
 for(int k=0;k<16;k++)kernel[f][k]/=sum;}
 for(int i=0;i<n-1;i++)for(int ch=0;ch<2;ch++){
 for(int f=0;f<3;f++){
 double z=0;for(int k=0;k<16;k++){int at=i+k-7;if(at>=0&&at<n)z+=x[at*2+ch]*kernel[f][k];}
 current=fmaxf(current,fabs(z));}}
 return current;
}
static int generate(Clip*src,Clip*dst,Settings s,ClockInfo t){
 int n=framesFor(&s,t),sr=t.sr;
 if(!src->data||src->n<1||n<8||sr<44100||sr>192000)return 0;
 float*p=s.p;int a=(int)(src->n*s.start),b=(int)(src->n*s.end);
 if(a<0||b>src->n||b<=a)return 0;
 float peak=0;
 for(int j=a;j<b;j++)peak=fmaxf(peak,fmaxf(fabsf(src->data[j*2]),fabsf(src->data[j*2+1])));
 if(peak<1e-9)return 0;
 while(a<b-1&&fabsf(src->data[a*2])+fabsf(src->data[a*2+1])<peak*.002)a++;
 while(b>a+1&&fabsf(src->data[2*b-2])+fabsf(src->data[2*b-1])<peak*.002)b--;
 float*y=calloc(n,8),*copy=malloc(n*8);if(!y||!copy){free(y);free(copy);return 0;}
 if(s.mode==2)stretch(src,a,b,y,n,sr);
 else{
 int count=(int)fmin(n,(b-a)*(double)sr/src->sr);if(count<1)count=1;
 if(count<sr/80){
 for(int j=0;j<sr/80&&j<n;j++)for(int c=0;c<2;c++)
 y[j*2+c]=readAt(src->data,b,a+fmod((double)j*src->sr/sr,b-a),c)*clip(1-j*80.f/sr);
 }else
 for(int j=0;j<count;j++)for(int c=0;c<2;c++)
 y[j*2+c]=readAt(src->data,b,a+(double)j*src->sr/sr,c)*clip((count-j)/(.004f*sr));
 }
 float hp=one(p[HP],sr),lp=one(p[LP],sr);
 for(int c=0;c<2;c++){
 float l=0,h=0;for(int j=c;j<2*n;j+=2){l+=hp*(y[j]-l);h+=lp*(y[j]-l-h);y[j]=h;}
 }
 if(s.mode!=2&&n<sr/12){
 // A long FDN cannot build before a 32nd-note cut. Use a small room.
 p[ROOM]=0;p[PRE]=0;
 }
 if(s.mode!=2&&!diffuse(y,n,sr,&s)){free(y);free(copy);return 0;}
 double bpm=t.bpm>0?t.bpm:p[BPM],beat=60*sr/bpm;
 if(p[ECHO]>0){int d=(int)(beat*.5+.5);for(int i=d*2;i<n*2;i++)y[i]+=p[ECHO]*.78f*y[(i-d*2)^1];}
 if(p[SHIM]||p[PITCH]||p[GRAIN]){
 memcpy(copy,y,n*8);double ratio=pow(2,p[PITCH]/12.);
 for(int i=0;i<n;i++)for(int c=0;c<2;c++){
 int k=i*2+c;
 if(p[PITCH])y[k]=pitchTap(copy,n,i,c,ratio,sr/18);
 if(p[SHIM])y[k]+=p[SHIM]*pitchTap(copy,n,i,c,2,sr/21);
 if(p[GRAIN])y[k]+=p[GRAIN]*pitchTap(copy,n,i,c,1.34+.08*c,sr/8);
 }}
 if(p[FORM]!=0&&!envelopeShift(y,copy,n,sr,p[FORM])){free(y);free(copy);return 0;}
 reverseFrames(y,n);
 double period=beat*.125*(1<<(int)p[RATE])*feel((int)p[TIMEFL]);
 double phase=p[PHASE]+fmod(t.ppq*beat/period,1.);
 float smooth=one(159/p[SMOOTH],sr),trem=1,gate=1,dc[2]={0},fl[2]={0},fh[2]={0},old[2]={0},tone[2]={0},phoneLast[2]={0};
 float low=one(p[LO],sr),high=one(p[HI],sr),bright=one(1000+16000*p[TONE],sr),dcf=one(16,sr);
 float outgain=amp(p[GAIN]),trim=amp(p[TRIM]),g=1+24*p[DRIVE]*p[DRIVE],comp=1/sqrtf(g);
 float fi=fminf(n*.35f,sr*.001f*p[FI]),fo=fminf(n*.35f,sr*.001f*p[FO]);
 float envKey=0,riseKey=one(55,sr),fallKey=one(2,sr);float mx=0;memset(copy,0,n*8);
 for(int i=0;i<n;i++){
 float x=(float)i/(n-1),phaseNow=(float)(phase+i/period);
 trem+=smooth*(modValue(phaseNow,(int)p[SHAPE],s.steps)-trem);
 gate+=smooth*(modValue((float)(i/(4*beat)),4,s.steps)-gate);
 float gain=outgain*powf(x,p[CURVE])*(1-p[TMIX]*p[DEPTH]*(1-trem))*(1-p[GATE]*(1-gate));
 gain*=sinf(1.570796f*clip(i/fi))*sinf(1.570796f*clip((n-1-i)/fo));
 if(p[DUCK]){
 int ki=a+(int)((double)i*(b-a)/n);if(ki>=b)ki=b-1;
 float key=src->key?src->key[ki]:fmaxf(fabsf(src->data[ki*2]),fabsf(src->data[ki*2+1]));
 envKey+=(key>envKey?riseKey:fallKey)*(key-envKey);gain*=1-p[DUCK]*clip(envKey*5);}
 float pan=p[PAN]*sinf(PI*i/beat);
 for(int c=0;c<2;c++){
 int k=i*2+c;float z=y[k];
 if(p[DRIVE]&&s.driveFirst){
 float v=soft4(z,old[c],g)*comp;old[c]=z;tone[c]+=bright*(v-tone[c]);z+=p[DRIVE]*(tone[c]*trim-z);}
 if(p[PHONE]){
 fl[c]+=low*(z-fl[c]);fh[c]+=high*(z-fl[c]-fh[c]);
 float v=fh[c]+p[RES]*(fh[c]-phoneLast[c])*2;
 float sat=soft4(v,phoneLast[c],1+6*p[SAT]);phoneLast[c]=fh[c];
 z+=p[PHONE]*(v+(sat-v)*p[SAT]-z);}
 if(p[DRIVE]&&!s.driveFirst){
 float v=soft4(z,old[c],g)*comp;old[c]=z;tone[c]+=bright*(v-tone[c]);z+=p[DRIVE]*(tone[c]*trim-z);}
 if(p[CHORUS]){
 double delay=sr*(.016+.009*p[DEP]*sin(2*PI*p[SPEED]*i/sr+c*PI*p[SPREAD]));
 float delayed=readAt(copy,n,i-delay,c);copy[k]=z+delayed*p[FB];z+=p[CHORUS]*(delayed-z);}
 
 dc[c]+=dcf*(z-dc[c]);y[k]=(z-dc[c])*sqrtf(1+(c?pan:-pan));}
 float mid=(y[2*i]+y[2*i+1])*.5f,side=(y[2*i]-y[2*i+1])*.5f*p[WIDTH];
 for(int c=0;c<2;c++){
 float z=clean((mid+(c?-side:side))*gain);y[i*2+c]=z;mx=fmaxf(mx,fabsf(z));}
 }
 free(copy);float cap=amp(p[CEIL]);if(p[CEIL]<0)mx=peak4(y,n,mx);if(mx>cap)for(int i=0;i<n*2;i++)y[i]*=cap/mx;
 free(dst->data);*dst=(Clip){.data=y,.sr=sr,.n=n};analyse(dst);return 1;
}
