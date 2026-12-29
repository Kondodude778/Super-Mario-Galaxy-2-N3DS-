typedef struct {P at,up;float born,size;} Puff;
static Puff puffs[8];
static int puffIndex;
static float stride;
static Part dust;
static void dustAssets(void){
 FILE*f=openfile("dust");int w=number(f),h=number(f);
 if(!C3D_TexInit(&dust.tex,w,h,GPU_RGBA8))fail("dust texture");
 readn(f,dust.tex.data,w*h*4);fclose(f);C3D_TexSetFilter(&dust.tex,GPU_LINEAR,GPU_LINEAR);C3D_TexFlush(&dust.tex);
 dust.first=start;start+=48;
}
static void footstep(P old,int airborne){
 P delta=add((P){x,y,z},mul(old,-1));
 float distance=sqrtf(dot(delta,delta));
 if(air||launchTicks||distance>8){stride=0;return;}
 int impact=airborne>6;
 if(!impact&&(distance<.12f||pace<.14f))return;
 stride+=distance;if(!impact&&stride<14)return;stride=0;
 P dir=unit(delta),right=cross(vertical,front);
 cue(impact?33:31+(puffIndex&1));
 for(int i=0;i<(impact?2:1);i++){
  int j=puffIndex++%8;
  P pos=add((P){x,y,z},mul(right,(j&1?1:-1)*(impact?4:1.7f)));
  if(!impact)pos=add(pos,mul(dir,-3));
  puffs[j]=(Puff){pos,vertical,t,impact?6:2.8f+pace*2};
 }
}
static void dustDraw(C3D_Mtx pv,P eye,P aim){
 P look=unit(add(aim,mul(eye,-1))),r=unit(cross(look,vertical)),u=cross(r,look);
 int n=0;
 for(int j=0;j<8;j++){
  Puff p=puffs[j];float a=(t-p.born)*3.1f;if(!p.size||a<0||a>=1)continue;
  P center=add(p.at,mul(p.up,1.4f+a*5));float size=p.size*(.58f+.85f*a);
  for(int k=0;k<6;k++){
   int i=k==1||k==2||k==4,b=k==2||k>=4;
   P v=add(center,add(mul(r,size*(2*i-1)),mul(u,size*(1-2*b))));
   buf[dust.first+n++]=(V){v,1,.98f,.93f,((int)(a*8)+.01f+.98f*i)/8,.01f+.98f*b};
  }
 }
 if(!n)return;
 matrix(&pv);C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_COLOR);C3D_AlphaTest(true,GPU_GREATER,2);
 C3D_TexBind(0,&dust.tex);C3D_DrawArrays(GPU_TRIANGLES,dust.first,n);
 C3D_DepthTest(true,GPU_GEQUAL,GPU_WRITE_ALL);C3D_AlphaTest(true,GPU_GREATER,90);
}
