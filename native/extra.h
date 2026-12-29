#include "dual.h"
C3D_RenderTarget*lower;
u16*backdrop;
static int movie,meeting,reward,riding,tongue,flutter;
static float pace;
static int bits,coins,lives=4,health=3,shield,invincible,landing,turning,sceneTicks;
static u64 collected[2];
static u16 portrait[200][165];
static u16 meter[4][52][52];
static u16 icons[4][28][28],digits[10][24][14],pages[5][120][320];
static void sprite(const u16*d,int w,int h,int X,int Y){
 u16*fb=hud;
 for(int j=0;j<h;j++)for(int i=0;i<w;i++)if(d[j*w+i])fb[(X+i)*240+239-Y-j]=d[j*w+i];
}
static void counter(int id,int val,int X){
 sprite(&icons[id][0][0],28,28,X,8);sprite(&icons[3][0][0],28,28,X+29,8);
 if(val>=10)sprite(&digits[val/10%10][0][0],14,24,X+59,11);
 sprite(&digits[val%10][0][0],14,24,X+73,11);
}
static void overlay(void){
 if(movie||meeting||reward||paused||nrows>=4)return;
 if(missionMenu){
  pill(hud,160,30,292,32);
  blit5(hud,&names7[mission<3?choice*3+mission:mission+3][0][0],320,32,160,30,268,0);
  for(int i=0;i<6;i++){
   int X=60+100*(i%3),Y=90+78*(i/3),active=i==mission;
   pill(hud,X,Y,active?98:84,active?62:50);
   sprite(&digits[i+1][0][0],14,24,X-7,Y-12);
   if(completed&(1<<(6*choice+i)))sprite(&icons[2][0][0],28,28,X+10,Y-14);
  }
  return;
 }
 if(mode==2&&remaining>0){
  int sec=(remaining+59)/60;
  for(int i=0;i<3;i++,sec/=10)sprite(&digits[sec%10][0][0],14,24,174-14*i,174);
 }
 if(mode==1){int page=age<420?age/210:age<420+LETTER_FRAMES?4:2+(age-420-LETTER_FRAMES)/210;
 if(page==4){
 for(int j=0;j<200;j++)for(int i=0;i<165;i++){u16 c=portrait[j][i];if(c)hud[(77+i)*240+219-j]=c;}
 }else sprite(&pages[page>4?4:page][0][0],320,120,0,60);}
 else if(mode==2){counter(0,lives,10);counter(2,bits,112);counter(1,coins,218);sprite(&meter[health>0?health:0][0][0],52,52,shield?108:134,43);if(shield)sprite(&meter[shield][0][0],52,52,161,43);}
}
typedef struct{int count;Part parts[40];} Model;
static Model actors[15];
typedef struct{int zone,id;float X,Y,Z;} Item;
#include "items.h"
typedef struct{float x,y,z,nx,ny,nz,bone;} Bind;
typedef struct{int duration,count;float *keys;} Clip;
static Bind*binds;static Clip clips[15];
static bool crouch,pound,broad,groundSpin;static int launchTicks,coinChime;
static ndspWaveBuf sounds[12];static int rates[12];
static void effect(int k){
 if(!audio||!sounds[k].nsamples)return;
 int ch=k+1;if(sounds[k].status==NDSP_WBUF_PLAYING||sounds[k].status==NDSP_WBUF_QUEUED)return;
 ndspChnSetRate(ch,rates[k]);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);ndspChnWaveBufAdd(ch,&sounds[k]);
}
static void extra(void){
 FILE*f=openfile("portrait");readn(f,portrait,sizeof portrait);fclose(f);f=openfile("life");readn(f,meter,sizeof meter);fclose(f);f=openfile("hud");readn(f,icons,sizeof icons);readn(f,digits,sizeof digits);readn(f,pages,sizeof pages);fclose(f);
 f=openfile("motion4");binds=malloc(points*sizeof(Bind));readn(f,binds,points*sizeof(Bind));
 for(int i=0;i<15;i++){
  Clip*c=clips+i;c->duration=number(f);c->count=number(f);
  if(c->count<35||c->count>128)fail("joint count");
  int bytes=(c->duration+1)/2*c->count*48;c->keys=malloc(bytes);readn(f,c->keys,bytes);
 }fclose(f);
 f=openfile("actors");
 for(int i=0;i<15;i++){
  Model*m=actors+i;m->count=number(f);if(m->count>40)fail("parts");
  for(int j=0;j<m->count;j++){
   if(i==4||i==8||i==9||i==13){int w=number(f),h=number(f);fseek(f,w*h*4,SEEK_CUR);int n=number(f);fseek(f,n*sizeof(V),SEEK_CUR);continue;}
   Part*p=m->parts+j;texture(f,p);p->first=start;p->count=number(f);start+=p->count;
   if(start>220000)fail("actor buffer");
   readn(f,buf+p->first,p->count*sizeof(V));
  }
 }fclose(f);
 f=openfile("effects");
 for(int i=0;i<12;i++){rates[i]=number(f);int size=number(f);void*d=linearAlloc(size);readn(f,d,size);DSP_FlushDataCache(d,size);sounds[i].data_vaddr=d;sounds[i].nsamples=size/2;}
 fclose(f);
}

