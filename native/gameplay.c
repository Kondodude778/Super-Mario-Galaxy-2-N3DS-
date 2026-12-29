#include <3ds.h>
#include <citro3d.h>
#include <math.h>
#include <stdio.h>
#include "snap.h"
#include <string.h>
#include <stdlib.h>
#define LETTER_FRAMES 413
#define APPEAR 93
typedef struct {float x,y,z;} P;
typedef struct {P p;float r,g,b,s,t;} V;
typedef struct {C3D_Tex tex;int first,count;} Part;
typedef struct {short x,y,z,l;} Pose;
#define FLAGS (GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8))
static V *buf;
static int profile=2,settings,dirtyClock;
static u16 buttons[18][2][42][264];
void mark(const char *msg){
 FILE*f=fopen("sdmc:/Galaxy2-N7.log","a");
 if(f){fprintf(f,"%s\n",msg);fclose(f);}
}
#include "curves.h"
typedef struct {int id,active,y;u64 at;} Row;
static Row rows[4];
static int nrows;
static void clearUI(void){nrows=0;}
static void panel(int id,int active,int top){
 Row*r=rows+nrows++;
 if(r->id!=id||r->active!=active||r->y!=top)
  *r=(Row){id,active,top,svcGetSystemTick()};
}
#include "dual.h"
static void overlay(void);
void animate(void){
 u16*fb=hud;
 memset(fb,0,153600);overlay();
 u64 now=svcGetSystemTick();
 for(int i=0;i<nrows;i++){
  Row*r=rows+i;u64 frame=(now-r->at)*60/SYSCLOCK_ARM11;
  float scale=r->active?1.0f+.12f*fminf(1,frame/6.f):1.0f;
  int w=lroundf(184*scale),h=lroundf(42*scale);
  int x0=(320-w)/2,y0=r->y+(42-h)/2;
  for(int col=50;col<270;col++){
   if(col<x0||col>=x0+w)continue;
   int sx=40+(col-x0)*184/w;
   for(int y=0;y<h;y++)if(buttons[r->id][0][y*42/h][sx])fb[col*240+239-y0-y]=buttons[r->id][0][y*42/h][sx];
  }
 }
 
}
static P *floorTri;

static Part world[64],mario[9],sky[3],letter;
static int floors,parts,points,start,loc,stage=-1,mode,choice,paused,cursor,age,track=-1;
static bool audio;
static ndspWaveBuf wave[2];static short*pcm;static Part dim;

