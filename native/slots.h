
int selectedFile(void){return slot;}
typedef struct {u32 magic,serial;int level,map,quality;float px,py,pz,angle;int coins,lives,shield;u64 mask[2];} Save;
static void path(char *out,int bank){
#ifdef CHECK_BUILD
 sprintf(out,"sdmc:/N5test%d%d.bin",slot,bank);
#else
 sprintf(out,"sdmc:/Galaxy2N5-%d-%d.sav",slot+1,bank);
#endif
}
static Save newest(void){
 Save best={0};
 for(int i=0;i<2;i++){
  char file[60];path(file,i);FILE*f=fopen(file,"rb");if(!f)continue;
  setvbuf(f,NULL,_IONBF,0);Save q;bool ok=fread(&q,sizeof q,1,f)==1;fclose(f);
  if(ok&&q.magic==0x33474c58&&q.serial>best.serial&&(unsigned)q.level<=21&&(q.map&7)<7&&((q.map>>3)&7)<6&&(unsigned)q.quality<3&&isfinite(q.px)&&isfinite(q.py)&&isfinite(q.pz)&&isfinite(q.angle))best=q;
 }
 return best;
}
static int save(void){
 if(mode==1)return 1;
 if(riding)collected[1]|=1ULL<<55;else collected[1]&=~(1ULL<<55);
 Save q={0x33474c58,newest().serial+1,stage,choice|(mission<<3)|(completed<<6)|(((remaining+59)/60)<<18),profile,x,y,z,yaw,coins,lives,shield,{collected[0],collected[1]}};
 char file[60];path(file,q.serial&1);FILE*f=fopen(file,"wb");
 if(!f){mark("save open failed");return 0;}
 bool ok=fwrite(&q,sizeof q,1,f)==1;
 if(fclose(f)||!ok){mark("save failed");return 0;}
 mark("saved");return 1;
}
static int pick(u32 down,int*index,int n){
 if(down&(KEY_DUP|KEY_DLEFT))*index=(*index+n-1)%n;
 if(down&(KEY_DDOWN|KEY_DRIGHT))*index=(*index+1)%n;
 if(down&KEY_TOUCH){
  touchPosition a;hidTouchRead(&a);
  for(int i=0;i<n;i++)if(a.px>=54&&a.px<266&&a.py>=14+i*56&&a.py<56+i*56){*index=i;return 1;}
 }
 return !!(down&KEY_A);
}
void slots(void){prepareHeads();clearUI();page=action=0;filePad();}
static void bottom(void){
 clearUI();
 if(paused){
  for(int i=0;i<(settings?3:4);i++)panel(settings?3+i:i==3?5:i,cursor==i,14+i*56);
 }else if(missionMenu){animate();return;}else if(stage==12){panel(17,0,40);panel(10+choice,1,123);}
 else if(stage>=14)panel(stage==14||stage==15||stage==20?10:11,0,99);
 else if((stage>=2&&stage<=9)||stage==13)panel(stage==9||stage==13?10:stage+8,0,99);
 animate();
}
static void resume(void){
 Save q=newest();profile=q.serial?q.quality:2;choice=q.map&7;mission=(q.map>>3)&7;completed=(q.map>>6)&4095;
 mode=!q.serial?1:q.level==12?3:2;
 coins=q.coins;lives=q.serial?q.lives:4;shield=q.shield;health=3;memcpy(collected,q.mask,sizeof collected);
 bits=__builtin_popcountll((collected[1]>>10)&0xffffffffffULL);load(q.level);
 if(q.serial&&stage!=12){if(mission==2&&choice<2)remaining=60*((q.map>>18)&1023);riding=!!(collected[1]&(1ULL<<55));x=q.px;y=q.py;z=q.pz;yaw=q.angle;if(stage==13)alignUp((P){x,y,z});}
 bottom();mark("slot ready");
}
