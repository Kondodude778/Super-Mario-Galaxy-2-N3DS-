#include "moves.h"

static Clip special;
static float keys5[90*48*12];
static int moveIndex=-1;
static int motion(const char*name,float frame,float*at){
 for(unsigned i=0;i<sizeof moves/sizeof *moves;i++){
  const struct Move*q=moves+i;
  if(strcmp(q->name,name))continue;
  if(moveIndex!=(int)i){
   FILE*f=openfile("moves");
   if(q->frames>90||q->joints!=48||fseek(f,q->offset,SEEK_SET))fail("move");
   readn(f,keys5,q->frames*q->joints*48);fclose(f);
   special=(Clip){q->length,q->joints,keys5};moveIndex=i;
  }
  *at=fminf(q->frames-1,fmaxf(0,frame)*(q->frames-1)/fmaxf(1,q->length-1));
  return q->frames;
 }
 return 0;
}
typedef struct {int parts,len,stride,frames,joints,offset,first,count,last;Part mesh[14];P*base;u8*ids;float*mat;} Puppet;
static Puppet puppet[16];
static float shots[1930][8],meetShots[955][8];
static FILE*film,*bonus;static float starCamera[519][8];
static void loadFilm(void){
 film=openfile("cast6");FILE*f=film;int next=220000;
 for(int i=0;i<16;i++){
  if(i==8){readn(f,shots,sizeof shots);readn(f,meetShots,sizeof meetShots);bonus=f=openfile("reward");}
  Puppet*a=puppet+i;
  readn(f,a,20);a->offset=ftell(f);a->last=-1;
  if(a->parts>14||a->joints>200)fail("actor header");
  a->mat=malloc(a->joints*48*3);if(!a->mat)fail("pose memory");
  fseek(f,a->frames*a->joints*48,SEEK_CUR);a->first=next;
  if((i>=10&&i<=12)||i==15){
   Puppet*base=puppet+(i==15?14:9);
   a->base=base->base;a->ids=base->ids;a->count=base->count;a->first=base->first;
   memcpy(a->mesh,base->mesh,sizeof a->mesh);
   for(int j=0;j<a->parts;j++){
    int w=number(f),h=number(f);fseek(f,w*h*4,SEEK_CUR);int nv=number(f);fseek(f,nv*33,SEEK_CUR);
   }
   continue;
  }
  for(int j=0;j<a->parts;j++){
   Part*p=a->mesh+j;texture(f,p);p->first=next;p->count=number(f);
   next+=p->count;if(next>330000)fail("movie size");
   readn(f,buf+p->first,p->count*sizeof(V));
   if((i==5||i==6)&&j==0){
    for(int k=0;k<p->count;k++){
     V*v=buf+p->first+k;float light=.85f+v->r*.6f;
     v->r=light*2.1f;v->g=light*1.92f;v->b=light*1.4f;
    }
   }
   a->count=next-a->first;a->ids=realloc(a->ids,a->count);
   if(!a->ids)fail("joint memory");
   readn(f,a->ids+p->first-a->first,p->count);
  }
  a->base=malloc(a->count*sizeof(P));if(!a->base)fail("movie memory");
  for(int k=0;k<a->count;k++)a->base[k]=buf[a->first+k].p;
 }
 readn(f,starCamera,sizeof starCamera);
}
static void drawpart(Part*);
static void playActor(int id,int tick){
 Puppet*a=puppet+id;int key=(tick%a->len)/a->stride;
 if(a->last!=key){
  FILE*src=id<8?film:bonus;int size=a->joints*48;fseek(src,a->offset+key*size,SEEK_SET);readn(src,a->mat,size*(key+1<a->frames?2:1));a->last=key;
 }
 int n=a->joints*12;
 float w=key+1<a->frames?((tick%a->len)%a->stride)/(float)a->stride:0;
 float*blended=a->mat+2*n;
 for(int k=0;k<n;k++)blended[k]=w?a->mat[k]*(1-w)+a->mat[k+n]*w:a->mat[k];
 {
  for(int k=0;k<a->count;k++){
   P v=a->base[k];float*r=blended+12*a->ids[k];P*d=&buf[a->first+k].p;
   for(int j=0;j<3;j++,r+=4)(&d->x)[j]=r[0]*v.x+r[1]*v.y+r[2]*v.z+.1f*r[3];
  }
 }
 if(id==8&&a->parts==4){
  // The Wii reflection pass duplicates the body geometry.
  C3D_TexEnv*env=C3D_GetTexEnv(0);
  C3D_TexEnvColor(env,mission>=3?0xff20cc08:0xff0099d9);
  C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);
  C3D_TexEnvFunc(env,C3D_RGB,GPU_ADD);
  drawpart(a->mesh+2);
  env=C3D_GetTexEnv(0);
  C3D_TexEnvFunc(env,C3D_RGB,GPU_MODULATE);
  C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
  drawpart(a->mesh);drawpart(a->mesh+3);
  return;
 }
 for(int i=0;i<a->parts;i++)drawpart(a->mesh+i);
}
