// Offline stereo-linked spectral-envelope transfer. The two channels retain
// their original phase. Square-root Hann analysis/synthesis with 75% overlap.
typedef struct{double re,im;} Bin;
static void fftBins(Bin*x,int n,int inverse){
 for(int i=1,j=0;i<n;i++){
 int bit=n>>1;while(j&bit){j^=bit;bit>>=1;}j|=bit;
 if(i<j){Bin tmp=x[i];x[i]=x[j];x[j]=tmp;}}
 for(int size=2;size<=n;size*=2){
 double angle=(inverse?2:-2)*PI/size,co=cos(angle),si=sin(angle);
 for(int i=0;i<n;i+=size){
 double c=1,s=0;
 for(int j=0;j<size/2;j++){
 Bin a=x[i+j],b=x[i+j+size/2];double r=b.re*c-b.im*s,q=b.re*s+b.im*c;
 x[i+j]=(Bin){a.re+r,a.im+q};x[i+j+size/2]=(Bin){a.re-r,a.im-q};
 double nc=c*co-s*si;s=s*co+c*si;c=nc;
 }}}
}
static int envelopeShift(float*x,float*out,int n,int sr,float st){
 int size=1024;while(size*48<sr)size*=2;
 int hop=size/4,half=size/2,span=(int)round(260.*size/sr);
 Bin*work=calloc(size*2,sizeof(Bin));double*win=malloc(3*size*sizeof(double));
 if(!work||!win){free(work);free(win);return 0;}
 double*prefix=win+size,*env=prefix+size,ratio=pow(2,st/12.);
 for(int j=0;j<size;j++)win[j]=sin(PI*(j+.5)/size);
 memset(out,0,n*8);
 for(int start=-3*hop;start<n;start+=hop){
 for(int ch=0;ch<2;ch++){
 Bin*buf=work+ch*size;
 for(int j=0;j<size;j++){
 int i=start+j;buf[j]=(Bin){i<0||i>=n?0:x[i*2+ch]*win[j],0};}
 fftBins(buf,size,0);}
 prefix[0]=0;
 for(int j=0;j<=half;j++){
 Bin l=work[j],r=work[j+size];
 prefix[j+1]=prefix[j]+log(1e-15+l.re*l.re+l.im*l.im+r.re*r.re+r.im*r.im);}
 for(int j=0;j<=half;j++){
 int a=j<span?0:j-span,b=j+span>half?half+1:j+span+1;
 env[j]=.5*(prefix[b]-prefix[a])/(b-a);}
 for(int j=1;j<half;j++){
 double k=j/ratio;if(k>=half)continue;
 int idx=(int)k;double shifted=env[idx]+(k-idx)*(env[idx+1]-env[idx]);
 double g=exp(bound(shifted-env[j],-1.15,1.15)*fmin(1,j*sr/(size*300.)));
 for(int ch=0;ch<2;ch++){
 Bin*buf=work+ch*size;buf[j].re*=g;buf[j].im*=g;buf[size-j]=(Bin){buf[j].re,-buf[j].im};}}
 for(int ch=0;ch<2;ch++){
 Bin*buf=work+ch*size;fftBins(buf,size,1);
 for(int j=0;j<size;j++){int i=start+j;if(i>=0&&i<n)out[i*2+ch]+=buf[j].re*win[j]/(2*size);}}
 }
 memcpy(x,out,n*8);free(work);free(win);return 1;
}