static float x,y,z,vy,yaw,face,zoom,spin,walk,t;
static int air;
static const float home[][2]={{-254,0},{0,-55},{-161,12},{0,0},{45,54},{-25,26},{720,857},{-4533,0},{0,680},{0,115},{-158,-43},{-854.38,144.716},{0,0},{0,68},{6,105},{-121,-100},{0,36},{274,195},{0,-15},{20,142},{-40,375},{0,32}};
static void fail(const char *s){mark(s);printf("\n%s",s);while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}exit(1);}
static FILE *openfile(const char *n){char p[80];snprintf(p,sizeof p,"romfs:/%s",n);FILE *f=fopen(p,"rb");if(!f)fail(p);return f;}
static void readn(FILE*f,void*p,size_t n){if(n&&(!p||fread(p,1,n,f)!=n))fail("read");}
static int number(FILE*f){int n;readn(f,&n,4);return n;}
static void starJingle(void){
 if(!audio)return;
 ndspChnReset(0);track=-1;memset(wave,0,sizeof wave);
 FILE*f=openfile("jingle");int rate=number(f),bytes=number(f);
 if(bytes<=0||bytes>3400000)fail("jingle");
 readn(f,pcm,bytes);fclose(f);DSP_FlushDataCache(pcm,bytes);
 ndspChnSetRate(0,rate);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 wave[0].data_vaddr=pcm;wave[0].nsamples=bytes/2;ndspChnWaveBufAdd(0,wave);
}
static void music(int index){
 if(index==track||!audio)return;
 ndspChnReset(0);track=-1;
 if(index<0)return;
 memset(wave,0,sizeof wave);
 char name[12];snprintf(name,sizeof name,"a%d",index);FILE*f=openfile(name);int len=number(f),split=number(f),rate=index>=6?number(f):16000;
 if(len<1||len>1700000||split<0||split>len){fclose(f);mark("invalid music");return;}
 readn(f,pcm,len*2);fclose(f);DSP_FlushDataCache(pcm,len*2);
 float mix[12]={.64f,.64f};ndspChnSetMix(0,mix);ndspChnSetInterp(0,NDSP_INTERP_LINEAR);ndspChnSetRate(0,rate);ndspChnSetFormat(0,NDSP_FORMAT_MONO_PCM16);
 if(split){wave[0].data_vaddr=pcm;wave[0].nsamples=split;ndspChnWaveBufAdd(0,wave);}
 if(split<len){wave[1].data_vaddr=pcm+split;wave[1].nsamples=len-split;wave[1].looping=true;ndspChnWaveBufAdd(0,wave+1);}
 track=index;
}
void openAudio(void){
 hidScanInput();if(hidKeysHeld()&KEY_L)return;
 pcm=linearAlloc(3400000);if(!pcm)return;
 mark("audio init");audio=R_SUCCEEDED(ndspInit());if(audio){mark("DSP ready");music(0);}else mark("DSP unavailable");
}
void closeAudio(void){if(audio){for(int i=0;i<=18;i++)ndspChnWaveBufClear(i);ndspExit();audio=false;}}
static void texture(FILE*f,Part*p){
 int w=number(f),h=number(f);if(!C3D_TexInit(&p->tex,w,h,GPU_RGBA5551))fail("texture");
 static u8 rgba[65536][4];u16*dest=p->tex.data;
 for(int i=0;i<w*h;i+=65536){
  int len=w*h-i<65536?w*h-i:65536;readn(f,rgba,len*4);
  for(int j=0;j<len;j++){u8*a=rgba[j];dest[i+j]=((a[3]>>3)<<11)|((a[2]>>3)<<6)|((a[1]>>3)<<1)|(a[0]>90);}
 }
 C3D_TexSetFilter(&p->tex,GPU_LINEAR,GPU_LINEAR);C3D_TexSetWrap(&p->tex,GPU_REPEAT,GPU_REPEAT);C3D_TexFlush(&p->tex);
}
#include "selector.h"
void releaseFiles(void){freeHeads();}
void initUI(void){fileAssets();FILE*f=openfile("buttons");readn(f,buttons,sizeof buttons);fclose(f);}
#include "extra.h"
#include "paper.h"
static Part horizon[2];
static void assets(void){
 FILE*f=openfile("player");for(int i=0;i<9;i++){
 Part*p=mario+i;texture(f,p);p->count=number(f);if(p->count<0||p->count>176922-points)fail("player size");p->first=points;
 for(int j=0;j<p->count;j++)readn(f,&buf[points++].s,8);}
 fclose(f);
 f=openfile("sky");texture(f,sky);fclose(f);
 f=openfile("horizon");for(int i=0;i<2;i++){texture(f,horizon+i);C3D_TexSetWrap(&horizon[i].tex,GPU_REPEAT,GPU_CLAMP_TO_EDGE);}fclose(f);
 start=points;
 for(int j=0;j<16;j++)for(int i=0;i<32;i++)for(int k=0;k<6;k++){
 float a=(i+((k==1)||(k==2)||(k==4)))/32.f,b=(j+(k==2||k>=4))/16.f;
 float u=a*6.2831853f,v=(b-.5f)*3.1415926f;
 buf[start++]=(V){{500*cosf(v)*sinf(u),500*sinf(v),500*cosf(v)*cosf(u)},1,1,1,a*3,1-b};}
 f=openfile("pause");int dw=number(f),dh=number(f);if(!C3D_TexInit(&dim.tex,dw,dh,GPU_RGBA8))fail("pause");readn(f,dim.tex.data,dw*dh*4);C3D_TexFlush(&dim.tex);fclose(f);dim.first=start;dim.count=6;
 for(int k=0;k<6;k++){int a=k==1||k==2||k==4,b=k==2||k>=4;buf[start++]=(V){{400*a,240-240*b,.5f},1,1,1,a,b};}
 f=openfile("paper");texture(f,&letter);fclose(f);
 letter.first=start;letter.count=6;
 for(int k=0;k<6;k++){
 int a=k==1||k==2||k==4,b=k==2||k>=4;
 buf[start++]=(V){{(a-.5f)*342,(.5f-b)*218,.5f},1,1,1,a*470.f/512,b*300.f/512};}
}
static float tiles[46][4],flip;
static int flipped;
static float ground(float X,float Z){
 float best=-10000;const P*p=floorTri;
 for(int i=0;i<floors;i++,p+=3){
 if((X<p[0].x-1&&X<p[1].x-1&&X<p[2].x-1)||(X>p[0].x+1&&X>p[1].x+1&&X>p[2].x+1)||
 (Z<p[0].z-1&&Z<p[1].z-1&&Z<p[2].z-1)||(Z>p[0].z+1&&Z>p[1].z+1&&Z>p[2].z+1))continue;
 float a=p[1].x-p->x,b=p[1].z-p->z,c=p[2].x-p->x,d=p[2].z-p->z;
 float det=a*d-b*c,dx=X-p->x,dz=Z-p->z;
 if(fabsf(det)<.001f)continue;
 float u=(dx*d-dz*c)/det,v=(dz*a-dx*b)/det;
 if(u>=-.001f&&v>=-.001f&&u+v<=1.001f){float surface=p->y+u*(p[1].y-p->y)+v*(p[2].y-p->y);if(stage!=7||surface<y+8)best=fmaxf(best,surface);}
 }
 if(stage==5)for(int i=0;i<46;i++){
 float*q=tiles[i],a=q[3],dx=X-q[0],dz=Z-q[2];
 float u=(dx*cosf(a)-dz*sinf(a))*(flipped?-1:1),v=dx*sinf(a)+dz*cosf(a);
 if(u<=0&&u>=-50&&fabsf(v)<=25)best=fmaxf(best,q[1]+2.35f);}
 return best;
}
static void drawpart(Part*);static void matrix(C3D_Mtx*);
static void reset(void);
#include "planet.h"
#include "dust.h"
#include "routes.h"
static P ship;static int indexRoute,originChoice;
static const int destination[7]={1,2,6,8,10,13,14};
static void bottom(void);
static void depart(int delta){
 int next=(choice+delta+7)%7;originChoice=choice;choice=next;indexRoute=1;bottom();
}
static void fly(void){
 int target=route[originChoice][choice][indexRoute];P delta=add(nodes[target],mul(ship,-1));float d=sqrtf(dot(delta,delta));
 if(d<=16){ship=nodes[target];if(++indexRoute>=20||route[originChoice][choice][indexRoute]<0){indexRoute=0;cue(0);}}
 else ship=add(ship,mul(delta,16/d));
}
static void reset(void){
 if(stage<0||stage==12)return;
 broad=pound=crouch=groundSpin=false;vertical=(P){0,1,0};front=(P){0,0,1};landing=turning=0;flipped=0;flip=0;
 x=home[stage][0];z=home[stage][1];y=stage==7?1050:0;y=ground(x,z);vy=yaw=spin=walk=0;zoom=1;if(stage==5)yaw=-.75f;face=stage==0||stage==10?1.57f:0;air=0;if(stage==13){alignUp((P){x,y,z});P pos=mul(vertical,surface(vertical));x=pos.x;y=pos.y;z=pos.z;}
}
static void change(int);static int save(void);
#include "mission.h"
static void load(int id){
 memset(backdrop,0,153600);vertical=(P){0,1,0};dirtyClock=1;settings=0;if(id!=stage){
 if(stage>=0){C3D_FrameSync();}for(int i=0;i<parts;i++)C3D_TexDelete(&world[i].tex);free(floorTri);
 char n[12];if(id==12)strcpy(n,"map");else snprintf(n,sizeof n,"%d",id);
 FILE*f=openfile(n);parts=number(f);int count=number(f);floors=number(f);
 if(parts<0||parts>64||count<0||count>220000-start||floors<0||floors>500000)fail("size");
 floorTri=malloc(floors*3*sizeof(P));readn(f,floorTri,floors*3*sizeof(P));int next=start;
 for(int i=0;i<parts;i++){Part*p=world+i;texture(f,p);p->first=next;p->count=number(f);if(p->count<0||p->count>220000-next||p->count%3)fail("mesh size");readn(f,buf+next,p->count*sizeof(V));next+=p->count;}
 if(next!=start+count){fail("mesh total");}fclose(f);stage=id;if(id==5){f=openfile("tiles");readn(f,tiles,sizeof tiles);fclose(f);}}
 missionMenu=0;
 if(id==12||id==11||id==1||(id>=4&&id<=8)){mission=remaining=0;}
 if(id==2||id==3)remaining=mission==2?(id==2?20:60)*60:0;
 movie=meeting=reward=launchTicks=0;
 if(id==13)loadBoss();
 memset(puffs,0,sizeof puffs);stride=0;reset();layOut();scatter();
 launchDir=(P){x,y,z-60};if(stage==2||stage==9)launchDir.y=ground(x,z-60);if(stage==11)launchDir=(P){-446,69,-622};setupRoute(id);if(id>=2&&id<=8)choice=id-2;else if(id==9||id==13)choice=0;ship=nodes[destination[choice]];indexRoute=0;sceneTicks=0;age=paused=cursor=0;
 music(id==12?3:id==1?2:id==11?5:id==0||id==10?1:id==2||id==9?4:id>=3&&id<=8?id+3:id==14||id==15||id==20?4:id>=16?6:-1);
 
}
#include "slots.h"
static void change(int id){mode=id==12?3:2;load(id);bottom();}
static void drawpart(Part*p){
 GPU_TEXTURE_FILTER_PARAM filter=profile==2&&p->first>=start?GPU_NEAREST:GPU_LINEAR;
 C3D_TexSetFilter(&p->tex,filter,filter);
 C3D_TexBind(0,&p->tex);
 for(int j=0;j<p->count;j+=30000)C3D_DrawArrays(GPU_TRIANGLES,p->first+j,p->count-j>30000?30000:p->count-j);
}
static void matrix(C3D_Mtx *m){C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,loc,m);}
static void render(C3D_RenderTarget*screen){
 bool side=stage==0||stage==10||stage==7;
 float dist=(side?128:110)*zoom,up=(side?18:68)*zoom;
 P aim={x,y+12,z},eye={x+dist*sinf(yaw),y+up,z+dist*cosf(yaw)};
 if(stage==12){aim=ship;float zf=zoomed?2.5f:1;eye=(P){aim.x,1350*zf,aim.z+1500*zf};}
 if(mode==1){float u=age/1253.f;eye=(P){x-100*(1-u),y+78-48*u,z+360-180*u};}
 if(curved()){aim=add((P){x,y,z},mul(vertical,10));eye=add(aim,add(mul(front,dist),mul(vertical,up)));}
 C3D_Mtx proj,view,pv,m;
 float fov=.88f;
 if(movie||meeting||reward){float*c=movie?shots[movie-1]:reward?starCamera[reward-1]:meetShots[meeting-1];eye=(P){c[0]*.1f,c[1]*.1f,c[2]*.1f};aim=(P){c[3]*.1f,c[4]*.1f,c[5]*.1f};fov=c[7]*.017453293f;}
 Mtx_PerspTilt(&proj,fov,400.f/240,stage==12?10:stage==7?dist*.84f:1,stage==12?26000:6000,false);
 Mtx_LookAt(&view,FVec3_New(eye.x,eye.y,eye.z),FVec3_New(aim.x,aim.y,aim.z),FVec3_New(vertical.x,vertical.y,vertical.z),false);
 if(reward){
  C3D_Mtx roll,tmp;Mtx_Identity(&roll);Mtx_RotateZ(&roll,-starCamera[reward-1][6]*.017453293f,true);
  Mtx_Multiply(&tmp,&roll,&view);view=tmp;
 }
 Mtx_Multiply(&pv,&proj,&view);m=pv;Mtx_Translate(&m,eye.x,eye.y,eye.z,true);
 if(!beginGPU())return;
 C3D_BufInfo *stream=C3D_GetBufInfo();BufInfo_Init(stream);BufInfo_Add(stream,buf,sizeof(V),3,0x210);
 for(int pass=0;pass<2;pass++){
 C3D_RenderTarget*target=pass?lower:screen;
 if(stage==12&&!sceneTicks)mark(pass?"bottom pass":"top pass");
 if(pass){stream=C3D_GetBufInfo();BufInfo_Init(stream);BufInfo_Add(stream,buf,sizeof(V),3,0x210);extend(&pv);Mtx_Multiply(&m,&proj,&view);Mtx_Translate(&m,eye.x,eye.y,eye.z,true);extend(&m);}
 C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x000000ff,0);C3D_FrameDrawOn(target);
 if(selecting)fileBackdrop(loc,pass);
 if(!pass&&selecting){fileModels(loc);filesTop();composeTop(loc);continue;}
 if(pass&&(stage!=12||selecting)){if(selecting){padModels(loc);filePad();}else animate();compose(loc);continue;}
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_AlphaTest(false,GPU_ALWAYS,0);
 matrix(&m);if(reward){C3D_TexBind(0,&horizon[0].tex);C3D_DrawArrays(GPU_TRIANGLES,points,dim.first-points);}else if(movie){C3D_TexBind(0,&horizon[1].tex);C3D_DrawArrays(GPU_TRIANGLES,points,dim.first-points);}else if(stage==0||stage==10||stage==11)modelDraw(7);else if(stage==12||curved()){C3D_TexBind(0,&horizon[stage==12].tex);C3D_DrawArrays(GPU_TRIANGLES,points,dim.first-points);}else {C3D_TexBind(0,&sky[0].tex);C3D_DrawArrays(GPU_TRIANGLES,points,dim.first-points);}
 matrix(&pv);C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);C3D_AlphaTest(true,GPU_GREATER,90);
 if(movie){matrix(&pv);playActor(3,movie-1);playActor(4,movie-1);playActor(6,movie-1);playActor(7,movie-1);}
 if(meeting){matrix(&pv);playActor(5,meeting-1);m=pv;Mtx_RotateY(&m,-1.570796f,true);Mtx_Translate(&m,-32.93f,10.63f,43,true);matrix(&m);}
 if(movie){m=pv;Mtx_Translate(&m,0,-120,-550,true);Mtx_RotateY(&m,-.524f,true);Mtx_Translate(&m,360,-33,450,true);matrix(&m);}
 if(!reward)for(int i=0;i<parts-(stage==5?3:stage==13?9:0);i++){if(stage==12&&i>0&&fabsf(buf[world[i].first].p.x-ship.x)>(zoomed?4700:2200))continue;drawpart(world+i);}
 if(stage==5)for(int i=0;i<46;i++){
 float*q=tiles[i];if(hypotf(q[0]-x,q[2]-z)>(profile==2?480:profile==1?730:1050))continue;
 m=pv;Mtx_Translate(&m,q[0],q[1],q[2],true);Mtx_RotateY(&m,q[3],true);matrix(&m);drawpart(world+parts-3);
 Mtx_RotateZ(&m,-flip*3.14159265f,true);matrix(&m);drawpart(world+parts-2);drawpart(world+parts-1);
 }
 if(stage==12){m=pv;Mtx_Translate(&m,ship.x,230+18*sinf(t*3),ship.z+110,true);Mtx_RotateY(&m,.3f*sinf(t*2),true);matrix(&m);modelDraw(14);}
 else if(reward){matrix(&pv);playActor(8,reward-1);starFX(pv);}
 else if(mode==2&&!movie&&!meeting){objectPass(&pv);bitsPass(&pv);missionDraw(pv);}
 if(stage!=12&&mode!=0&&(mode!=1||age>=420+LETTER_FRAMES)){
 pose();
 P player=add((P){x,y,z},mul(vertical,launchTicks?2.8f*(42-launchTicks):0));m=pv;Mtx_Translate(&m,player.x,player.y,player.z,true);if(curved())orient(&m,vertical,front);Mtx_RotateY(&m,face,true);if(movie||meeting||reward)m=pv;
 if(riding&&!reward&&!launchTicks){
  matrix(&m);playActor(tongue?12:air?11:walk>0?10:9,tongue?30-tongue:air?(air<24?air:23):(int)(t*60));
  Mtx_Translate(&m,0,7,0,true);
 }
 matrix(&m);
 for(int i=0;i<9;i++)drawpart(mario+i);
 if(mode==2&&!movie&&!meeting&&!reward)dustDraw(pv,eye,aim);
 }
 if(paused){
 Mtx_OrthoTilt(&m,0,400,0,240,0,1,true);matrix(&m);
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_AlphaTest(false,GPU_ALWAYS,0);drawpart(&dim);}
 if(mode==1&&age>=420&&age<420+LETTER_FRAMES){
 int frame=age-420;const float*q=letterKeys[frame<151?frame:frame<353?150:151+frame-353];
 Mtx_OrthoTilt(&m,0,400,0,240,0,1,true);Mtx_Translate(&m,200+.73f*q[0],120+.73f*q[1],0,true);
 Mtx_RotateZ(&m,.017453293f*q[2],true);matrix(&m);C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);drawpart(&letter);}
 if(pass){if(selecting){padModels(loc);filePad();}else animate();compose(loc);}
 else if(selecting){fileModels(loc);filesTop();composeTop(loc);}
 else if(stage==12){memset(topHUD,0,192000);pill(topHUD,72,20,126,32);caption(topHUD,12,72,20,216);pill(topHUD,332,20,124,32);caption(topHUD,zoomed?14:13,332,20,216);composeTop(loc);}
 }
 C3D_FrameEnd(0);if(stage==12&&!sceneTicks++){mark("map submitted");}
}
static void step(u32 down,u32 held){
 if(selecting){int result=fileInput(down);if(result>0){selecting=0;freeHeads();resume();}else if(result<0){selecting=0;freeHeads();bottom();}return;}
 if(mode==1){if(age==210||age==520||age==773)cue(29);
 if(age==569)cue(25);
 if(age==834)cue(27);
 if(age==1044)cue(28);
 if(down&(KEY_A|KEY_TOUCH)){if(age<210)age=209;else if(age<420)age=419;else if(age>610&&age<773)age=772;else if(age>=833&&age<1043)age=1042;else if(age>=1043)age=1252;}
 if(++age>=840+LETTER_FRAMES){change(0);mark("prologue complete");}return;}
 if(movie){if(movie==870)cue(26);if(++movie>1930){movie=0;collected[1]|=1ULL<<61;x=-420;z=-605;y=ground(x,z);vy=0;air=0;mark("castle movie complete");}return;}
 if(meeting){if(++meeting>955)meeting=0;return;}
 if(reward){if(reward==248)cue(34+rand()%4);if(++reward>519){completed|=1<<(choice*6+mission);change(12);save();mark("star collected");}return;}
 if(launchTicks==8)cue(62);
 if(launchTicks){if(launchTicks==32)cue(61);if(launchTicks==22)cue(64);if(--launchTicks==0)change(nextZone);return;}
 if(!paused&&remaining&&!--remaining){change(12);return;}
 if(coinChime&&!--coinChime)effect(11);
 if(invincible)invincible--;
 if(landing)landing--;
 if(turning)turning--;
 
 if(stage==12){
 if(missionMenu){
  if(down&KEY_B){missionMenu=mission=0;bottom();return;}
  if(down&KEY_DRIGHT)mission=(mission+1)%6;
  if(down&KEY_DLEFT)mission=(mission+5)%6;
  if(down&(KEY_DUP|KEY_DDOWN))mission=(mission+3)%6;
  if(down&KEY_TOUCH){
   touchPosition a;hidTouchRead(&a);
   for(int i=0;i<6;i++)if(abs((int)a.px-60-100*(i%3))<45&&abs((int)a.py-90-78*(i/3))<29){mission=i;down|=KEY_A;break;}
  }
  if(down&KEY_A)change(2+choice);
  return;
 }
 if(down&KEY_TOUCH){touchPosition press;hidTouchRead(&press);if(press.py<95){zoomed=!zoomed;return;}if(press.px<64||press.px>=256){if(!indexRoute)depart(press.px<64?-1:1);return;}}
 if(down&KEY_X){zoomed=!zoomed;return;}
 if(indexRoute){fly();return;}
 if(down&(KEY_DDOWN|KEY_DLEFT)){depart(-1);return;}
 if(down&(KEY_DUP|KEY_DRIGHT)){depart(1);return;}
 if(down&(KEY_A|KEY_TOUCH)){
  if(choice<2){missionMenu=1;mission=0;bottom();return;}change(2+choice);return;}
 if(down&KEY_B){change(1);return;}
 if(down&KEY_Y){if(save()){selecting=1;slots();}return;}
 if(down)bottom();
 return;}
 if(down&KEY_START){paused=!paused;cursor=settings=0;bottom();return;}
 if(paused){
 if(down&KEY_X){settings=1;cursor=profile;bottom();return;}
 int n=settings?3:4;
 if(pick(down,&cursor,n)){
  if(settings){profile=cursor;settings=0;cursor=3;dirtyClock=1;save();}
  else if(cursor==0)paused=0;
  else if(cursor==1){change(12);return;}
  else if(cursor==2){if(save()){selecting=1;slots();}return;}
  else {settings=1;cursor=profile;}
 }else if(down&KEY_B){if(settings){settings=0;cursor=3;}else paused=0;}
 if(down)bottom();
 return;}
 bool side=stage==0||stage==10||stage==7;
 if(!side)yaw+=.035f*(!!(held&KEY_DRIGHT)-!!(held&KEY_DLEFT));
 zoom=fmaxf(.45f,fminf(2.8f,zoom+.02f*(!!(held&KEY_DDOWN)-!!(held&KEY_DUP))));
 circlePosition stick;hidCircleRead(&stick);float dx=stick.dx/150.f,dz=side?0:-stick.dy/150.f;
#ifdef CAPTURE
 if(stage==0&&mode==2)dx=.8f;
#endif
 if(tongue)tongue--;
 if(riding&&(down&KEY_Y)){tongue=30;cue(52);}
 if(riding&&(down&KEY_ZL)){riding=0;vy=4;air=1;down&=~KEY_ZL;}
 if(!air){flutter=0;crouch=held&KEY_ZL;pound=false;if(!landing)broad=false;}
 if(crouch&&!air&&(down&(KEY_A|KEY_B))){broad=true;cue(16+rand()%2);}
 if(air&&(down&KEY_ZL)){pound=true;vy=-8;}
 float speed=hypotf(dx,dz);pace=speed;if(speed>1){dx/=speed;dz/=speed;}
 if(speed<.14f){dx=dz=walk=0;}else{float target=atan2f(dx,dz)+yaw;float delta=remainderf(target-face,6.2831853f);if(fabsf(delta)>2.6f&&!turning)turning=10;face+=delta*.32f;walk+=.2f*fminf(1,speed);}
 float factor=riding?1.21f:broad?1.4f:crouch?.42f:1;dx*=factor;dz*=factor;
 float c=cosf(yaw),s=sinf(yaw);
 P prior={x,y,z};int airborne=air;
 if(curved()){planetStep(dx*c+dz*s,dz*c-dx*s,down);}else{
 float nx=x+2.3f*(dx*c+dz*s),nz=z+2.3f*(dz*c-dx*s);
 float f=ground(nx,nz);if(f<y+4){x=nx;z=nz;}else f=ground(x,z);
 if((down&(KEY_A|KEY_B))&&fabsf(y-f)<4&&vy<=0){vy=riding?5.6f:4.9f;if(!broad)cue(riding?40:9+rand()%7);}
 if(pound&&air)vy=-8;
 if(riding&&air&&vy<0&&(held&(KEY_A|KEY_B))&&flutter<32){flutter++;vy=-.38f;}
 vy-=.21f;y+=vy;air++;if(y<=f&&vy<=0){if(air>5)landing=12;y=f;vy=0;air=0;}
 }
 if((down&(KEY_L|KEY_R))&&spin<=0){groundSpin=!air;cue(rand()%2?21+rand()%3:52+rand()%4);effect(8);spin=.449f;flipped^=1;if(vy<0)vy=1;}

 flip=flipped?fminf(1,flip+.085f):fmaxf(0,flip-.085f);
 spin=fmaxf(0,spin-.01667f);footstep(prior,airborne);
 objectPass(NULL);bitsPass(NULL);missionStep();
 if(health<=0||(!curved()&&((stage==7?y<840:y<ground(home[stage][0],home[stage][1])-480)||y<-900))){cue(57+rand()%2);if(--lives<=0)lives=4;health=3;shield=0;reset();}
 if(stage==0&&fabsf(x-392.678f)<25&&fabsf(z-15)<25&&fabsf(y-25)<100)change(10);
 if(stage==10&&fabsf(x-945)<35&&fabsf(z+65)<60)change(11);
 if(stage==11&&!(collected[1]&(1ULL<<61))&&hypotf(x+360,z+450)<155){movie=1;cue(4);mark("castle movie");}
}
int gameplay(C3D_RenderTarget*screen,int uniform){
 loc=uniform;
 buf=linearAlloc(330000*sizeof(V));if(!buf)fail("vertices");mark("loading player");assets();dustAssets();bitAssets();extra();loadFilm();mark("loading stage");
 C3D_BufInfo *bi=C3D_GetBufInfo();BufInfo_Init(bi);BufInfo_Add(bi,buf,sizeof(V),3,0x210);
 C3D_CullFace(GPU_CULL_NONE);
 C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
 C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
 hidScanInput();

 resume();mark("running");
 u64 last=svcGetSystemTick(),next=last,acc=0;
 u32 pending=0;
 const u64 hz=SYSCLOCK_ARM11;
#ifdef CHECK_BUILD
 int frame=0;
#endif
 while(aptMainLoop()){
 hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld();
 if((held&KEY_SELECT)&&(held&KEY_START))break;
#ifdef CHECK_BUILD
 #include "exercise.h"
#endif
 if(paused||selecting||stage==12||down&KEY_START)uiSound(down);
 pending|=down;
 u64 now=svcGetSystemTick(),elapsed=now-last;last=now;
 acc+=60*(elapsed>hz/10?hz/10:elapsed);
 while(acc>=hz){
 acc-=hz;step(pending,held);pending=0;
 if(dirtyClock){last=next=svcGetSystemTick();acc=0;dirtyClock=0;break;}
 if(!paused&&!selecting)t+=1/60.f;
 }
 render(screen);
 if(audio&&ndspChnIsPaused(0)!=(paused||selecting))ndspChnSetPaused(0,paused||selecting);
 animate();
 const int fps=stage==12?30:(paused||selecting)?60:profile==0?20:profile==1?25:60;
 next+=hz/fps;now=svcGetSystemTick();
 if(next>now)svcSleepThread((next-now)*1000000000ULL/hz);
 else if(now-next>hz/fps)next=now;
#ifdef CHECK_BUILD
 if(frame<=5||frame>=10)capture(frame);
 frame++;
#endif
 }
 C3D_FrameSync();closeAudio();
 if(!selecting)save();
 return 0;
}
