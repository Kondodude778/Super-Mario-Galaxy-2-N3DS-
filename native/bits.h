static Part bitMesh[3];
static void bitAssets(void){
 FILE*f=openfile("bits");texture(f,bitMesh);
 for(int i=0;i<3;i++){
  Part*p=bitMesh+i;p->tex=bitMesh->tex;p->first=start;p->count=600;
  readn(f,buf+start,600*sizeof(V));start+=600;
 }
 fclose(f);
}
static P bitPos[5],flashAt;
static int bitCount;
static float flashUntil;
static void scatter(void){
 bitCount=0;flashUntil=0;
 if(stage<2||stage>9)return;
 for(int i=0;i<5;i++){
  float bx=x+(stage==7?1:-1)*(12+10*i),bz=z;
  if(stage==2||stage==9){bx=x+14;bz=z-12-9*i;}
  float floor=ground(bx,bz);
  if(floor<-9000||fabsf(floor-y)>55)continue;
  bitPos[bitCount++]=(P){bx,floor+9+4*sinf(.78f*i),bz};
 }
}
static void sparkle(P p){flashUntil=t+.33f;flashAt=p;}
static void bitDraw(C3D_Mtx pv,P p,float size,int i){
 Mtx_Translate(&pv,p.x,p.y,p.z,true);Mtx_RotateY(&pv,t*3+i,true);Mtx_Scale(&pv,size,size,size);
 matrix(&pv);drawpart(bitMesh+i%3);
}
static void bitsPass(C3D_Mtx*pv){
 for(int i=0;i<bitCount;i++){
  u64 mask=1ULL<<(10+(stage-2)*5+i);
  if(collected[1]&mask)continue;
  P p=bitPos[i];p.y+=sinf(t*3+i);
  if(pv)bitDraw(*pv,p,.75f,i);
  else{
   P d=add(p,(P){-x,-y-7,-z});
   if(dot(d,d)<(spin>0?784:144)){
    collected[1]|=mask;bits++;cue(30);sparkle(p);
   }
  }
 }
 if(!pv)return;
 if(spin>0){
  for(int i=0;i<5;i++){
   float a=t*20+i*1.256637f;
   P p=add((P){x,y,z},add(mul(vertical,8),add(mul(front,12*cosf(a)),mul(cross(vertical,front),12*sinf(a)))));
   bitDraw(*pv,p,.35f,i);
  }
 }
 if(t<flashUntil){
  float q=(flashUntil-t)*3;
  for(int i=0;i<5;i++){
   float a=i*1.256637f,r=14*(1-q);P p=add(flashAt,(P){r*cosf(a),r*.6f,r*sinf(a)});
   bitDraw(*pv,p,.48f*q,i);
  }
 }
}
