static int part=0;static char song[59];
#define RGB(r,g,b) (0xFF000000u|((b)<<16)|((g)<<8)|(r))
static unsigned *fb,*show;
static int cy0=0,cy1=272;
enum{THEME,COLOR,FACE,HOURS,SECS,DATE,BATT,AWAKE,OFFM,OFFD,IDLE,CFONT,DFONT,N};
static int s[N]={0,0,0,0,1,1,1,1,0,0,6,1,1};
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
#include "fonts.h"
/* anti-aliased digit, squashed around y=132 while flipping */
static void glyph(int d,int cx,unsigned c,float sy){
  static unsigned char g[6720];int k=(s[CFONT]-1)*10+d,n=0;
  for(int i=dgoff[k];i<dgoff[k+1];i++)for(int r=(dgdata[i]&15)+1;r--;)g[n++]=dgdata[i]>>4;
  if(sy<=.01f)return;
  for(int y=cy0;y<cy1;y++){int v=(int)(132+(y+.5f-132)/sy)-76;if(v<0||v>=112)continue;
    for(int u=0;u<60;u++)if(g[v*60+u])blend(cx-30+u,y,c,g[v*60+u]/15.f);}}
static void num(int n,int cx,unsigned c,float sy){
  if(s[CFONT])glyph(n,cx,c,sy);else digit(n,cx-20,80,40,104,10,c,132,sy);}
static void dtext(int cx,int y,const char*t,unsigned c){
  if(!s[DFONT]){text(cx,y+4,t,1,c);return;}
  int f=(s[DFONT]-1)*95,w=0;
  for(const char*p=t;*p;p++)if(*p>=32&&*p<127)w+=fadv[f+*p-32];
  int x=cx-w/2;
  for(;*t;t++){if(*t<32||*t>=127)continue;int k=f+*t-32;
    for(int i=0;i<192;i++){int a=fpix[k*96+i/2];a=i&1?a&15:a>>4;if(a)blend(x+i%12,y+i/12,c,a/15.f);}
    x+=fadv[k];}}
static void pair(int v,int lead,int x,int w,float sy){
  unsigned c=acc[s[COLOR]];
  if(v<10&&!lead)num(v,x+w/2,c,sy);
  else{num(v/10,x+w/2-32,c,sy);num(v%10,x+w/2+32,c,sy);}}
static void half(int v,int lead,int x,int w,int bottom,float sy){
  int mid=132;
  cy0=bottom?mid:mid-(int)(70*sy); cy1=bottom?mid+(int)(70*sy):mid;
  unsigned cc=cardc[s[THEME]];if(sy<1){int k=160+(int)(96*sy);cc=0xFF000000u|((((cc&0xFF00FF)*k)>>8)&0xFF00FF)|((((cc&0xFF00)*k)>>8)&0xFF00);}
  if(!bottom&&s[THEME]!=2)cc+=0x080808;
  rbox(x,mid-70,w,140,10,cc); /* clipped */
  pair(v,lead,x,w,sy); cy0=0;cy1=272;}
static void card(int now,int old,int lead,int x,int w,float f){
  if(part&&now==old)return;
  if(f>=1||now==old){half(now,lead,x,w,0,1);half(now,lead,x,w,1,1);}
  else{half(now,lead,x,w,0,1);half(old,lead,x,w,1,1);
    if(f<.5f)half(old,lead,x,w,0,1-2*f); else half(now,lead,x,w,1,2*f-1);}
  rect(x,131,w,2,bgc[s[THEME]]);
  rect(x,126,3,12,bgc[s[THEME]]);rect(x+w-3,126,3,12,bgc[s[THEME]]);}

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
    rbox(134,24,212,212,106,cardc[s[THEME]]);
    for(int i=0;i<60;i++){float q=i*k,r=i%5?96:88;line(240+sn(q)*r,130-cs(q)*r,240+sn(q)*100,130-cs(q)*100,i%5?.6f:2,ink);}
    float q[3]={((t->tm_hour%12)*5+t->tm_min/12.f)*k,(t->tm_min+t->tm_sec/60.f)*k,t->tm_sec*k};
    float len[3]={52,78,86},th[3]={4,2.5f,1};
    for(int i=0;i<(s[SECS]?3:2);i++)line(240,130,240+sn(q[i])*len[i],130-cs(q[i])*len[i],th[i],i==2?a:ink);
    line(240,130,240,130,6,a);
  }
  if(part)return;
  char b[64];
  if(song[0])dtext(240,s[FACE]==2?234:212,song,a);
  if(s[DATE]){sprintf(b,"%s, %d %s %d",wd[t->tm_wday],t->tm_mday,mo[t->tm_mon],t->tm_year+1900);dtext(240,s[FACE]==2?252:240,b,ink);}
  int p=bp?bp():-1;
  if(s[BATT]&&p<0)text(440,12,"--%",1,ink);
  if(s[BATT]&&p>=0){
    sprintf(b,"%d%%%s",p,bc&&bc()?" +":"");text(440,12,b,1,ink);
    rbox(376,9,30,14,3,ink);rect(406,13,3,6,ink);rect(378,11,26,10,bg);rect(379,12,24*p/100,8,a);}
}
