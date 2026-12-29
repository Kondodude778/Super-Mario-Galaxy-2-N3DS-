#pragma once
#include <3ds.h>
#include <citro3d.h>
extern C3D_RenderTarget* lower;
extern u16 *backdrop;
void mark(const char*);
static inline bool beginGPU(void){
 u64 since=svcGetSystemTick();
 while(!C3D_FrameBegin(C3D_FRAME_NONBLOCK)){
  if(svcGetSystemTick()-since>2ULL*SYSCLOCK_ARM11){mark("GPU frame begin timed out");return false;}
  svcSleepThread(500000);
 }
 return true;
}
static inline void extend(C3D_Mtx *m){
 // Landscape coordinates after PICA's quarter turn. Shift the vertical clip interval by two.
 for(int j=0;j<4;j++){m->m[j]+=2*m->m[12+j];m->m[4+j]*=1.25f;}
}
extern u16 hud[320*240];
void compose(int loc);
void cue(int id);
void uiSound(u32 down);

void composeTop(int loc);
