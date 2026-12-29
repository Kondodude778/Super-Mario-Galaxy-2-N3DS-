static Part fileCloud;
static V*cloudVerts;
void fileBackdrop(int uniform,int pad){
 static float drift;
 if(!pad)drift=(svcGetSystemTick()%(120ULL*SYSCLOCK_ARM11))/(120.f*SYSCLOCK_ARM11);
 V*v=cloudVerts+pad*6;
 for(int i=0;i<6;i++){
  int a=i==1||i==2||i==4,b=i==2||i>=4;
  v[i]=(V){{320*a,240-240*b,.5f},1,1,1,drift+(pad?40+320*a:400*a)/512.f,(pad*240+b*240+16)/512.f};
 }
 C3D_Mtx m;Mtx_OrthoTilt(&m,0,320,0,240,0,1,true);
 C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,uniform,&m);
 C3D_DepthTest(false,GPU_ALWAYS,GPU_WRITE_COLOR);C3D_AlphaTest(false,GPU_ALWAYS,0);
 C3D_BufInfo*b=C3D_GetBufInfo();BufInfo_Init(b);BufInfo_Add(b,v,sizeof(V),3,0x210);
 C3D_TexBind(0,&fileCloud.tex);C3D_DrawArrays(GPU_TRIANGLES,0,6);
}
