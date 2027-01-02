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
PSP_MODULE_INFO("PocketClockPlugin",0x1000,1,1);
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
#include "draw.h"
static volatile int active=0;
static int (*orig)(void*,int,int,int);
static volatile int dirty=0;static int video=0,hooks=0;
static void note(const char*p){
  if(!p)return;const char*n=p,*e=0;for(const char*q=p;*q;q++){if(*q=='/')n=q+1;if(*q=='.')e=q;}
  if(!e||e<n)return;char x[5]={0};for(int i=0;i<4&&e[i];i++)x[i]=e[i]|32;x[0]='.';
  int v=!strcmp(x,".mp4")&&(strstr(p,"/VIDEO")||strstr(p,"/video"));
  if(strcmp(x,".mp4")&&strcmp(x,".mp3")&&strcmp(x,".m4a")&&strcmp(x,".wma")&&strcmp(x,".aac"))return;
  video=v;dirty=1;int l=e-n;if(l>58)l=58;for(int i=0;i<l;i++)song[i]=(n[i]&128)?'?':n[i];song[l]=0;}
static int(*drvopen)(PspIoDrvFileArg*,char*,int,SceMode);
static int myopen(PspIoDrvFileArg*a,char*p,int f,SceMode m){note(p);return drvopen(a,p,f,m);}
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
  int t[N];t[CFONT]=t[DFONT]=1;if(sceIoRead(f,t,sizeof t)>=11*4){int ok=t[IDLE]>0&&t[IDLE]<=60;
    for(int i=0;i<OFFM;i++)if(t[i]<0||t[i]>=mx[i])ok=0;
    if(t[CFONT]<0||t[CFONT]>3||t[DFONT]<0||t[DFONT]>3)ok=0;
    if(ok)memcpy(s,t,sizeof s);}
  sceIoClose(f);}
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
