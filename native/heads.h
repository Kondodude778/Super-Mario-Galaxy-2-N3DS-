static struct Head {Part parts[4];V*data[4];int n;} heads[10];
#include "cloud.h"
static int headReady;
static void freeHeads(void){
 if(!headReady)return;
 C3D_FrameSync();
 for(int i=0;i<10;i++)for(int j=0;j<heads[i].n;j++){
  C3D_TexDelete(&heads[i].parts[j].tex);linearFree(heads[i].data[j]);
 }
 C3D_TexDelete(&fileCloud.tex);linearFree(cloudVerts);headReady=0;
}
void prepareHeads(void){
 if(headReady)return;
 FILE*f=openfile("fileSky");texture(f,&fileCloud);fclose(f);cloudVerts=linearAlloc(12*sizeof(V));if(!cloudVerts)fail("cloud buffer");
 f=openfile("heads");
 for(int i=0;i<10;i++){
  struct Head*h=heads+i;h->n=number(f);if((unsigned)h->n>4)fail("head count");
  for(int j=0;j<h->n;j++){
   Part*p=h->parts+j;texture(f,p);p->count=number(f);
   int bytes=p->count*sizeof(V);h->data[j]=linearAlloc(bytes);readn(f,h->data[j],bytes);
  }
 }
 fclose(f);headReady=1;mark("3D file meshes ready");
}
void renderHeads(int uniform,int pad){
 static float zooms[2][7];float*scale=zooms[pad];static u64 times[2];u64 prev=times[pad];
 u64 now=svcGetSystemTick();float sec=(now%((u64)SYSCLOCK_ARM11*600))/(float)SYSCLOCK_ARM11;
 float blend=fminf(1,(now-prev)*12.f/SYSCLOCK_ARM11);times[pad]=now;
 C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);C3D_AlphaTest(true,GPU_GREATER,100);
 for(int i=0;i<(page==1?7:3);i++){
  int id=page==1?i+1:page==2&&slot==i?pickIcon+1:faces[i],on=page==1?i==pickIcon:slot==i;
  float x=page==1?(i<4?65+90*i:110+(i-4)*90):84+116*i;
  float y=page==1?(i<4?91:176):145;
  scale[i]+=blend*(on-scale[i]);float size=(page==1?66:90)*(1+.14f*scale[i]);
  if(pad){x=44+77*(i%4)+(i>=4?38:0);y=55+85*(i/4);size=56+14*scale[i];}
  C3D_Mtx m;Mtx_OrthoTilt(&m,0,pad?320:400,0,240,-200,200,true);
  Mtx_Translate(&m,x,240-y+2.4f*sinf(sec*2+i),0,true);
  Mtx_Scale(&m,size,size,-size);Mtx_RotateY(&m,id?(id==3?.45f:0)+.22f*sinf(sec*1.7f+i):sec*.38f+i*2,true);
  if(id==3)Mtx_RotateX(&m,.29f,true);
  C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uniform,&m);
  struct Head*h=heads+(id||!i?id:7+i);
  for(int j=0;j<h->n;j++){
   C3D_BufInfo*b=C3D_GetBufInfo();BufInfo_Init(b);BufInfo_Add(b,h->data[j],sizeof(V),3,0x210);
   C3D_TexBind(0,&h->parts[j].tex);C3D_DrawArrays(GPU_TRIANGLES,0,h->parts[j].count);
  }
 }
}

void fileModels(int uniform){renderHeads(uniform,0);}
void padModels(int uniform){if(page==1)renderHeads(uniform,1);}
