#define INK RGB(17,19,27)
#define CARD RGB(31,34,46)
#define LILAC RGB(178,160,255)
#define AQUA RGB(111,229,207)
static void btn(HDC dc,int x,int y,int w,const char*s,int hot){
 pill(dc,x,y,w,30,7,hot?hot==2?AQUA:LILAC:RGB(48,52,70));
 txt(dc,x+w/2,y+6,13,600,s,hot?INK:WHITE,TA_CENTER);
}

static void paramText(char*buf,int i,float v){
 if(i==SHAPE)strcpy(buf,shapes[(int)v]);
 else if(i==TIMEFL)strcpy(buf,feels[(int)v]);
 else if(i==RATE)strcpy(buf,(const char*[]){"1/32","1/16","1/8","1/4","1/2","1/1"}[(int)v]);
 else if(i==FREEZE)strcpy(buf,v>.5?"On":"Off");
 else if(!spec[i].unit)snprintf(buf,32,"%.0f%%",100*v);
 else snprintf(buf,32,"%.2f %s",v,spec[i].unit);
}
static const char* hintAt(int x,int y){
 if(y<55){
 if(x<210)return NULL;if(x<437)return "Factory presets    /    Favorites appear first";
 if(x<490)return "Toggle this preset in favorites";
 if(x<545)return "Swap the A and B settings, then regenerate";
 if(x<665)return "Undo or redo settings and region changes";
 if(x<718)return "Randomize unlocked controls    /    Right-click a slider to lock";
 return "Restore the default preset without deleting the take";}
 if(y<230)return "Drag on Raw to select. Turn off Zoom before selecting.";
 if(y<280)return "Capture dry audio or import uncompressed WAV    /    Space to listen";
 if(y<325)return "Choose engine, timing, reverb character or control page";
 if(y<541&&x<240)return "Drag up or down for length    /    Right-click for musical values";
 if(y<541)return "Drag a slider. Click its label to reset or right-click to lock.";
 if(y>580&&x>527)return "Drag the last generated or saved WAV into the Playlist";
 if(y>580)return "Enter to generate    /    Save WAV writes the last render";
 return NULL;
}
static void panel(Studio*r,HDC dc){
 Settings*s=&r->s;ClockInfo t=clockNow(r);char b[160];
 SetBkMode(dc,TRANSPARENT);SelectObject(dc,GetStockObject(NULL_PEN));SelectObject(dc,GetStockObject(DC_BRUSH));
 pill(dc,0,0,RW,RH,0,INK);
 for(int j=0;j<5;j++){int h=(int[]){9,21,30,16,8}[j];pill(dc,20+j*6,31-h/2,4,h,2,LILAC);}
 txt(dc,60,14,23,700,"Pulse Riser",WHITE,TA_LEFT);
 btn(dc,212,16,221,presets[s->preset],0);btn(dc,440,16,44,"Fav",r->fav>>s->preset&1);
 btn(dc,495,16,46,r->other?"B":"A",1);btn(dc,548,16,52,"Undo",0);btn(dc,607,16,52,"Redo",0);btn(dc,666,16,48,"Dice",0);btn(dc,721,16,51,"Reset",0);
 pill(dc,18,62,754,167,12,RGB(10,12,20));
 Clip*c=r->rawView?&r->raw:&r->edit;
 int raw=r->rawView;
 txt(dc,33,74,12,700,raw?"S O U R C E":"R E N D E R",raw?AQUA:LILAC,TA_LEFT);
 snprintf(b,sizeof b,"%.2f BPM%s    /    %d : %d    /    %.1f kHz",t.bpm?t.bpm:s->p[BPM],t.bpm?"":" manual",t.num,t.den,t.sr*.001);
 txt(dc,756,74,13,500,b,MUTED,TA_RIGHT);
 if(c->n){
 double lo=raw&&r->zoom?s->start:0,hi=raw&&r->zoom?s->end:1;
 int x1=raw&&!r->zoom?734*s->start:0,x2=raw&&!r->zoom?734*s->end:734;
 pill(dc,28+x1,100,x2-x1,92,2,raw?RGB(22,49,53):RGB(39,33,65));
 float scale=44/fmaxf(.00001,c->peak);
 for(int j=0;j<734;j++){
 int a=(int)((lo+(hi-lo)*j/734)*2048),end=(int)((lo+(hi-lo)*(j+1)/734)*2048);
 float peak=0;for(int k=a;k<=end&&k<2048;k++)peak=fmaxf(peak,c->peaks[k]);
 float h=peak*scale;line(dc,j+28,146-h,j+28,146+h+.5,1,j>=x1&&j<x2?(raw?AQUA:LILAC):TRACK);}
 if(r->play==(raw?1:2)){double frac=(r->cursor/c->n-lo)/(hi-lo);if(frac>=0&&frac<=1)line(dc,28+734*frac,96,28+734*frac,195,2,WHITE);}
 snprintf(b,sizeof b,"%.3f s    /    %.1f dBFS peak",c->n/(double)c->sr,20*log10(fmax(1e-9,c->peak)));
 txt(dc,32,201,13,500,b,MUTED,TA_LEFT);
 if(raw){snprintf(b,sizeof b,"Region    %.3f  -  %.3f s",s->start*c->n/c->sr,s->end*c->n/c->sr);txt(dc,756,201,13,600,b,AQUA,TA_RIGHT);}
 else txt(dc,756,201,13,600,r->dirty?"Settings changed   /   Generate again":"Rendered audio",LILAC,TA_RIGHT);
 }else txt(dc,395,130,19,500,raw?"Drop a WAV here or capture a vocal":"Generate to see your riser",MUTED,TA_CENTER);
 if(r->base.armed){pill(dc,215,113,360,62,10,CARD);snprintf(b,sizeof b,"Listening    /    %.2f s",r->base.frames/(double)r->base.rate);txt(dc,395,132,18,600,b,AQUA,TA_CENTER);}
 const char*tools[]={r->base.armed?"Stop":"Capture","Import","All","Attack","Vowel","Auto","Zoom","Raw","Edit",r->play?"Stop":"Listen","Loop","Mono"};
 for(int j=0;j<12;j++)btn(dc,18+j*63,240,60,tools[j],(int[]){r->base.armed*2,0,0,0,0,0,r->zoom,raw*2,!raw,!!r->play,r->loop,r->mono}[j]);
 pill(dc,18,283,217,257,12,CARD);
 btn(dc,30,294,99,modes[s->mode],1);btn(dc,136,294,87,feels[s->feel],0);
 for(int j=0;j<=64;j++){
 double a=(.75+1.5*j/64)*PI;
 line(dc,126+cos(a)*68,408+sin(a)*68,126+cos(a)*74,408+sin(a)*74,2,j<=s->len*8?LILAC:TRACK);}
 pill(dc,65,347,123,123,62,RGB(45,48,66));
 txt(dc,126,377,26,700,lengths[s->len],WHITE,TA_CENTER);txt(dc,126,416,11,700,"D U R A T I O N",LILAC,TA_CENTER);
 snprintf(b,sizeof b,"%.3f s",framesFor(s,t)/(double)t.sr);txt(dc,126,472,13,600,b,MUTED,TA_CENTER);
 btn(dc,29,497,39,"-",0);btn(dc,185,497,39,"+",0);snprintf(b,sizeof b,"Variation %02d",s->var);txt(dc,126,504,13,600,b,WHITE,TA_CENTER);
 pill(dc,247,283,525,257,12,CARD);
 btn(dc,260,294,155,rooms[s->room],0);btn(dc,425,294,140,pages[r->page],1);
 btn(dc,576,294,183,r->advanced?"Hide controls":"Show controls",0);
 if(r->advanced){
 for(int j=0;j<6;j++){
 int i=r->page*6+j,y=335+j*32;float v=s->p[i];int px=234*(v-spec[i].lo)/(spec[i].hi-spec[i].lo);
 txt(dc,262,y,13,600,spec[i].name,(r->locks>>i)&1?AQUA:WHITE,TA_LEFT);
 pill(dc,383,y+7,234,5,2,TRACK);if(px)pill(dc,383,y+7,px,5,2,LILAC);pill(dc,378+px,y+4,11,11,6,WHITE);
 paramText(b,i,v);txt(dc,751,y,14,500,b,MUTED,TA_RIGHT);}
 }else{
 txt(dc,264,339,14,600,"Crescendo   /   Drag up or down to shape",WHITE,TA_LEFT);
 for(int i=0;i<484;i++){
 float h=99*powf(i/484.f,s->p[CURVE]);line(dc,265+i,470,265+i,470-h,1,RGB(67,61,100));line(dc,265+i,470-h,266+i,470-h,2,LILAC);}
 txt(dc,264,493,13,500,"Custom rhythm",MUTED,TA_LEFT);
 for(int i=0;i<8;i++)btn(dc,395+45*i,487,38,(const char*[]){"1","2","3","4","5","6","7","8"}[i],(s->steps>>i)&1);}
 POINT pt={0};const char*tip=NULL;
 if(r->base.win&&GetCursorPos(&pt)&&WindowFromPoint(pt)==r->base.win){RECT b;ScreenToClient(r->base.win,&pt);GetClientRect(r->base.win,&b);if(b.right&&b.bottom)tip=hintAt(pt.x*RW/b.right,pt.y*RH/b.bottom);}
 txt(dc,20,554,13,500,tip&&!r->thread&&r->edit.n?tip:r->info,MUTED,TA_LEFT);
 btn(dc,570,548,202,s->driveFirst?"Drive  >  Phone":"Phone  >  Drive",0);
 btn(dc,18,592,240,"Generate riser",1);btn(dc,269,592,105,r->format?"24-bit PCM":"32-bit float",0);
 btn(dc,385,592,141,"Save WAV",0);btn(dc,537,592,235,"Drag WAV",r->base.path[0]?2:0);
}
static void paintStudio(Studio*r,HWND w){
 PAINTSTRUCT ps;HDC screen=BeginPaint(w,&ps),dc=CreateCompatibleDC(screen);RECT b;GetClientRect(w,&b);
 HBITMAP bm=CreateCompatibleBitmap(screen,RW*S,RH*S);HGDIOBJ old=SelectObject(dc,bm);
 panel(r,dc);SetStretchBltMode(screen,HALFTONE);SetBrushOrgEx(screen,0,0,NULL);
 StretchBlt(screen,0,0,b.right,b.bottom,dc,0,0,RW*S,RH*S,SRCCOPY);
 SelectObject(dc,old);DeleteObject(bm);DeleteDC(dc);EndPaint(w,&ps);
}
static int menu(HWND w,const char**names,int n,int selected,unsigned fav){
 HMENU h=CreatePopupMenu();POINT pt;GetCursorPos(&pt);
 for(int pass=1;pass>=0;pass--)for(int j=0;j<n;j++)if((fav>>j&1)==pass)AppendMenuA(h,MF_STRING|(j==selected?MF_CHECKED:0),j+1,names[j]);
 int i=TrackPopupMenu(h,TPM_RETURNCMD,pt.x,pt.y,0,w,NULL);DestroyMenu(h);return i-1;
}
static void browse(Studio*r,int save){
 if(save&&!r->edit.n){message(r,"Generate first.");return;}
 OPENFILENAMEW f={0};r->file[0]=0;f.lStructSize=sizeof f;f.hwndOwner=r->base.win;f.lpstrFilter=L"Wave audio\0*.wav\0\0";f.lpstrFile=r->file;f.nMaxFile=MAX_PATH;f.lpstrDefExt=L"wav";f.Flags=OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(save?GetSaveFileNameW(&f):GetOpenFileNameW(&f))startJob(r,save?3:1);
}
static void tweak(Studio*r,int x,int y){
 int i=r->dragIndex;Settings*s=&r->s;
 if(i==-2){s->len=(int)bound(roundf(r->dragValue+(r->originY-y)/18.f),0,8);}
 else if(i==-3){float a=clip((r->anchor-28)/734.f),b=clip((x-28)/734.f);
 if(fabsf(a-b)>.001){s->start=fmin(a,b);s->end=fmax(a,b);}}
 else if(i==-4)s->p[CURVE]=bound(r->dragValue+(r->originY-y)*.025,.25,5);
 else if(i>=0){
 Param p=spec[i];float v=p.lo+(p.hi-p.lo)*clip((x-383)/234.f);
 if(i==RATE||i==SHAPE||i==TIMEFL||i==FREEZE||i==PITCH||i==BPM)v=roundf(v);
 s->p[i]=v;}
}
static void handle(Studio*r,HWND w,int x,int y,int right){
 Settings*s=&r->s;int i;
 if(r->thread)return;
 if(r->base.armed){if(y>=240&&y<271&&x<80)finishCapture(r);return;}
 if(y>=16&&y<47){
 if(x>=212&&x<434){
 i=menu(w,presets,15,s->preset,r->fav);if(i>=0){float a=s->start,b=s->end;*s=preset(i);s->start=a;s->end=b;}}
 else if(x>=440&&x<485)r->fav^=1<<s->preset;
 else if(x>=495&&x<542){Settings tmp=*s;*s=r->ab;r->ab=tmp;r->other^=1;}
 else if(x>=548&&x<660){int pos=r->histpos+(x<604?-1:1);if(pos>=0&&pos<=r->histmax){*s=r->hist[pos];r->histpos=pos;r->dirty=1;}return;}
 else if(x>=666&&x<715){
 unsigned seed=GetTickCount();
 for(int j=0;j<NPAR;j++){seed=seed*1664525+1013904223;if((r->locks>>j&1)||j>=BPM||j==FREEZE||j==GAIN||j==RATE||j==SHAPE||j==PITCH||j==TRIM)continue;
 if(s->p[j]||j==PRE)s->p[j]=bound(s->p[j]+((seed>>8)/16777216.f-.5f)*.28f*(spec[j].hi-spec[j].lo),spec[j].lo,spec[j].hi);}
 s->var=s->var%9999+1;}
 else if(x>=721)*s=preset(0);
 }else if(y>=99&&y<194&&r->rawView&&r->raw.n&&!r->zoom){
 stopPreview(r);r->dragIndex=-3;r->anchor=x;
 }else if(y>=240&&y<271&&x>=18){
 int k=(x-18)/63;
 if(k==0){stopPreview(r);r->base.sr=clockNow(r).sr;free(r->key);r->keyed=0;r->key=calloc(192000*30,4);listen(&r->base);if(!r->base.armed)message(r,"Cannot allocate capture buffer.");}
 if(k==1)browse(r,0);
 if(k>=2&&k<=5){region(r,k-2);r->rawView=1;}
 if(k==6){r->rawView=1;r->zoom^=1;}
 if(k==7||k==8){int play=r->play;stopPreview(r);r->rawView=k==7;if(play)audition(r);}
 if(k==9)audition(r);if(k==10)r->loop^=1;if(k==11)r->mono^=1;
 return;
 }else if(y>=294&&y<325){
 if(x<130){i=menu(w,modes,3,s->mode,0);if(i>=0){s->mode=i;if(i==1){s->len=4;s->p[TMIX]=1;s->p[RATE]=2;}else s->p[TMIX]=0;}}
 else if(x<235){i=menu(w,feels,3,s->feel,0);if(i>=0)s->feel=i;}
 else if(x<416){i=menu(w,rooms,8,s->room,0);if(i>=0)room(s,i);}
 else if(x<566){i=menu(w,pages,8,r->page,0);if(i>=0){r->page=i;r->advanced=1;}}
 else r->advanced^=1;
 }else if(y>=330&&y<532){
 if(x<235){
 if(y<491){if(right){i=menu(w,lengths,9,s->len,0);if(i>=0)s->len=i;}else{r->dragIndex=-2;r->dragValue=s->len;}}
 else if(x<70||x>=185)s->var=(int)bound(s->var+(x<70?-1:1),1,9999);
 }else if(r->advanced&&y<522){
 i=r->page*6+(y-330)/32;
 if(right)r->locks^=1ULL<<i;else if(x>=365)r->dragIndex=i;
 else s->p[i]=spec[i].def;
 }else if(!r->advanced&&y<481){r->dragIndex=-4;r->dragValue=s->p[CURVE];}
 else if(!r->advanced&&x>=395&&x<755){s->steps^=1<<((x-395)/45);s->p[SHAPE]=4;s->p[TMIX]=1;}
 }else if(y>=548&&y<=578&&x>=570){s->driveFirst^=1;}else if(y>=592&&y<=623){
 if(x<260)startJob(r,2);
 else if(x<375){r->format^=1;message(r,"Format applies to next Generate or Save.");}
 else if(x<530)browse(r,1);
 else if(r->base.path[0])dragWav(&r->base);else message(r,"Generate or save a WAV first.");
 return;}
 if(r->dragIndex!=-1){r->originY=y;SetCapture(w);tweak(r,x,y);}else remember(r);
}
static LRESULT CALLBACK studioProc(HWND w,UINT m,WPARAM wp,LPARAM lp){
 Studio*r=(Studio*)GetWindowLongPtrA(w,GWLP_USERDATA);
 if(!r)return DefWindowProcA(w,m,wp,lp);
 RECT size;GetClientRect(w,&size);int x=(short)LOWORD(lp)*RW/(size.right?size.right:RW),y=(short)HIWORD(lp)*RH/(size.bottom?size.bottom:RH);
 switch(m){
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:paintStudio(r,w);return 0;
 case WM_TIMER:
 if(!r->base.armed&&r->base.frames&&!r->thread)finishCapture(r);
 {
 int busy=r->thread!=NULL;finishJob(r,0);
 ClockInfo t=clockNow(r);
 if(busy||r->play||r->base.armed||r->dragIndex!=-1||r->tick||t.bpm!=r->shown.bpm||t.num!=r->shown.num||t.den!=r->shown.den||t.sr!=r->shown.sr){InvalidateRect(w,NULL,0);r->tick=!!r->play;r->shown=t;}
 }return 0;
 case WM_LBUTTONDOWN:case WM_RBUTTONDOWN:SetFocus(w);handle(r,w,x,y,m==WM_RBUTTONDOWN);InvalidateRect(w,NULL,0);return 0;
 case WM_MOUSEMOVE:r->tick=1;if(r->dragIndex!=-1){tweak(r,x,y);InvalidateRect(w,NULL,0);}return 0;
 case WM_LBUTTONUP:if(GetCapture()==w)ReleaseCapture();return 0;
 case WM_CAPTURECHANGED:if(r->dragIndex!=-1){remember(r);r->dragIndex=-1;InvalidateRect(w,NULL,0);}return 0;
 case WM_KEYDOWN:if(!r->thread&&!r->base.armed){
 if(wp==VK_SPACE)audition(r);else if(wp==VK_RETURN)startJob(r,2);else if(wp=='L')r->loop^=1;else break;InvalidateRect(w,NULL,0);return 0;}break;
 case WM_DROPFILES:if(!r->thread&&!r->base.armed&&DragQueryFileW((HDROP)wp,0,NULL,0)<MAX_PATH&&DragQueryFileW((HDROP)wp,0,r->file,MAX_PATH))startJob(r,1);DragFinish((HDROP)wp);return 0;
 case WM_NCDESTROY:stopPreview(r);r->base.win=NULL;r->dragIndex=-1;break;
 }
 return DefWindowProcA(w,m,wp,lp);
}
static int attach(Studio*r,HWND parent){
 if(!parent)return 0;if(r->base.win)DestroyWindow(r->base.win);
 HWND w=CreateWindowExA(WS_EX_ACCEPTFILES,"STATIC","",WS_CHILD,0,0,r->bounds[3],r->bounds[2],parent,NULL,GetModuleHandleA(NULL),NULL);
 if(!w)return 0;r->base.win=w;
 SetWindowLongPtrA(w,GWLP_USERDATA,(LONG_PTR)r);SetWindowLongPtrA(w,GWLP_WNDPROC,(LONG_PTR)studioProc);
 SetTimer(w,1,40,NULL);ShowWindow(w,SW_SHOW);return 1;
}
