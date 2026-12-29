static int mission,missionMenu,completed,remaining;
static u16 names7[9][32][320];
static int slot,selecting,page,pickIcon,action,zoomed;
static u8 faces[3];static u16 labels5[18][24][216],hand[24][24],numbers[3][28][28];
static ndspWaveBuf cues[68];static int hz5[68];static int cueNow[6]={-1,-1,-1,-1,-1,-1};
static struct Panel7{int w,h;u16 pixels[9600];}panels[9];
static u16 type7[18][26][216];
static void fileAssets(void){
 FILE*g=openfile("missions");readn(g,names7,sizeof names7);fclose(g);
 g=openfile("panels");
 for(int i=0;i<9;i++){struct Panel7*p=panels+i;p->w=number(g);p->h=number(g);if(p->w*p->h>9600)fail("panel");readn(g,p->pixels,p->w*p->h*2);}fclose(g);
 g=openfile("type7");readn(g,type7,sizeof type7);fclose(g);
 FILE*f=openfile("files5");fseek(f,8*90*90*2,SEEK_SET);readn(f,labels5,sizeof labels5);readn(f,hand,sizeof hand);readn(f,numbers,sizeof numbers);fclose(f);
 f=fopen("sdmc:/Galaxy2N5.icons","rb");if(f){fread(faces,1,3,f);fclose(f);}
#ifdef CHECK_BUILD
 memset(faces,0,3);
#endif
 for(int i=0;i<3;i++)if(faces[i]>7)faces[i]=0;
 f=openfile("cues");
 for(int i=0;i<68;i++){if(i==34){fclose(f);f=openfile("more");}if(i==31){fclose(f);f=openfile("footsteps");}if(i==25){fclose(f);f=openfile("storyAudio");}hz5[i]=number(f);int size=number(f);if(!size)continue;void*p=linearAlloc(size);readn(f,p,size);DSP_FlushDataCache(p,size);cues[i].data_vaddr=p;cues[i].nsamples=size/2;}
 fclose(f);
}
void cue(int i){
 if(!audio||i<0||i>=68||!cues[i].nsamples)return;
 int k=i>=60?2:i>=34?3:i>=31?5:i<3?0:i==3||i==25||i==26?1:i==7||i==8||i==29||i==30?2:i==27||i==28?4:3,ch=13+k;
 if(cueNow[k]==i&&i<3&&(cues[i].status==NDSP_WBUF_PLAYING||cues[i].status==NDSP_WBUF_QUEUED))return;
 ndspChnWaveBufClear(ch);cueNow[k]=i;
 cues[i].status=NDSP_WBUF_FREE;cues[i].next=NULL;
 ndspChnSetRate(ch,hz5[i]);ndspChnSetFormat(ch,NDSP_FORMAT_MONO_PCM16);ndspChnWaveBufAdd(ch,cues+i);
}
void uiSound(u32 d){
 if(d&KEY_B)cue(2);else if(d&(KEY_A|KEY_START|KEY_X|KEY_TOUCH))cue(1);else if(d&(KEY_DLEFT|KEY_DRIGHT|KEY_DUP|KEY_DDOWN))cue(0);
}
extern u16 topHUD[400*240];
static void blit5(u16*dest,const u16*src,int w,int h,int cx,int cy,int size,int tint){
 int H=size*h/w,W=dest==hud?320:400;
 for(int j=0;j<H;j++)for(int i=0;i<size;i++){
  int x=cx+i-size/2,y=cy+j-H/2;if((unsigned)x>=W||(unsigned)y>=240)continue;
  u16 c=src[(j*h/H)*w+i*w/size];if(!c)continue;
  if(tint==1)c=(c&0x7fe0)|((c>>6)&31);
  if(tint==2)c=(c&2047)|((c&0x7c0)<<5);
  dest[x*240+239-y]=c;
 }
}
static void caption(u16*d,int n,int x,int y,int w){blit5(d,&type7[n][0][0],216,26,x,y,216,0);(void)w;}
static void pill(u16*d,int x,int y,int w,int h){
 for(int i=0;i<9;i++)if(panels[i].w==w&&panels[i].h==h){
  blit5(d,panels[i].pixels,w,h,x,y,w,0);return;
 }
}
#include "heads.h"
void filesTop(void){
 memset(topHUD,0,400*240*2);
 pill(topHUD,200,25,292,32);caption(topHUD,page==1?1:page==2?17:page==3?2:0,196,25,205);
 if(!page)blit5(topHUD,&hand[0][0],24,24,314,25,22,0);
 if(page!=1)for(int i=0;i<3;i++)blit5(topHUD,&numbers[i][0][0],28,28,84+116*i,69,29,0);
}
void filePad(void){
 memset(hud,0,153600);
 if(page==1){
  pill(hud,160,207,205,38);caption(hud,5+pickIcon,160,207,180);
 }else if(!page){
  pill(hud,160,49,224,38);caption(hud,16,160,49,208);
  for(int i=0;i<3;i++){pill(hud,60+100*i,124,i==slot?98:84,i==slot?62:50);blit5(hud,&numbers[i][0][0],28,28,60+i*100,124,30,0);}
  pill(hud,160,198,224,38);caption(hud,faces[slot]?2:1,160,198,188);
 }else{
  for(int i=0;i<(page==2?2:3);i++){int y=57+i*62;pill(hud,160,y,action==i?220:184,42);caption(hud,page==2?(i?4:15):2+i,160,y,170);}
 }
}
static void remember(void){
#ifdef CHECK_BUILD
 return;
#endif
 FILE*f=fopen("sdmc:/Galaxy2N5.icons","wb");if(f){fwrite(faces,1,3,f);fclose(f);}}
int filePage(void){return page;}
int fileInput(u32 d){
 if(!d)return 0;
 int delta=!!(d&(KEY_DRIGHT|KEY_DDOWN))-!!(d&(KEY_DLEFT|KEY_DUP));
 if(d&KEY_B){if(!page)return -1;page=page==2?1:0;action=0;return 0;}
 bool ok=d&KEY_A;touchPosition a={0};if(d&KEY_TOUCH)hidTouchRead(&a);
 if(!page){
  slot=(slot+delta+3)%3;
  if(d&KEY_TOUCH&&a.py>86&&a.py<162){slot=a.px<110?0:a.px<210?1:2;ok=true;}
  if(ok){page=faces[slot]?3:1;pickIcon=faces[slot]?faces[slot]-1:0;action=0;}
 }else if(page==1){
  pickIcon=(pickIcon+7+delta)%7;
  if(d&KEY_TOUCH)for(int i=0;i<7;i++)if(abs(a.px-44-77*(i%4)-(i>=4?38:0))<38&&abs(a.py-55-85*(i/4))<39){pickIcon=i;ok=true;}
  if(ok){page=2;action=0;}
 }else{
  int n=page==2?2:3;action=(action+n+delta)%n;
  if(d&KEY_TOUCH&&abs(a.px-160)<110)for(int i=0;i<n;i++)if(abs(a.py-57-i*62)<24){action=i;ok=true;}
  if(ok){
   if(page==2){if(!action){faces[slot]=pickIcon+1;remember();page=3;}else page=1;}
   else if(!action){page=0;return 1;}else page=action==1?1:0;
   action=0;
  }
 }
 return 0;
}
