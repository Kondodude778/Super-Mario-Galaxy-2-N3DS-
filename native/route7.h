static P prize,targets[8];
static int targetMask,hasPrize;
static P egg,foe,jugem;
static int routeExit,foeAlive,jugemHP,hitTimer,attackTime;
static void setupRoute(int id){
 static const int exits[22]={[11]=2,[2]=14,[14]=15,[15]=9,[9]=20,[20]=13,[3]=21,[21]=16,[16]=19,[19]=17,[17]=18};
 static const float spans[22]={[2]=120,[14]=30,[15]=70,[9]=130,[20]=90,[3]=160,[21]=72,[16]=90,[19]=55,[17]=40};
 routeExit=exits[id];tongue=flutter=0;
 hasPrize=targetMask=0;
 if(mission==0&&id==17)hasPrize=1;
 if(mission==1&&id==2)routeExit=9;
 if(mission==1&&id==20){targetMask=15;hasPrize=1;}
 if(mission==2&&id==3){targetMask=255;hasPrize=1;}
 if(mission>=3){
  const int goals[2][3]={{2,14,15},{3,21,16}};
  if(id==goals[id==3||id==21||id==16][mission-3])hasPrize=1;
 }
 if(hasPrize){
  routeExit=0;
  prize=(P){x,0,z-spans[id]*.81f};prize.y=ground(x,prize.z);
  for(int i=0;i<8;i++){
   float X=x+(i%2?9:-9),Z=z-spans[id]*(.29f+.14f*(i/2));
   targets[i]=(P){X,ground(X,Z),Z};
  }
 }
 if(id!=3&&!(id>=16&&id<=19)&&id!=21)riding=0;
 if(id==3)riding=0;
 if(routeExit&&id!=11){
  launchDir=(P){x,0,z-spans[id]};launchDir.y=ground(x,launchDir.z);
  if(launchDir.y<-9000)fail("launch ground");
 }
 foeAlive=!targetMask&&id>=14&&id!=18;
 foe=(P){x,0,z-spans[id]*.53f};foe.y=ground(foe.x,foe.z);
 egg=(P){x,0,z-16};egg.y=ground(x,egg.z);
 jugem=(P){0,ground(0,-90),-90};jugemHP=3;hitTimer=attackTime=0;
}
static void startReward(void){
 collected[1]|=1ULL<<(stage==18?59:60);reward=1;vertical=(P){0,1,0};
 riding=0;starJingle();dirtyClock=1;mark("reward camera");
}
static void starFX(C3D_Mtx pv){
 for(int i=0;i<10;i++){
  float a=i*.62832f+t*1.7f,r=16+4*cosf(t*4+i);
  bitDraw(pv,(P){r*cosf(a),12+r*sinf(a),-6+6*cosf(a*2)},.18f+.09f*sinf(t*7+i),i);
 }
}
static void missionDraw(C3D_Mtx pv){
 if(stage==13){battleDraw(pv);return;}
 C3D_Mtx m;
 if(hasPrize){
  if(!targetMask){m=pv;Mtx_Translate(&m,prize.x,prize.y+10+sinf(t*3),prize.z,true);Mtx_RotateY(&m,t*2,true);matrix(&m);
   C3D_TexEnv*env=C3D_GetTexEnv(0);
   if(mission>=3){C3D_TexEnvColor(env,0xff60ff35);C3D_TexEnvSrc(env,C3D_RGB,GPU_TEXTURE0,GPU_CONSTANT,0);}
   modelDraw(12);
   if(mission>=3)C3D_TexEnvSrc(C3D_GetTexEnv(0),C3D_RGB,GPU_TEXTURE0,GPU_PRIMARY_COLOR,0);
  }
  for(int i=0;i<8;i++)if(targetMask&(1<<i)){
   P a=targets[i];m=pv;Mtx_Translate(&m,a.x,a.y,a.z,true);Mtx_RotateY(&m,atan2f(x-a.x,z-a.z),true);matrix(&m);modelDraw(11);
  }
 }
 if(stage==3&&!riding){m=pv;Mtx_Translate(&m,egg.x,egg.y,egg.z,true);matrix(&m);playActor(13,(int)(t*60));}
 if(foeAlive){m=pv;Mtx_Translate(&m,foe.x,foe.y,foe.z,true);Mtx_RotateY(&m,atan2f(x-foe.x,z-foe.z),true);matrix(&m);modelDraw(stage==14||stage==21?10:11);}
 if(stage==18){
  m=pv;Mtx_Translate(&m,jugem.x,jugem.y+6+2*sinf(t*3),jugem.z,true);Mtx_RotateY(&m,atan2f(x-jugem.x,z-jugem.z),true);matrix(&m);
  if(!jugemHP)modelDraw(12);else if(!(hitTimer&4))playActor(attackTime%120>83?15:14,attackTime%120>83?attackTime%120-84:attackTime);
  return;
 }
 if(!routeExit||(stage==11&&!(collected[1]&(1ULL<<61))))return;
 P p=add(launchDir,(P){0,14,0});
 for(int i=0;i<(launchTicks?10:4);i++){
  float a=t*3.1f+i*1.57f;
  bitDraw(pv,add(p,(P){14*cosf(a),14*sinf(a)+(launchTicks?i*5:0),3*sinf(a*2)}),launchTicks?.35f:.18f,i);
 }
 Mtx_Translate(&pv,p.x,p.y,p.z,true);Mtx_RotateX(&pv,1.15f,true);Mtx_RotateY(&pv,t*2,true);matrix(&pv);
 playActor(launchTicks?2:1,launchTicks?(42-launchTicks)*3:(int)(t*60));
}
static void missionStep(void){
 if(stage==3&&!riding&&spin>0&&hypotf(x-egg.x,z-egg.z)<22&&fabsf(y-egg.y)<25){
  riding=1;spin=0;cue(46);sparkle(egg);mark("mounted");return;
 }
 if(hasPrize){
  for(int i=0;i<8;i++)if(targetMask&(1<<i)){
   P a=targets[i];
   if(hypotf(x-a.x,z-a.z)<(tongue?44:15)&&fabsf(y-a.y)<24){
    if(spin>0||tongue||vy<-1){targetMask&=~(1<<i);cue(45);sparkle(a);}
    else if(!invincible){invincible=90;health--;cue(49);}
   }
  }
  if(!targetMask&&hypotf(x-prize.x,z-prize.z)<15&&fabsf(y-prize.y)<25){startReward();return;}
 }
 if(foeAlive){
  float dist=hypotf(x-foe.x,z-foe.z);
  if(dist<(tongue?44:15)&&fabsf(y-foe.y)<22){
   if(spin>0||tongue||vy<-1){foeAlive=0;cue(45);sparkle(foe);coins++;}
   else if(!invincible){invincible=90;health--;cue(49);}
  }
 }
 if(stage==18){
  float dist=hypotf(x-jugem.x,z-jugem.z);
  if(!jugemHP){if(dist<16&&fabsf(y-jugem.y)<24)startReward();return;}
  attackTime++;if(hitTimer){hitTimer--;return;}
  if(dist<(tongue?56:28)&&fabsf(y-jugem.y)<38&&(tongue||spin>0)){
   jugemHP--;hitTimer=55;cue(45);sparkle(jugem);tongue=0;spin=0;
  }else if(attackTime%120>=84&&dist<37&&!invincible&&air<5){invincible=90;health--;cue(50);vy=3;}
  return;
 }
 if(routeExit&&(stage!=11||(collected[1]&(1ULL<<61)))){
  if(spin>0&&hypotf(x-launchDir.x,z-launchDir.z)<20&&fabsf(y-launchDir.y)<35){
   if(remaining&&choice==0)remaining+=600;
   cue(38+rand()%2);cue(66);launchTicks=42;nextZone=routeExit;mark("launch");
  }
 }else if(stage==13){
  if(bossHit){bossHit--;return;}
  if(!bossHP){if(vertical.y>.966f&&y>120)startReward();return;}
  bossClock++;bossDir=unit(add(bossDir,mul(vertical,.012f)));
  if(dot(vertical,bossDir)>.95f){
   if(spin>0){bossHP--;bossHit=bossHP?45:90;bossDir=unit(add(bossDir,mul(front,-.65f)));cue(45);}
   else if(!invincible){if(shield)shield--;else health--;invincible=100;vy=3;cue(18+rand()%3);}
  }
 }
}
