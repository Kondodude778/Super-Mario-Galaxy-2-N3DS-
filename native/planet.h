static P add(P a,P b){return(P){a.x+b.x,a.y+b.y,a.z+b.z};}
static P mul(P a,float b){return(P){a.x*b,a.y*b,a.z*b};}
static P cross(P a,P b){return(P){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
static float dot(P a,P b){return a.x*b.x+a.y*b.y+a.z*b.z;}
static P unit(P a){return mul(a,1/sqrtf(fmaxf(dot(a,a),1e-8f)));}
static P vertical={0,1,0},front={0,0,1};
static bool curved(void){return stage==2||stage==9||stage==13;}
static float surface(P d){
 float best=0;
 for(int i=0;i<floors;i++){
  P*p=floorTri+i*3,e=add(p[1],mul(*p,-1)),g=add(p[2],mul(*p,-1)),q=cross(d,g);
  float det=dot(e,q);if(fabsf(det)<1e-6f)continue;
  float a=-dot(*p,q)/det;if(a<-.001f||a>1.001f)continue;
  P s=cross(mul(*p,-1),e);float b=dot(d,s)/det;
  if(b>=-.001f&&a+b<=1.001f)best=fmaxf(best,dot(g,s)/det);
 }
 return best;
}
static void alignUp(P d){
 vertical=unit(d);P right=cross(vertical,front);
 if(dot(right,right)<.0001f)right=cross(vertical,(P){1,0,0});
 front=unit(cross(right,vertical));
}
#include "fields.h"
static P diskUp(P p){
 const struct DiskField*field=&fields[stage==9];
 float r=hypotf(p.x,p.z),edge=field->radius;
 float target=fminf(edge,fmaxf(field->hole,r));
 float dy=p.y-field->centerY;
 if(fabsf(target-r)<.01f)return(P){0,dy<0?-1:1,0};
 float k=1-target/fmaxf(.001f,r);
 return unit((P){p.x*k,dy,p.z*k});
}
static float hitFloor(P p,P up){
 float best=-10000;
 for(int i=0;i<floors;i++){
  P*a=floorTri+i*3,e=add(a[1],mul(*a,-1)),g=add(a[2],mul(*a,-1)),q=cross(up,g);
  float det=dot(e,q);if(fabsf(det)<.00001f)continue;
  P rel=add(p,mul(*a,-1));float u=dot(rel,q)/det;if(u<-.001f||u>1.001f)continue;
  P s=cross(rel,e);float v=dot(up,s)/det;if(v<-.001f||u+v>1.001f)continue;
  float h=dot(g,s)/det;if(h<5&&h>best)best=h;
 }
 return best;
}
static void planetStep(float dx,float dz,u32 down){
 P pos={x,y,z},right=cross(vertical,front);
 if(stage!=13){
  P next=add(pos,mul(add(mul(right,dx),mul(front,dz)),2.3f));
  float h=hitFloor(next,vertical);
  if(!air&&(down&(KEY_A|KEY_B))){vy=4.9f;cue(9+rand()%7);}
  vy-=.21f;air++;
  if(vy<=h){if(air>5)landing=10;vy=h;air=0;}
  next=add(next,mul(vertical,vy));if(!air)vy=0;
  if(dot(next,next)>fields[stage==9].range*fields[stage==9].range||air>150){reset();return;}
  x=next.x;y=next.y;z=next.z;alignUp(add(mul(vertical,.74f),mul(diskUp(next),.26f)));return;
 }
 P d=unit(add(pos,mul(add(mul(right,dx),mul(front,dz)),2.3f)));
 float floor=surface(d),r=sqrtf(dot(pos,pos));
 if(floor<5||floor>r+5){d=vertical;floor=surface(d);}
 if(!air&&(down&(KEY_A|KEY_B))){vy=4.9f;cue(9+rand()%7);}
 vy-=.21f;r+=vy;air++;
 if(r<=floor){if(air>5)landing=10;r=floor;vy=0;air=0;}
 if(r<5){reset();return;}
 pos=mul(d,r);x=pos.x;y=pos.y;z=pos.z;alignUp(pos);
}
static void orient(C3D_Mtx*m,P up,P fwd){
 P right=unit(cross(up,fwd));fwd=cross(right,up);
 C3D_Mtx r,tmp;Mtx_Identity(&r);
 for(int i=0;i<3;i++){r.m[4*i+3]=(&right.x)[i];r.m[4*i+2]=(&up.x)[i];r.m[4*i+1]=(&fwd.x)[i];}
 Mtx_Multiply(&tmp,m,&r);*m=tmp;
}
static void modelDraw(int id){
 for(int j=0;j<actors[id].count;j++)drawpart(actors[id].parts+j);
}
#include "bits.h"
static P objects[128];
static void layOut(void){
 for(unsigned i=0;i<sizeof(items)/sizeof(Item);i++){
  Item q=items[i];if(q.id==13||q.zone!=stage)continue;
  P p={q.X,q.Y,q.Z};
  if(stage==13){P d=unit(p);float r=surface(d);if(r>0)p=mul(d,r+(q.id==13?20:3));}
  else if(q.id!=1){float g=ground(q.X,q.Z);if(g>-9000)p.y=fmaxf(g,q.Y);}
  objects[i]=p;
 }
}
static void objectPass(C3D_Mtx*pv){
 for(unsigned i=0;i<sizeof(items)/sizeof(Item);i++){
  Item q=items[i];if(q.id==13||q.zone!=stage||(collected[i/64]&(1ULL<<(i%64))))continue;
  P p=objects[i];int k=q.id;
  if(k==10||k==11)p.x+=8*sinf(t*2+i);
  if(pv){
   C3D_Mtx m=*pv;Mtx_Translate(&m,p.x,p.y,p.z,true);
   if(curved())orient(&m,stage==13?unit(p):diskUp(p),front);
   if(k==0)Mtx_RotateY(&m,t*4,true);
   if(k==4)Mtx_Scale(&m,2,2,2);
   matrix(&m);if(k==4)playActor(0,(int)(t*60));else modelDraw(k);continue;
  }
  P delta=add(p,(P){-x,-y,-z});float h=dot(delta,vertical);
  if(dot(delta,delta)>625||dot(delta,delta)-h*h>144||k==4||k==5||k==13)continue;
  if(k==1){if(vy<=0||h<7||h>22)continue;vy=-1;}
  if(k==10||k==11){
   if(!tongue&&spin<=0&&!(vy<0&&h<-4)){if(!invincible){invincible=90;cue(rand()%2?18+rand()%3:49+rand()%2);if(shield)shield--;else health--;}continue;}
   vy=3.5f;cue(45+rand()%2);
  }
  if(k==0||k==1){sparkle(p);coins++;if(health<3)health++;effect(10);coinChime=6;if(coins>=100){coins=0;lives++;}}
  if(k==2){lives++;effect(6);}
  if(k==6)shield=3;
  if(k==3){if(stage==10){meeting=1;cue(4);}else effect(4);}
  collected[i/64]|=1ULL<<(i%64);
 }
}
