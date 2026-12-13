#pragma once
#include <3ds.h>
#include <string.h>
typedef int GPU_BLENDFACTOR;typedef int GPU_TESTFUNC;typedef int GPU_TEXTURE_FILTER_PARAM;
typedef int GPU_TEXTURE_WRAP_PARAM;typedef int C3D_ClearBits;
enum { GPU_ZERO, GPU_ONE, GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, GPU_DST_ALPHA,
GPU_ONE_MINUS_DST_ALPHA, GPU_SRC_COLOR, GPU_ONE_MINUS_SRC_COLOR,
GPU_ALWAYS, GPU_NEVER, GPU_LESS, GPU_LEQUAL, GPU_EQUAL, GPU_GEQUAL, GPU_GREATER,
GPU_NOTEQUAL, GPU_RGBA8, GPU_RGB565, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8, GPU_FLOAT, GPU_UNSIGNED_BYTE,
GPU_LINEAR, GPU_NEAREST, GPU_CLAMP_TO_EDGE, GPU_REPEAT, GPU_MIRRORED_REPEAT,
GPU_VERTEX_SHADER, GPU_CULL_NONE, GPU_TEXTURE0, GPU_PRIMARY_COLOR, GPU_MODULATE,
GPU_REPLACE, GPU_BLEND_ADD, GPU_BLEND_REVERSE_SUBTRACT, GPU_CONSTANT_ALPHA,
GPU_ONE_MINUS_CONSTANT_ALPHA, GPU_TRIANGLES };
#define C3D_UNSIGNED_SHORT 1
#define GPU_WRITE_COLOR 15
#define GPU_WRITE_DEPTH 16
#define GPU_WRITE_ALL 31
#define C3D_CLEAR_COLOR 1
#define C3D_CLEAR_DEPTH 2
#define C3D_CLEAR_ALL 3
#define C3D_FRAME_SYNCDRAW 1
#define C3D_DEFAULT_CMDBUF_SIZE 4096
#define C3D_Both 0
typedef struct { float x,y,z,w; } Vec;
typedef Vec C3D_FVec;
static Vec mock_uniforms[96];
static bool mock_bools[16];
typedef struct { Vec r[4]; } C3D_Mtx;
typedef struct { void *data; } C3D_Tex;
typedef struct { int unused; } C3D_RenderTarget;
typedef struct { int unused; } C3D_AttrInfo;
typedef struct { int unused; } C3D_BufInfo;
typedef struct { int unused; } C3D_TexEnv;
typedef struct { int DVLE[1]; } DVLB_s;
typedef struct { void *vertexShader; } shaderProgram_s;
static unsigned mock_vertices, mock_draws, mock_splits, mock_begins, mock_vblank_waits, mock_indexed_draws;
static const void *mock_indices, *mock_buffer;
static const void *mock_pending_buffers[128], *mock_pending_indices[128];
static unsigned mock_pending_count;
static inline void mock_complete_gpu(void) {
 for(unsigned i=0;i<mock_pending_count;i++) {
  volatile unsigned char v=*(const unsigned char *)mock_pending_buffers[i];
  volatile uint16_t ix=*(const uint16_t *)mock_pending_indices[i];(void)v;(void)ix;
 }
 mock_pending_count=0;
}
static int mock_stride, mock_attributes, mock_end_flags;
static int mock_zwrite, mock_ztest, mock_zfunc;
static C3D_Mtx mock_matrix;
static int mock_blend_eq, mock_blend_src, mock_blend_dst, mock_blend_src_alpha, mock_blend_dst_alpha;
static u32 mock_blend_color;
static inline bool C3D_Init(int n) { (void)n;return true; }
static inline void C3D_Fini(void) {}
static inline C3D_RenderTarget *C3D_RenderTargetCreate(int a,int b,int c,int d) { (void)a;(void)b;(void)c;(void)d;return calloc(1,sizeof(C3D_RenderTarget)); }
static inline void C3D_RenderTargetDelete(C3D_RenderTarget *p) {free(p);}
static inline void C3D_RenderTargetSetOutput(C3D_RenderTarget *p,int a,int b,int c) { (void)p;(void)a;(void)b;(void)c; }
static inline void C3D_RenderTargetClear(C3D_RenderTarget *p,int a,u32 b,u32 c) { (void)p;(void)a;(void)b;(void)c; }
static inline DVLB_s *DVLB_ParseFile(u32 *p,unsigned n) { (void)p;(void)n;return calloc(1,sizeof(DVLB_s)); }
static inline void DVLB_Free(DVLB_s *p) {free(p);}
static inline void shaderProgramInit(shaderProgram_s *p) {(void)p;}
static inline void shaderProgramSetVsh(shaderProgram_s *p,int *v) {(void)p;(void)v;}
static inline void shaderProgramFree(shaderProgram_s *p) {(void)p;}
static inline int shaderInstanceGetUniformLocation(void *p,const char *s) {(void)p;
if(!strcmp(s,"uvScaleFog"))return 24;
const char *names[]={"useLighting","useUv2","useModelUv","useEnvMap","useFog"};
for(int i=0;i<5;i++)if(!strcmp(s,names[i]))return 0x68+i;
return 0;}
static inline void C3D_BindProgram(shaderProgram_s *p) {(void)p;}
static inline C3D_AttrInfo *C3D_GetAttrInfo(void) {static C3D_AttrInfo a;return &a;}
static inline void AttrInfo_Init(C3D_AttrInfo *p) {(void)p;}
static inline void AttrInfo_AddLoader(C3D_AttrInfo *p,int a,int b,int c) {(void)p;(void)a;(void)b;(void)c;}
static inline void Mtx_Zeros(C3D_Mtx *p) {memset(p,0,sizeof *p);}
static inline void Mtx_OrthoTilt(C3D_Mtx *p,float a,float b,float c,float d,float e,float f,bool g) {(void)a;(void)b;(void)c;(void)d;(void)e;(void)f;(void)g;Mtx_Zeros(p);}
static inline bool C3D_FrameBegin(int flags) {mock_complete_gpu();if(flags&C3D_FRAME_SYNCDRAW)mock_vblank_waits++;mock_begins++;return true;}
static inline void C3D_FrameEnd(int flags) {mock_end_flags=flags;}
static inline void C3D_FrameDrawOn(C3D_RenderTarget *p) {(void)p;}
static inline void C3D_FrameSync(void) { mock_vblank_waits++; }
static inline void C3D_FrameSplit(int flags) {(void)flags;mock_splits++;}
static inline void C3D_FVUnifMtx4x4(int a,int b,C3D_Mtx *p) {(void)a;(void)b;mock_matrix=*p;}
static inline void C3D_DepthTest(bool a,int b,int c) {mock_zfunc=b;mock_ztest=a;mock_zwrite=c;}
static inline void C3D_DepthMap(bool a,float b,float c) {(void)a;(void)b;(void)c;}
static inline void C3D_CullFace(int a) {(void)a;}
static inline void C3D_AlphaTest(bool a,int b,int c) {(void)a;(void)b;(void)c;}
static inline void C3D_BlendingColor(u32 c) {mock_blend_color=c;}
static inline void C3D_AlphaBlend(int a,int b,int c,int d,int e,int f) {(void)b;mock_blend_eq=a;mock_blend_src=c;mock_blend_dst=d;mock_blend_src_alpha=e;mock_blend_dst_alpha=f;}
static inline C3D_BufInfo *C3D_GetBufInfo(void) {static C3D_BufInfo b;return &b;}
static inline void BufInfo_Init(C3D_BufInfo *p) {(void)p;}
static inline void BufInfo_Add(C3D_BufInfo *p,const void *b,int s,int a,int mask) {(void)p;mock_buffer=b;mock_stride=s;mock_attributes=a;(void)mask;}
static unsigned mock_texture_failures;
static inline bool C3D_TexInit(C3D_Tex *p,u16 w,u16 h,int f) {
 if(mock_texture_failures){mock_texture_failures--;return false;}
 p->data=calloc(w*h,f==GPU_RGB565?2:4);return p->data!=NULL;
}
static inline void C3D_TexDelete(C3D_Tex *p) {free(p->data);p->data=NULL;}
static inline void C3D_TexSetFilter(C3D_Tex *p,int a,int b) {(void)p;(void)a;(void)b;}
static inline void C3D_TexSetWrap(C3D_Tex *p,int a,int b) {(void)p;(void)a;(void)b;}
static inline void C3D_TexBind(int a,C3D_Tex *p) {(void)a;(void)p;}
static inline C3D_TexEnv *C3D_GetTexEnv(int a) {(void)a;static C3D_TexEnv e;return &e;}
static inline void C3D_TexEnvInit(C3D_TexEnv *p) {(void)p;}
static inline void C3D_TexEnvSrc(C3D_TexEnv *p,int a,int b,int c,int d) {(void)p;(void)a;(void)b;(void)c;(void)d;}
static inline void C3D_TexEnvFunc(C3D_TexEnv *p,int a,int b) {(void)p;(void)a;(void)b;}
static inline void C3D_DrawArrays(int a,int first,int count) {(void)a;(void)first;mock_draws++;mock_vertices+=count;}

static inline float C3D_GetDrawingTime(void) {return 0;}
static inline C3D_FVec *C3D_FVUnifWritePtr(int type,int id,int count) {(void)type;(void)count;return mock_uniforms+id;}
static inline void C3D_FVUnifSet(int type,int id,float x,float y,float z,float w) {(void)type;mock_uniforms[id]=(Vec){x,y,z,w};}
static inline void C3D_BoolUnifSet(int type,int id,bool value) {(void)type;mock_bools[id-0x68]=value;}
static inline void C3D_DrawElements(int prim,int count,int type,const void *indices) {
 (void)prim;if(type!=C3D_UNSIGNED_SHORT)abort();mock_indices=indices;
 if(mock_pending_count>=128)abort();
 mock_pending_buffers[mock_pending_count]=mock_buffer;
 mock_pending_indices[mock_pending_count++]=indices;
 mock_vertices+=count;mock_draws++;mock_indexed_draws++;
}