#include "cinematic.h"
static void pose(void){
 int id=launchTicks?11:spin>0?(groundSpin?13:6):air&&pound?8:air&&broad?12:air?(vy>0?2:4):landing?(broad?14:5):crouch?(walk>0?10:9):turning?7:walk>0?(pace<.48f?3:1):0;
 Clip*c=clips+id;
 float tick=id==11?42-launchTicks:id==13?(.449f-spin)*74:id==12||id==8?air:id==14?12-landing:id==6?(.449f-spin)*120:id==2?air:id==4?fmaxf(0,air-23):id==5?12-landing:id==7?10-turning:id==1||id==3||id==10?walk*5:t*60;
 int n=(c->duration+1)/2;float at=(id<2||id==3||id==9||id==10?fmodf(tick,c->duration):fminf(tick,c->duration-1))*.5f;
 const char*name=movie?"DemoMeetKoopa":meeting?"DemoMeetTicoBaby":reward?"PowerStarGet":invincible>60?"DamageSmallFront":launchTicks?"SuperSpinDriverStart":riding?(tongue?"YoshiEat":air?"YoshiJump":walk>0?"YoshiRun":"YoshiWait"):NULL;
 if(name){
  int len=motion(name,movie?movie-1:meeting?meeting-1:reward?reward-1:invincible>60?90-invincible:launchTicks?42-launchTicks:tongue?30-tongue:air?air:fmodf(t*60,walk>0?36:180),&at);
  if(len){n=len;c=&special;id=15+moveIndex;}
 }
 int i0=(int)at,i1=i0+1<n?i0+1:(id<2||id==3||id==9||id==10?0:i0);float a=at-i0;
 static float joint[128*12],previous[128*12],since;
 static int last=-1,zone=-1;
 if(last!=id||zone!=stage){memcpy(previous,joint,sizeof joint);since=zone==stage?t:t-1;last=id;zone=stage;}
 float w=fminf(1,fmaxf(0,(t-since)*9));w=w*w*(3-2*w);
 for(int i=0;i<c->count*12;i++){float p=c->keys[i0*c->count*12+i];joint[i]=previous[i]*(1-w)+w*(p+(c->keys[i1*c->count*12+i]-p)*a);}
 for(int i=0;i<points;i++){
  Bind*b=binds+i;float*m=joint+(int)b->bone*12;
  for(int j=0;j<3;j++){float*r=m+4*j;(&buf[i].p.x)[j]=.1f*(r[0]*b->x+r[1]*b->y+r[2]*b->z+r[3]);}
  float light=.85f+.26f*(m[4]*b->nx+m[5]*b->ny+m[6]*b->nz)+.11f*(m[8]*b->nx+m[9]*b->ny+m[10]*b->nz);
  buf[i].r=buf[i].g=buf[i].b=fminf(1,fmaxf(.5f,light));
 }
}
