static int bossHP,bossClock,bossHit,nextZone;
static P bossDir,launchDir;
static u16*jointIDs;
static P*rest;
static float*bossM[4];
static void loadBoss(void){
 bossDir=unit((P){.2f,1,-.2f});bossHP=3;bossClock=bossHit=0;
 if(rest)return;
 FILE*f=openfile("boss");int n=number(f);if(n!=44928)fail("boss geometry");
 jointIDs=malloc(n*2);readn(f,jointIDs,n*2);
 rest=malloc(n*sizeof(P));if(!rest)fail("boss memory");
 for(int i=0;i<n;i++)rest[i]=buf[world[6].first+i].p;
 for(int k=0;k<4;k++){
  int joints=number(f);if(joints!=551)fail("boss skeleton");
  int size=joints*16*48;bossM[k]=malloc(size);readn(f,bossM[k],size);
 }
 fclose(f);
}
static P pointOn(P dir,float height){return mul(dir,surface(dir)+height);}
static void battleDraw(C3D_Mtx pv){
 if(!bossHP&&!bossHit){
  Mtx_Translate(&pv,0,140,0,true);Mtx_RotateY(&pv,t*3,true);matrix(&pv);modelDraw(12);return;
 }
 int anim=!bossHP?3:bossHit?1:bossClock%180>=135?2:0;
 int frame=anim==3?(90-bossHit)/6:anim==1?(45-bossHit)/3:anim==2?(bossClock%180-135)/3:bossClock%48/3;
 float*joint=bossM[anim]+frame*551*12;
 for(int i=0;i<44928;i++){
  P v=rest[i];float*r=joint+jointIDs[i]*12;
  P*out=&buf[world[6].first+i].p;
  for(int j=0;j<3;j++,r+=4)(&out->x)[j]=r[0]*v.x+r[1]*v.y+r[2]*v.z+.1f*r[3];
 }
 P p=pointOn(bossDir,0);Mtx_Translate(&pv,p.x,p.y,p.z,true);
 P dir=unit(add(vertical,mul(bossDir,-dot(vertical,bossDir))));
 if(dot(dir,dir)<.5f)dir=front;
 orient(&pv,bossDir,dir);matrix(&pv);for(int i=6;i<parts;i++)drawpart(world+i);
}
#include "route7.h"
