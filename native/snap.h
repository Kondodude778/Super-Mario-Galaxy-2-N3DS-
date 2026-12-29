#ifdef CHECK_BUILD
static void capture(int id){
 C3D_FrameSync();char path[64];sprintf(path,"sdmc:/n7-%d.bin",id);
 FILE*fp=fopen(path,"wb");if(fp){
 fwrite(gfxGetFramebuffer(GFX_TOP,GFX_LEFT,NULL,NULL),1,288000,fp);
 fwrite(gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL),1,153600,fp);fclose(fp);}
}
#endif
