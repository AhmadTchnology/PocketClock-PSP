#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspdisplay_kernel.h>
#include <pspctrl.h>
#include <psppower.h>
#include <psprtc.h>
#include <pspsysmem_kernel.h>
#include <pspsdk.h>
#include <systemctrl.h>
#include <pspiofilemgr_kernel.h>
#include <stdio.h>
#include <string.h>
PSP_MODULE_INFO("PocketClockPlugin",0x1000,1,0);
extern unsigned char msx[];
#include <time.h>
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
static const char*wd[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
static const char*mo[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
static int(*bp)(void),(*bx)(void),(*bc)(void),(*tick)(int);
static float sn(float x){while(x>3.14159f)x-=6.28318f;while(x<-3.14159f)x+=6.28318f;
 float y=1.27324f*x-.405285f*x*(x<0?-x:x);return .225f*(y*(y<0?-y:y)-y)+y;}
static float cs(float x){return sn(x+1.570796f);}
static int part=0;static char song[59],diag[44];
#define RGB(r,g,b) (0xFF000000u|((b)<<16)|((g)<<8)|(r))
static unsigned *fb,*show;
static int cy0=0,cy1=272;
enum{THEME,COLOR,FACE,HOURS,SECS,DATE,BATT,AWAKE,OFFM,OFFD,IDLE,N};
static int s[N]={0,0,0,0,1,1,1,1,0,0,6};
static const unsigned bgc[]={RGB(0,0,0),RGB(8,14,30),RGB(236,234,228),RGB(24,12,28)};
static const unsigned cardc[]={RGB(18,18,18),RGB(22,34,62),RGB(255,255,255),RGB(46,26,52)};
static const unsigned acc[]={RGB(49,198,83),RGB(240,240,240),RGB(255,176,0),RGB(60,170,255),RGB(255,80,90),RGB(255,110,190),RGB(40,40,45)};

static void rect(int x,int y,int w,int h,unsigned c){
  for(int j=y<cy0?cy0:y;j<y+h&&j<cy1;j++)for(int i=x<0?0:x;i<x+w&&i<480;i++)fb[j*512+i]=c;}
static void blend(int x,int y,unsigned c,float a){
  if(x<0||x>=480||y<cy0||y>=cy1)return;
  unsigned *p=&fb[y*512+x],d=*p; int k=a>=1?256:(int)(a*256);
  unsigned rb=(((c&0xFF00FF)*k+(d&0xFF00FF)*(256-k))>>8)&0xFF00FF;
  unsigned g=(((c&0xFF00)*k+(d&0xFF00)*(256-k))>>8)&0xFF00;
  *p=0xFF000000u|rb|g;}
/* smooth thick line with round ends */
static void line(float ax,float ay,float bx,float by,float r,unsigned c){
  float dx=bx-ax,dy=by-ay,l=dx*dx+dy*dy;
  for(int y=MAX(cy0,(int)(MIN(ay,by)-r-1));y<=(int)(MAX(ay,by)+r+1)&&y<cy1;y++)
  for(int x=(int)(MIN(ax,bx)-r-1);x<=(int)(MAX(ax,bx)+r+1);x++){
    float t=l>0?((x-ax)*dx+(y-ay)*dy)/l:0; t=t<0?0:t>1?1:t;
    float ex=x-ax-t*dx,ey=y-ay-t*dy,q=ex*ex+ey*ey; if(q>=(r+.5f)*(r+.5f))continue; float a=r>=1&&q<=(r-.5f)*(r-.5f)?1:r+.5f-__builtin_sqrtf(q);
    if(a>0)blend(x,y,c,a);}}
static void rbox(int x,int y,int w,int h,int r,unsigned c){
  rect(x+r,y,w-2*r,h,c);rect(x,y+r,r,h-2*r,c);rect(x+w-r,y+r,r,h-2*r,c);
  for(int j=0;j<r;j++)for(int i=0;i<r;i++){
    float a=r+.5f-__builtin_sqrtf((r-i-.5f)*(r-i-.5f)+(r-j-.5f)*(r-j-.5f)); if(a<=0)continue;
    blend(x+i,y+j,c,a);blend(x+w-1-i,y+j,c,a);blend(x+i,y+h-1-j,c,a);blend(x+w-1-i,y+h-1-j,c,a);}}
static void text(int cx,int y,const char*t,int z,unsigned c){
  int x=cx-(int)strlen(t)*8*z/2;
  for(;*t;t++,x+=8*z)for(int j=0;j<8;j++)for(int i=0;i<8;i++)
    if(msx[(unsigned char)*t*8+j]&(128>>i))rect(x+i*z,y+j*z,z,z,c);}
/* digits as strokes on a 2x4 grid; sy squashes around pivot (flip) */
static const char*dg[]={"01 10 20 21 23 14 03 01","01 10 14","01 10 21 22 04 24","00 20 12 22 23 14 03",
 "14 10 03 23","20 00 02 12 23 14 04","20 10 01 03 14 23 22 12 02","00 20 21 14",
 "10 21 12 01 10|12 23 14 03 12","22 12 01 10 21 23 14 04"};
static void digit(int d,float x,float y,float w,float h,float r,unsigned c,float py,float sy){
  float px=0,qy=0;int pen=0;
  for(const char*p=dg[d];*p;){
    if(*p=='|'){pen=0;p++;continue;} if(*p==' '){p++;continue;}
    float nx=x+(p[0]-'0')*w/2,ny=y+(p[1]-'0')*h/4; ny=py+(ny-py)*sy; p+=2;
    if(pen)line(px,qy,nx,ny,r,c); px=nx;qy=ny;pen=1;}}
static void pair(int v,int lead,int x,int w,float sy){
  unsigned c=acc[s[COLOR]];
  if(v<10&&!lead)digit(v,x+w/2-20,80,40,104,10,c,132,sy);
  else{digit(v/10,x+w/2-53,80,40,104,10,c,132,sy);digit(v%10,x+w/2+13,80,40,104,10,c,132,sy);}}
static void half(int v,int lead,int x,int w,int bottom,float sy){
  int mid=132;
  cy0=bottom?mid:mid-(int)(70*sy); cy1=bottom?mid+(int)(70*sy):mid;
  unsigned cc=cardc[s[THEME]];if(sy<1){int k=160+(int)(96*sy);cc=0xFF000000u|((((cc&0xFF00FF)*k)>>8)&0xFF00FF)|((((cc&0xFF00)*k)>>8)&0xFF00);}
  rbox(x,mid-70,w,140,10,cc); /* clipped */
  pair(v,lead,x,w,sy); cy0=0;cy1=272;}
static void card(int now,int old,int lead,int x,int w,float f){
  if(part&&now==old)return;
  if(f>=1||now==old){half(now,lead,x,w,0,1);half(now,lead,x,w,1,1);}
  else{half(now,lead,x,w,0,1);half(old,lead,x,w,1,1);
    if(f<.5f)half(old,lead,x,w,0,1-2*f); else half(now,lead,x,w,1,2*f-1);}
  rect(x,131,w,2,bgc[s[THEME]]);}

static void draw(struct tm*t,struct tm*o,float f){
  unsigned bg=bgc[s[THEME]],a=acc[s[COLOR]],ink=s[THEME]==2?RGB(40,40,45):RGB(200,200,200);
  if(!part)rect(0,0,480,272,bg);
  int h=s[HOURS]?t->tm_hour:(t->tm_hour+11)%12+1, oh=s[HOURS]?o->tm_hour:(o->tm_hour+11)%12+1;
  int n=s[SECS]?3:2,w=s[SECS]?148:200,x=(480-n*w-(n-1)*8)/2;
  const char*ap=s[HOURS]?"":t->tm_hour<12?"AM":"PM";
  if(s[FACE]==0){
    card(h,oh,s[HOURS],x,w,f);card(t->tm_min,o->tm_min,1,x+w+8,w,f);
    if(s[SECS])card(t->tm_sec,o->tm_sec,1,x+2*w+16,w,f);
    text(x+w-14,193,ap,1,a);
  }else if(s[FACE]==1){
    int v[3]={h,t->tm_min,t->tm_sec};
    for(int i=0;i<n;i++){int l=x+i*(w+8);pair(v[i],i||s[HOURS],l,w,1);
      if(i)for(int k=-1;k<2;k+=2)line(l-4,132+k*22,l-4,132+k*22,5,a);}
    text(440,200,ap,2,a);
  }else{
    float k=6.28318f/60;
    for(int i=0;i<60;i++){float q=i*k,r=i%5?96:88;line(240+sn(q)*r,130-cs(q)*r,240+sn(q)*100,130-cs(q)*100,i%5?.6f:2,ink);}
    float q[3]={((t->tm_hour%12)*5+t->tm_min/12.f)*k,(t->tm_min+t->tm_sec/60.f)*k,t->tm_sec*k};
    float len[3]={52,78,86},th[3]={4,2.5f,1};
    for(int i=0;i<(s[SECS]?3:2);i++)line(240,130,240+sn(q[i])*len[i],130-cs(q[i])*len[i],th[i],i==2?a:ink);
    line(240,130,240,130,6,a);
  }
  if(part)return;
  char b[64];
  if(song[0]){text(240,s[FACE]==2?234:214,song,1,a);}
  if(s[DATE]){sprintf(b,"%s, %d %s %d",wd[t->tm_wday],t->tm_mday,mo[t->tm_mon],t->tm_year+1900);text(240,244,b,1,ink);}
  int p=bp?bp():-1;
  if(diag[0])text(176,12,diag,1,ink);
  if(s[BATT]&&p<0)text(440,12,"--%",1,ink);
  if(s[BATT]&&p>=0){
    sprintf(b,"%d%%%s",p,bc&&bc()?" +":"");text(440,12,b,1,ink);
    rect(378,12,26,8,cardc[s[THEME]]);rect(378,12,26*p/100,8,a);}
}
static volatile int active=0;
static int (*orig)(void*,int,int,int);
static volatile int dirty=0;static int video=0,opens=0,hooks=0;static char ext[6];
static void note(const char*p){
  if(!p)return;const char*n=p,*e=0;for(const char*q=p;*q;q++){if(*q=='/')n=q+1;if(*q=='.')e=q;}
  if(!e||e<n)return;char x[5]={0};for(int i=0;i<4&&e[i];i++)x[i]=e[i]|32;x[0]='.';
  int v=!strcmp(x,".mp4")&&(strstr(p,"/VIDEO")||strstr(p,"/video"));
  memcpy(ext,x,5);
  if(strcmp(x,".mp4")&&strcmp(x,".mp3")&&strcmp(x,".m4a")&&strcmp(x,".wma")&&strcmp(x,".aac"))return;
  video=v;dirty=1;int l=e-n;if(l>58)l=58;for(int i=0;i<l;i++)song[i]=(n[i]&128)?'?':n[i];song[l]=0;}
static int(*drvopen)(PspIoDrvFileArg*,char*,int,SceMode);
static int myopen(PspIoDrvFileArg*a,char*p,int f,SceMode m){opens++;note(p);return drvopen(a,p,f,m);}
static void*find(const char*m,const char*l,unsigned nid){return (void*)sctrlHENFindFunction(m,l,nid);}
static void copy(unsigned*d,const unsigned*q,int n){
  for(;n>0;n-=8,d+=8,q+=8){unsigned a=q[0],b=q[1],c=q[2],e=q[3],g=q[4],h=q[5],i=q[6],j=q[7];
    d[0]=a;d[1]=b;d[2]=c;d[3]=e;d[4]=g;d[5]=h;d[6]=i;d[7]=j;}}
static int hook(void*a,int w,int f,int sync){
  int k1=pspSdkSetK1(0);
  if(active&&a&&w>=480&&f>=0&&f<3){unsigned short*d=(void*)((unsigned)a|0x40000000);
    for(int y=0;y<272;y++)for(int x=0;x<480;x++){unsigned c=show[y*512+x],r=c&255,g=(c>>8)&255,bl=(c>>16)&255;
      d[y*w+x]=f==0?(r>>3)|((g>>2)<<5)|((bl>>3)<<11):f==1?0x8000|(r>>3)|((g>>3)<<5)|((bl>>3)<<10):0xF000|(r>>4)|((g>>4)<<4)|((bl>>4)<<8);}}
  if(active&&a&&w>=480&&f==3){unsigned*d=(unsigned*)((unsigned)a|0x40000000);
    for(int y=0;y<272;y++)copy(d+y*w,show+y*512,480);}
  pspSdkSetK1(k1);
  return orig(a,w,f,sync);}
static struct tm now(void){
  ScePspDateTime d;u64 k;sceRtcGetCurrentClockLocalTime(&d);sceRtcGetTick(&d,&k);
  k+=(s64)(s[OFFD]*1440+s[OFFM])*60000000LL;sceRtcSetTick(&d,&k);
  struct tm t={.tm_sec=d.second,.tm_min=d.minute,.tm_hour=d.hour,.tm_mday=d.day,.tm_mon=d.month-1,.tm_year=d.year-1900,.tm_wday=sceRtcGetDayOfWeek(d.year,d.month,d.day)};return t;}
static void load(void){
  static const int mx[]={4,7,3,2,2,2,2,2};
  int f=sceIoOpen("ms0:/seplugins/pocketclock.cfg",PSP_O_RDONLY,0);
  if(f<0)f=sceIoOpen("ef0:/seplugins/pocketclock.cfg",PSP_O_RDONLY,0);
  if(f<0)return;
  int t[N];if(sceIoRead(f,t,sizeof t)==sizeof t){int ok=t[IDLE]>0&&t[IDLE]<=60;
    for(int i=0;i<OFFM;i++)if(t[i]<0||t[i]>=mx[i])ok=0;
    if(ok)memcpy(s,t,sizeof s);}
  sceIoClose(f);}
static void info(void){sprintf(diag,"TEST b=%d h=%d o=%d %s",bp?bp():-1,hooks,opens,ext);}
static int worker(SceSize n,void*p){
  sceKernelDelayThread(8000000);
  unsigned a=sctrlHENFindFunction("sceDisplay_Service","sceDisplay",0x289D82FE);
  if(!a)return 0;
  orig=(void*)a;sctrlHENPatchSyscall((void*)a,hook);
  PspIoDrv*dv=sctrlHENFindDriver("fatms");
  if(dv&&dv->funcs&&dv->funcs->IoOpen){drvopen=dv->funcs->IoOpen;dv->funcs->IoOpen=myopen;hooks=1;}
  bp=find("scePower_Service","scePower",0x2085D15D);bx=find("scePower_Service","scePower",0x0AFD0D8B);
  bc=find("scePower_Service","scePower",0x1E490401);tick=find("scePower_Service","scePower",0xEFD3C963);
  
  sceKernelDcacheWritebackInvalidateAll();sceKernelIcacheInvalidateAll();
  load();
  int idle=0,held=0,block=-1,anim=0;unsigned t0=0;struct tm t=now(),o=t;
  for(;;){
    SceCtrlData c;sceCtrlPeekBufferPositive(&c,1);
    unsigned b=c.Buttons&0xF3F9,lr=PSP_CTRL_LTRIGGER|PSP_CTRL_RTRIGGER;int start=0;
    if(b==PSP_CTRL_SELECT||b==lr)held++;else{if(held>20&&!b)start=1;if(!b)held=0;}
    if(!active){
      idle=b?0:idle+1;
      if(start||idle>s[IDLE]*200){
        load();
        block=sceKernelAllocPartitionMemory(2,"clk",PSP_SMEM_Low,2*512*272*4,0);
        int two=block>=0;
        if(!two)block=sceKernelAllocPartitionMemory(2,"clk",PSP_SMEM_Low,512*272*4,0);
        if(block>=0){fb=sceKernelGetBlockHeadAddr(block);show=two?fb+512*272:fb;
          t=o=now();draw(&t,&o,1);memcpy(show,fb,512*272*4);anim=0;active=1;}
        idle=0;}
    }else if(b&~(lr|PSP_CTRL_START|PSP_CTRL_SELECT)){
      active=0;idle=0;sceKernelDelayThread(100000);sceKernelFreePartitionMemory(block);
    }else{
      struct tm m=now();
      if(m.tm_sec!=t.tm_sec){o=t;t=m;
        if(s[FACE]){draw(&t,&t,1);copy(show,fb,512*272);}else{t0=sceKernelGetSystemTimeLow();anim=1;}}
      if(anim){float p=(sceKernelGetSystemTimeLow()-t0)/420000.f;if(p>=1){p=1;anim=0;}
        part=1;draw(&t,&o,p*p*(3-2*p));part=0;copy(show+512*62,fb+512*62,512*141);
        if(!anim&&(dirty||t.tm_sec%10==0)){dirty=0;draw(&t,&t,1);copy(show,fb,512*272);}}
      if(s[AWAKE]&&tick)tick(0);}
    sceKernelDelayThread(anim?3000:50000);}
  return 0;}
int module_start(SceSize n,void*p){
  int th=sceKernelCreateThread("PocketClock",worker,0x18,0x2000,0,0);
  if(th>=0)sceKernelStartThread(th,0,0);return 0;}
int module_stop(SceSize n,void*p){return 0;}
