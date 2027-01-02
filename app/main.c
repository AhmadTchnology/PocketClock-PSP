#include <pspkernel.h>
#include <pspdebug.h>
#include <psprtc.h>
#include <pspdisplay.h>
#include <pspiofilemgr.h>
#include <pspctrl.h>
#include <psppower.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
PSP_MODULE_INFO("PocketClockSettings",0,1,1);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);
extern unsigned char msx[];
#define MIN(a,b) ((a)<(b)?(a):(b))
#define MAX(a,b) ((a)>(b)?(a):(b))
static const char*wd[]={"Sunday","Monday","Tuesday","Wednesday","Thursday","Friday","Saturday"};
static const char*mo[]={"January","February","March","April","May","June","July","August","September","October","November","December"};
#define bp scePowerGetBatteryLifePercent
#define bx scePowerIsBatteryExist
#define bc scePowerIsBatteryCharging
static float sn(float x){while(x>3.14159f)x-=6.28318f;while(x<-3.14159f)x+=6.28318f;
 float y=1.27324f*x-.405285f*x*(x<0?-x:x);return .225f*(y*(y<0?-y:y)-y)+y;}
static float cs(float x){return sn(x+1.570796f);}
#include "draw.h"
static int run=1;
static int exitcb(int a,int b,void*c){run=0;return 0;}
static int cbth(SceSize n,void*p){sceKernelRegisterExitCallback(sceKernelCreateCallback("x",exitcb,0));sceKernelSleepThreadCB();return 0;}
static unsigned buf[512*272];
int main(void){
  int th=sceKernelCreateThread("cb",cbth,0x11,0x1000,0,0);if(th>=0)sceKernelStartThread(th,0,0);
  static const int mx[]={4,7,3,2,2,2,2,2};
  static const char*nm[]={"Theme","Color","Design","Hours","Seconds","Date","Battery","Keep screen on","Adjust minutes","Adjust days","Start after (s)","Clock font","Date font"};
  static const char*tn[]={"Black","Midnight","Paper","Plum"},*cl[]={"Green","White","Amber","Blue","Red","Pink","Ink"},*fc[]={"Flip","Digital","Analog"},*on[]={"Off","On"},*cf[]={"Rounded","Anton","Bebas","Serif"},*df2[]={"Pixel","Sans","Serif","Mono"};
  static const int df[N]={0,0,0,0,1,1,1,1,0,0,6,1,1};memcpy(s,df,sizeof s);
  const char*path="ms0:/seplugins/pocketclock.cfg";
  int f=sceIoOpen(path,PSP_O_RDONLY,0);
  if(f<0){int e=sceIoOpen("ef0:/seplugins/pocketclock.cfg",PSP_O_RDONLY,0);if(e>=0){f=e;path="ef0:/seplugins/pocketclock.cfg";}}
  if(f>=0){int t[N];int r=sceIoRead(f,t,sizeof t);if(r>=11*4)memcpy(s,t,r);sceIoClose(f);}
  for(int i=0;i<8;i++)if(s[i]<0||s[i]>=mx[i])s[i]=0;
  for(int i=CFONT;i<N;i++)if(s[i]<0||s[i]>3)s[i]=1;
  pspDebugScreenInit();fb=buf;
  int sel=0;unsigned last=0;const char*msg="";
  while(run){
    SceCtrlData c;sceCtrlPeekBufferPositive(&c,1);unsigned k=c.Buttons&~last;last=c.Buttons;
    if(k)msg="";
    if(k&PSP_CTRL_UP)sel=(sel+N-1)%N; if(k&PSP_CTRL_DOWN)sel=(sel+1)%N;
    int d=(k&PSP_CTRL_RIGHT?1:0)-(k&PSP_CTRL_LEFT?1:0);
    if(d){if(sel<8)s[sel]=(s[sel]+d+mx[sel])%mx[sel];else if(sel<10)s[sel]+=d;else if(sel>10)s[sel]=(s[sel]+d+4)%4;else{s[10]+=d;if(s[10]<1)s[10]=1;if(s[10]>60)s[10]=60;}}
    if(k&PSP_CTRL_CROSS){sceIoMkdir("ms0:/seplugins",0777);
      f=sceIoOpen(path,PSP_O_WRONLY|PSP_O_CREAT|PSP_O_TRUNC,0777);
      msg=f>=0&&sceIoWrite(f,s,sizeof s)==sizeof s?"Saved!":"Save failed";if(f>=0)sceIoClose(f);}
    ScePspDateTime c0;sceRtcGetCurrentClockLocalTime(&c0);struct tm t={.tm_sec=c0.second,.tm_min=c0.minute+s[OFFM],.tm_hour=c0.hour,.tm_mday=c0.day+s[OFFD],.tm_mon=c0.month-1,.tm_year=c0.year-1900};mktime(&t);
    draw(&t,&t,1);
    if(!(c.Buttons&PSP_CTRL_SQUARE)){
      rbox(8,8,236,256,12,RGB(28,28,34));text(126,18,"POCKETCLOCK",2,acc[s[COLOR]==6?0:s[COLOR]]);
      for(int i=0;i<N;i++){char b[40],v[12];const char*q=v;
        if(i==0)q=tn[s[0]];else if(i==1)q=cl[s[1]];else if(i==2)q=fc[s[2]];else if(i==3)q=s[3]?"24":"12";else if(i<8)q=on[s[i]];else if(i==CFONT)q=cf[s[i]];else if(i==DFONT)q=df2[s[i]];
        else sprintf(v,"%d",i==10?s[i]*10:s[i]);
        if(i==sel)rbox(14,35+i*16,224,15,5,RGB(64,64,78));
        sprintf(b,"%-16s%9s",nm[i],q);text(126,39+i*16,b,1,RGB(235,235,235));}
      text(126,244,msg[0]?msg:"X save  []preview  HOME",1,RGB(160,160,170));}
    memcpy((void*)0x44000000,buf,sizeof buf);sceDisplayWaitVblankStart();}
  sceKernelExitGame();return 0;}
