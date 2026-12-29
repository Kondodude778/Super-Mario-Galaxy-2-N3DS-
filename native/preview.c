#include "dual.h"
#include <3ds.h>
#include <citro3d.h>
#include <stdio.h>
#include "snap.h"
#include <stdlib.h>
#include <math.h>
#include <string.h>
asm(".section .rodata\n.balign 16\ngpu:\n.incbin \"scene.shbin\"\ngpuend:\n.text");
extern const unsigned char gpu[],gpuend[];
typedef float Mat[3][4];
static void PSMTXConcat(const Mat a,const Mat b,Mat c){
 for(int i=0;i<3;i++)for(int j=0;j<4;j++)
  c[i][j]=a[i][0]*b[0][j]+a[i][1]*b[1][j]+a[i][2]*b[2][j]+(j==3?a[i][3]:0);
}
typedef struct{float cam[8];Mat planets[10],roots[3];} Frame;
typedef struct{float x,y,z,r,g,b,s,t;} Vertex;
typedef struct{int type,n,ni;C3D_Tex tex;Vertex *src,*v;u8 *joint;u16 *idx;} Mesh;
static Mesh parts[64];
static Frame frames[1270];
static Mat *bones[3],world[3][130];
static int lengths[3],counts[3],np;
void mark(const char*);
void initUI(void);void openAudio(void);void closeAudio(void);int selectedFile(void);
void fileBackdrop(int,int);void slots(void);void padModels(int);void fileModels(int);void releaseFiles(void);
void animate(void);
int choose(u32);
int gameplay(C3D_RenderTarget*,int);
static void check(int ok){
 if(!ok){mark("Resource load failed");while(aptMainLoop()){hidScanInput();if(hidKeysDown()&KEY_START)break;gspWaitForVBlank();}exit(1);}
}
static void readn(FILE*f,void*p,size_t n){check(p&&fread(p,1,n,f)==n);}
static int num(FILE*f){int n;readn(f,&n,4);return n;}
static void load(void){
 FILE*f=fopen("romfs:/motion","rb");check(f!=NULL);readn(f,frames,sizeof frames);
 for(int i=0;i<3;i++){
  lengths[i]=num(f);counts[i]=num(f);check(counts[i]>0&&counts[i]<=130&&lengths[i]>0&&lengths[i]<=280);
  int size=((lengths[i]+1)/2)*counts[i]*sizeof(Mat);
  bones[i]=malloc(size);readn(f,bones[i],size);
 }
 fclose(f);
 f=fopen("romfs:/scene","rb");check(f!=NULL);
 while(np<64){
  Mesh *p=parts+np;
  if(fread(&p->type,4,1,f)!=1)break;
  p->n=num(f);p->ni=num(f);int w=num(f),h=num(f);
  check(p->type>=0&&p->type<=8&&p->n>0&&p->n<=65535&&p->ni>0&&p->ni<=1000000);
  check(C3D_TexInit(&p->tex,w,h,GPU_RGBA8));
  readn(f,p->tex.data,w*h*4);C3D_TexSetFilter(&p->tex,GPU_LINEAR,GPU_LINEAR);
  GPU_TEXTURE_WRAP_PARAM mode=p->type>=5?GPU_CLAMP_TO_EDGE:GPU_REPEAT;
  C3D_TexSetWrap(&p->tex,mode,mode);C3D_TexFlush(&p->tex);
  int size=p->n*sizeof(Vertex);p->v=linearAlloc(size);check(p->v!=NULL);
  p->src=malloc(size);readn(f,p->src,size);memcpy(p->v,p->src,size);
  p->joint=malloc(p->n);readn(f,p->joint,p->n);
  p->idx=linearAlloc(2*p->ni);readn(f,p->idx,2*p->ni);for(int j=0;j<p->ni;j++)check(p->idx[j]<p->n);
  if(p->type>=1&&p->type<=4)for(int j=0;j<p->n;j++)check(p->joint[j]<(p->type==1?10:counts[p->type-2]));
  np++;
 }
 fclose(f);mark("title loaded");
}
static void skin(Mesh*p,Mat *m){
 for(int j=0;j<p->n;j++){
  Vertex *v=p->src+j;float *dst=&p->v[j].x;
  for(int r=0;r<3;r++){float*a=m[p->joint[j]][r];dst[r]=a[0]*v->x+a[1]*v->y+a[2]*v->z+a[3];}
 }
}
u16 hud[320*240];
u16 topHUD[400*240];
void filesTop(void);int fileInput(u32);int filePage(void);void filePad(void);
static C3D_Tex canvas,topCanvas;
static Vertex*quad;
void layer(int location,int width,u16*data,C3D_Tex*tex){
 u16*dst=tex->data;
 for(int y=0;y<240;y++)for(int x=0;x<width;x++){
  u16 c=data[x*240+239-y];
  int v=255-y;
  int j=(((v>>3)*64+(x>>3))<<6)+(x&1)+2*(v&1)+2*(x&2)+4*(v&2)+4*(x&4)+8*(v&4);
  dst[j]=c?(c&0xffc0)|((c&31)<<1)|1:0;
 }
 C3D_TexFlush(tex);C3D_Mtx m;Mtx_OrthoTilt(&m,0,320,0,240,0,1,true);
 C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,location,&m);
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_AlphaTest(true,GPU_GREATER,0);
 C3D_TexBind(0,tex);
 C3D_BufInfo *bi=C3D_GetBufInfo();BufInfo_Init(bi);BufInfo_Add(bi,quad+(width==400?6:0),sizeof(Vertex),3,0x210);
 C3D_DrawArrays(GPU_TRIANGLES,0,6);
}
void compose(int l){layer(l,320,hud,&canvas);}
void composeTop(int l){layer(l,400,topHUD,&topCanvas);}
int main(void){
 gfxInit(GSP_BGR8_OES,GSP_RGB565_OES,false);osSetSpeedupEnable(true);
 mark("N7 native boot");check(R_SUCCEEDED(romfsInit()));check(C3D_Init(C3D_DEFAULT_CMDBUF_SIZE));
 C3D_RenderTarget*screen=C3D_RenderTargetCreate(240,400,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);check(screen!=NULL);
 C3D_RenderTargetSetOutput(screen,GFX_TOP,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8));
 DVLB_s*sh=DVLB_ParseFile((u32*)gpu,gpuend-gpu);check(sh!=NULL);shaderProgram_s prog;
 shaderProgramInit(&prog);shaderProgramSetVsh(&prog,&sh->DVLE[0]);C3D_BindProgram(&prog);
 int loc=shaderInstanceGetUniformLocation(prog.vertexShader,"proj");check(loc>=0);
 C3D_AttrInfo *ai=C3D_GetAttrInfo();AttrInfo_Init(ai);
 AttrInfo_AddLoader(ai,0,GPU_FLOAT,3);AttrInfo_AddLoader(ai,1,GPU_FLOAT,3);AttrInfo_AddLoader(ai,2,GPU_FLOAT,2);
 C3D_CullFace(GPU_CULL_NONE);
 C3D_TexEnv *env=C3D_GetTexEnv(0);C3D_TexEnvInit(env);
 C3D_TexEnvSrc(env,C3D_Both,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);C3D_TexEnvFunc(env,C3D_Both,GPU_MODULATE);
 C3D_AlphaBlend(GPU_BLEND_ADD,GPU_BLEND_ADD,GPU_SRC_ALPHA,GPU_ONE_MINUS_SRC_ALPHA,GPU_ONE,GPU_ZERO);
 lower=C3D_RenderTargetCreate(240,320,GPU_RB_RGBA8,GPU_RB_DEPTH24_STENCIL8);
 backdrop=linearAlloc(153600);check(lower&&backdrop);memset(backdrop,0,153600);
 initUI();load();
 gfxSetDoubleBuffering(GFX_BOTTOM,true);
 C3D_RenderTargetSetOutput(lower,GFX_BOTTOM,GFX_LEFT,GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8)|GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565));
 check(C3D_TexInit(&canvas,512,256,GPU_RGBA5551));memset(canvas.data,0,512*256*2);
 check(C3D_TexInit(&topCanvas,512,256,GPU_RGBA5551));memset(topCanvas.data,0,262144);quad=linearAlloc(12*sizeof(Vertex));check(quad!=NULL);
 for(int k=0;k<6;k++){int a=k==1||k==2||k==4,b=k==2||k>=4;quad[k]=(Vertex){320*a,240-240*b,.5f,1,1,1,a*320.f/512,b*240.f/256};}
 for(int i=0;i<6;i++){quad[6+i]=quad[i];quad[6+i].s*=1.25f;}
 mark("GPU ready");
 static u16 prompt[30][176];FILE*promptFile=fopen("romfs:/prompt","rb");
 readn(promptFile,prompt,sizeof prompt);fclose(promptFile);
 bool visible=false,started=false;
 u64 begin=svcGetSystemTick(),deadline=begin;
 bool selecting=false,play=false,armed=false;
 unsigned previous=~0u;
 while(aptMainLoop()){
  hidScanInput();u32 down=hidKeysDown(),held=hidKeysHeld();
  if((held&(KEY_START|KEY_SELECT))==(KEY_START|KEY_SELECT))break;
  u64 now=svcGetSystemTick();unsigned t=(now-begin)*30/SYSCLOCK_ARM11;
#ifdef CHECK_BUILD
 static int simulated; t=simulated++*15;
#endif
#ifdef CHECK_BUILD
  if(t>=185){if(selecting){held=0;down=armed?KEY_A:0;}else held=KEY_A|KEY_B;}
#endif
  if(selecting)uiSound(down);
  visible=!selecting&&t>=164;
  if(selecting){
   if(!armed){armed=!(held&(KEY_A|KEY_B|KEY_TOUCH));}
   else {int q=fileInput(down);if(q<0)selecting=false;else if(q){play=true;break;}}
  }else if(t>=164&&(held&(KEY_A|KEY_B))==(KEY_A|KEY_B)){selecting=true;armed=false;visible=false;slots();cue(1);mark("files");}
  unsigned camera=t/2; Frame*f=frames+(camera<139?camera/2:70+(camera-139)%2400/2);
  float*c=f->cam;C3D_Mtx proj,view,pv,sky,ui,rolled;
  Mtx_PerspTilt(&proj,c[7]*M_PI/180,400.f/240,100,800000,false);
  Mtx_LookAt(&view,FVec3_New(c[0],c[1],c[2]),FVec3_New(c[3],c[4],c[5]),FVec3_New(0,1,0),false);
  Mtx_Identity(&rolled);Mtx_RotateZ(&rolled,-c[6]*M_PI/180,true);
  Mtx_Multiply(&pv,&proj,&rolled);Mtx_Multiply(&sky,&pv,&view);pv=sky;
  Mtx_Translate(&sky,c[0],c[1],c[2],true);
  Mtx_OrthoTilt(&ui,-405,405,-228,228,0,1,true);
  float phase=fminf(1,fmaxf(0,((float)t-111)/22));
  float scale=1-powf(1-phase,3)+.10f*sinf(phase*3.14159f);
  Mtx_Scale(&ui,scale,scale,1);
  for(int i=0;i<3;i++){
   Mat*src=bones[i]+(camera%lengths[i])/2*counts[i];
   for(int j=0;j<counts[i];j++)PSMTXConcat(f->roots[i],src[j],world[i][j]);
  }
  if(!beginGPU())continue;
  for(int pass=0;pass<(started?2:1);pass++){
  C3D_RenderTarget*target=pass?lower:screen;
  if(pass){extend(&pv);extend(&sky);}
  C3D_RenderTargetClear(target,C3D_CLEAR_ALL,0x000000ff,0);C3D_FrameDrawOn(target);
  if(selecting)fileBackdrop(loc,pass);else for(int i=0;i<np;i++){
   Mesh*p=parts+i;int k=p->type;
   if(k>=6||(selecting&&k>0))continue;
   if(k==5&&(pass||t<111||selecting))continue;
   if(!pass&&k>0&&k<5&&previous!=t)skin(p,k==1?f->planets:world[k-2]);
   C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,loc,k==0?&sky:k>=5?&ui:&pv);
   if(k==0||k>=5)C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);
   else C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);
   C3D_AlphaTest(true,GPU_GREATER,1);C3D_TexBind(0,&p->tex);
   C3D_BufInfo*bi=C3D_GetBufInfo();BufInfo_Init(bi);BufInfo_Add(bi,p->v,sizeof(Vertex),3,0x210);
   C3D_DrawElements(GPU_TRIANGLES,p->ni,C3D_UNSIGNED_SHORT,p->idx);
  }
  if(!pass&&selecting){fileModels(loc);filesTop();composeTop(loc);}
  if(pass){
   memset(hud,0,sizeof hud);
   if(visible)for(int j=0;j<30;j++)for(int i=0;i<176;i++)hud[(72+i)*240+239-105-j]=prompt[j][i];
   if(selecting){padModels(loc);filePad();}
   compose(loc);
  }
  }
  C3D_FrameEnd(0);
  if(!started){
   mark("top submitted");gspWaitForVBlank();gspWaitForVBlank();mark("first vblanks");openAudio();
   started=true;begin=deadline=svcGetSystemTick();
  }else if(previous==0&&t)mark("dual output submitted");
  previous=t;
#include "snapshot.h"
  deadline+=SYSCLOCK_ARM11/30;now=svcGetSystemTick();
  if(deadline>now)svcSleepThread((deadline-now)*1000000000ULL/SYSCLOCK_ARM11);
  else if(now-deadline>SYSCLOCK_ARM11/30)deadline=now;
 }
 C3D_FrameSync();
 for(int i=0;i<np;i++){Mesh*p=parts+i;C3D_TexDelete(&p->tex);linearFree(p->idx);linearFree(p->v);free(p->src);free(p->joint);}
 for(int i=0;i<3;i++)free(bones[i]);
 releaseFiles();if(play){mark("enter game");gameplay(screen,loc);}
 closeAudio();C3D_FrameSync();C3D_Fini();romfsExit();gfxExit();return 0;
}
