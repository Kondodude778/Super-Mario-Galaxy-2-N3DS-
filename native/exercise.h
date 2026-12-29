down=held=0;
#ifdef CHECK_REWARD
if(frame==0){change(2);startReward();reward=265;}
if(frame==2){mission=3;reward=265;}
if(frame==4){mark("reward check complete");break;}
#else
if(audio){char line[126];sprintf(line,"test track %d position %lu jump %lu spin %lu",track,(unsigned long)ndspChnGetSamplePos(0),(unsigned long)ndspChnGetSamplePos(4),(unsigned long)ndspChnGetSamplePos(8));mark(line);}
if(frame==0){age=0;mode=1;load(0);bottom();}
if(frame==3)effect(3);

if(frame==1){mode=1;age=568;}
if(frame==2){age=1252;step(0,0);}
if(frame==3){float before=x;step(KEY_X,0);if(stage!=0||x!=before)fail("X reset");}
if(frame==4)step(KEY_START,0);
if(frame==5)step(KEY_X,0);
if(frame==6){step(KEY_DDOWN,0);step(KEY_A,0);if(!paused||settings||cursor!=3)fail("profile selection");}
if(frame==7){step(KEY_DUP,0);step(KEY_A,0);if(!selecting)fail("save quit");}
if(frame==8){int old=slot;step(KEY_DDOWN,0);for(int z=0;z<4&&selecting;z++)step(KEY_A,0);if(selecting||slot==old)fail("slot switch");}
if(frame==9){change(4);profile=1;save();change(3);resume();if(stage!=4||profile!=1)fail("save restore");}
if(frame==11){x=390;z=0;y=50;step(0,0);if(stage!=10)fail("first warp");meeting=240;}
if(frame==12){meeting=0;x=945;z=-43;y=-74;step(0,0);if(stage!=11)fail("town warp");}
if(frame==13){collected[1]&=~(1ULL<<61);x=-360;z=-450;y=33;step(0,0);if(!movie)fail("castle trigger");movie=401;}if(frame==14)movie=901;if(frame==15)movie=1351;if(frame==16)movie=1910;
if(frame==17){movie=1930;step(0,0);if(movie)fail("movie end");}
if(frame==18){x=-446;z=-622;y=ground(x,z);step(KEY_R,0);for(int i=0;i<42;i++)step(0,0);if(stage!=2)fail("town launch");}
if(frame==10||(frame>=19&&frame<23)){change(frame-10);char s[48];sprintf(s,"loaded %d",stage);mark(s);}
if(frame==10){pace=1;walk=1;for(int i=0;i<9;i++){P last={x,y,z};x+=2;footstep(last,0);}if(!puffIndex)fail("footstep");mark("dust fired");}
if(frame==23)step(KEY_DRIGHT,0);
if(frame==24){for(int i=0;i<900&&indexRoute;i++)step(0,0);if(indexRoute)fail("ship");}
if(frame==25)change(2);
if(frame>=25&&frame<=29){
 int goal=routeExit;x=launchDir.x;y=launchDir.y;z=launchDir.z;spin=0;step(KEY_R,0);for(int i=0;i<42;i++)step(0,0);
 if(stage!=goal)fail("sky launch");
}
if(frame==30){if(stage!=13)fail("boss zone");bossHP=bossHit=0;startReward();reward=70;}
if(frame==31)reward=265;
if(frame==32){reward=519;step(0,0);mission=1;change(3);step(KEY_R,0);if(!riding)fail("mount");}
if(frame>=33&&frame<=37){
 int goal=routeExit;x=launchDir.x;y=launchDir.y;z=launchDir.z;spin=0;step(KEY_R,0);for(int i=0;i<42;i++)step(0,0);
 if(stage!=goal)fail("yoshi launch");
}
if(frame==38){if(stage!=18)fail("jugem zone");mark("both routes loaded");}
if(frame==39){choice=0;change(12);step(KEY_A,0);if(!missionMenu)fail("menu");}
if(frame>=40&&frame<52){
 int i=frame-40;choice=i/6;change(12);step(KEY_A,0);
 for(int j=0;j<i%6;j++)step(KEY_DRIGHT,0);
 step(KEY_A,0);
 if(stage!=2+i/6||mission!=i%6)fail("mission entry");
 if(mission==2&&!remaining)fail("timer");
 if(mission>=3){for(int n=0;n<3&&routeExit;n++)change(routeExit);if(!hasPrize||prize.y<-9000)fail("green");}
 if(mission==1&&choice==0)change(20);
 if(targetMask){for(int k=0;k<8;k++)if(targetMask&(1<<k)){if(targets[k].y<-9000)fail("target floor");x=targets[k].x;y=targets[k].y;z=targets[k].z;spin=3;missionStep();}if(targetMask)fail("targets");}
 if(hasPrize){x=prize.x;y=prize.y;z=prize.z;missionStep();if(!reward)fail("reward");reward=519;step(0,0);if(!(completed&(1<<i)))fail("completion");}
}
if(frame==52){mark("N7 checks passed");FILE*ok=fopen("sdmc:/passed7.bin","wb");if(ok)fclose(ok);break;}

#endif
