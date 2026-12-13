/* Milestone 1/2 3DS graphics stub implementing p4gl_gl.h and p4gl_context_*
 * so the entire Persona 4 game & RenderWare stack links and boots on New 3DS
 * before wiring the citro3d PICA200 backend in Milestone 3. */
#include <3ds.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "p4gl.h"
#include "p4gl_gl.h"
#include "citro3d_p4.h"

static GLuint s_next_id = 1;
static GLuint s_bound_textures[2];
static unsigned s_active_texture;
#define s_bound_tex s_bound_textures[s_active_texture]
GLuint p4gl_3ds_bound_tex(void) { return s_bound_textures[0]; }
static int s_ctx_open;
static int s_draw_enabled = 1;
static unsigned s_frames;
static float s_clear_color[4];
static int s_suppressed;
static int s_offscreen_target;

void p4gl_3ds_set_offscreen_target(int active)
{
    s_offscreen_target = active != 0;
}

static const GLubyte *P4GL_APIENTRY stub_GetString(GLenum name)
{
    (void)name;
    return (const GLubyte *)"P4PyriteCTR-3DS";
}
static const GLubyte *P4GL_APIENTRY stub_GetStringi(GLenum name, GLuint index)
{
    (void)name; (void)index;
    return (const GLubyte *)"";
}
static void P4GL_APIENTRY stub_GetIntegerv(GLenum pname, GLint *data)
{
    if (!data) return;
    if (pname == GL_MAJOR_VERSION) *data = 3;
    else if (pname == GL_MINOR_VERSION) *data = 0;
    else *data = 0;
}
static void P4GL_APIENTRY stub_GenIds(GLsizei n, GLuint *ids)
{
    for (GLsizei i = 0; i < n; i++) ids[i] = s_next_id++;
}
static void P4GL_APIENTRY stub_DeleteIds(GLsizei n, const GLuint *ids)
{
    if (!ids) return;
    for (GLsizei i = 0; i < n; i++) citro3d_p4_tex_delete(ids[i]);
}
static void P4GL_APIENTRY stub_Bind2(GLenum a, GLuint b)
{
    if (a == GL_TEXTURE_2D) s_bound_tex = b;
}
static void P4GL_APIENTRY stub_Bind1(GLuint a) { (void)a; }
static void P4GL_APIENTRY stub_TexImage2D(GLenum t, GLint l, GLint ifmt, GLsizei w, GLsizei h, GLint b, GLenum fmt, GLenum ty, const void *p)
{
    static unsigned s_ti;
    if (++s_ti <= 6) {
        fprintf(stderr, "[P4PyriteCTR] glTexImage2D #%u tex=%u %dx%d fmt=0x%x ty=0x%x p=%p\n",
                s_ti, (unsigned)s_bound_tex, (int)w, (int)h, (unsigned)fmt, (unsigned)ty, p);
    }
    (void)l; (void)ifmt; (void)b; (void)ty;
    if (t == GL_TEXTURE_2D && fmt == GL_RGBA && s_bound_tex != 0) {
        citro3d_p4_tex_upload(s_bound_tex, w, h, (const uint8_t *)p);
    }
}
static void P4GL_APIENTRY stub_CopyTexSubImage2D(GLenum t, GLint l, GLint xo, GLint yo, GLint x, GLint y, GLsizei w, GLsizei h)
{
    (void)t; (void)l; (void)xo; (void)yo; (void)x; (void)y; (void)w; (void)h;
}
static void P4GL_APIENTRY stub_ActiveTexture(GLenum t)
{ if (t == GL_TEXTURE0 || t == GL_TEXTURE1) s_active_texture = t - GL_TEXTURE0; }
static void P4GL_APIENTRY stub_TexSubImage2D(GLenum t, GLint l, GLint xo, GLint yo, GLsizei w, GLsizei h, GLenum fmt, GLenum ty, const void *p)
{
    (void)l; (void)ty;
    if (t == GL_TEXTURE_2D && fmt == GL_RGBA && s_bound_tex != 0 && p != NULL) {
        citro3d_p4_tex_sub_upload(s_bound_tex, xo, yo, w, h, (const uint8_t *)p);
    }
}
static void P4GL_APIENTRY stub_TexParameteri(GLenum t, GLenum p, GLint v)
{ if (t == GL_TEXTURE_2D) citro3d_p4_tex_parameter(s_bound_tex, p, v); }
static void P4GL_APIENTRY stub_PixelStorei(GLenum p, GLint v) { (void)p; (void)v; }
static void P4GL_APIENTRY stub_ClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{ s_clear_color[0]=r; s_clear_color[1]=g; s_clear_color[2]=b; s_clear_color[3]=a; }
static void P4GL_APIENTRY stub_Clear(GLbitfield m)
{
    if (s_draw_enabled && !s_suppressed && !s_offscreen_target) citro3d_p4_clear(m, s_clear_color);
}
static void P4GL_APIENTRY stub_Flush(void) {}
static void P4GL_APIENTRY stub_Viewport(GLint x, GLint y, GLsizei w, GLsizei h) { (void)x; (void)y; (void)w; (void)h; }
static GLenum P4GL_APIENTRY stub_GetError(void) { return GL_NO_ERROR; }
static void P4GL_APIENTRY stub_Enum2(GLenum a, GLenum b) { (void)a; (void)b; }
static void P4GL_APIENTRY stub_BufferData(GLenum t, GLsizeiptr s, const void *d, GLenum u) { (void)t; (void)s; (void)d; (void)u; }
static void P4GL_APIENTRY stub_VertexAttribPointer(GLuint i, GLint s, GLenum t, GLboolean n, GLsizei st, const void *p)
{
    (void)i; (void)s; (void)t; (void)n; (void)st; (void)p;
}
static void P4GL_APIENTRY stub_VertexAttribDivisor(GLuint i, GLuint d) { (void)i; (void)d; }
static GLuint P4GL_APIENTRY stub_CreateShader(GLenum t) { (void)t; return s_next_id++; }
static void P4GL_APIENTRY stub_ShaderSource(GLuint s, GLsizei c, const GLchar *const *str, const GLint *l) { (void)s; (void)c; (void)str; (void)l; }
static void P4GL_APIENTRY stub_GetShaderiv(GLuint s, GLenum p, GLint *params) { (void)s; (void)p; if (params) *params = 1; }
static void P4GL_APIENTRY stub_GetShaderInfoLog(GLuint s, GLsizei bs, GLsizei *l, GLchar *log)
{
    (void)s; (void)bs;
    if (l) *l = 0;
    if (log && bs > 0) log[0] = '\0';
}
static GLuint P4GL_APIENTRY stub_CreateProgram(void) { return s_next_id++; }
static void P4GL_APIENTRY stub_AttachShader(GLuint p, GLuint s) { (void)p; (void)s; }
static GLint P4GL_APIENTRY stub_GetUniformLocation(GLuint p, const GLchar *n) { (void)p; (void)n; return 0; }
static void P4GL_APIENTRY stub_Uniform1i(GLint l, GLint v) { (void)l; (void)v; }
static void P4GL_APIENTRY stub_Uniform1f(GLint l, GLfloat v) { (void)l; (void)v; }
static void P4GL_APIENTRY stub_Uniform2f(GLint l, GLfloat v0, GLfloat v1) { (void)l; (void)v0; (void)v1; }
static void P4GL_APIENTRY stub_Uniform3f(GLint l, GLfloat v0, GLfloat v1, GLfloat v2) { (void)l; (void)v0; (void)v1; (void)v2; }
static void P4GL_APIENTRY stub_Uniform3fv(GLint l, GLsizei c, const GLfloat *v) { (void)l; (void)c; (void)v; }
static void P4GL_APIENTRY stub_Uniform4f(GLint l, GLfloat v0, GLfloat v1, GLfloat v2, GLfloat v3) { (void)l; (void)v0; (void)v1; (void)v2; (void)v3; }
static void P4GL_APIENTRY stub_Uniform4fv(GLint l, GLsizei c, const GLfloat *v) { (void)l; (void)c; (void)v; }
static void P4GL_APIENTRY stub_DrawArrays(GLenum m, GLint f, GLsizei c) { (void)m; (void)f; (void)c; }
static void P4GL_APIENTRY stub_DrawArraysInstanced(GLenum m, GLint f, GLsizei c, GLsizei inst) { (void)m; (void)f; (void)c; (void)inst; }
static void P4GL_APIENTRY stub_DrawElements(GLenum m, GLsizei c, GLenum t, const void *idx) { (void)m; (void)c; (void)t; (void)idx; }
static void P4GL_APIENTRY stub_DepthMask(GLboolean f) { p4_3ds_draw_state.zwrite = f != 0; }
static void P4GL_APIENTRY stub_BlitFramebuffer(GLint sx0, GLint sy0, GLint sx1, GLint sy1, GLint dx0, GLint dy0, GLint dx1, GLint dy1, GLbitfield m, GLenum f)
{
    (void)sx0; (void)sy0; (void)sx1; (void)sy1; (void)dx0; (void)dy0; (void)dx1; (void)dy1; (void)m; (void)f;
}
static void P4GL_APIENTRY stub_ColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{
    p4_3ds_draw_state.colorMaskDisabled = (!r) | ((!g) << 1) | ((!b) << 2) | ((!a) << 3);
}
static void P4GL_APIENTRY stub_BlendFuncSeparate(GLenum a, GLenum b, GLenum c, GLenum d)
{ (void)c; (void)d; p4_3ds_draw_state.src = a; p4_3ds_draw_state.dst = b; }
static void P4GL_APIENTRY stub_BlendColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) { (void)r; (void)g; (void)b; p4_3ds_draw_state.blendConstantAlpha = a; }
static void P4GL_APIENTRY stub_ProgramParameteri(GLuint p, GLenum n, GLint v) { (void)p; (void)n; (void)v; }
static void P4GL_APIENTRY stub_GetProgramBinary(GLuint p, GLsizei bs, GLsizei *l, GLenum *fmt, void *bin)
{
    (void)p; (void)bs; (void)fmt; (void)bin;
    if (l) *l = 0;
}
static void P4GL_APIENTRY stub_ProgramBinary(GLuint p, GLenum fmt, const void *bin, GLsizei l) { (void)p; (void)fmt; (void)bin; (void)l; }
static void P4GL_APIENTRY stub_UniformMatrix(GLint l, GLsizei c, GLboolean tr, const GLfloat *v) { (void)l; (void)c; (void)tr; (void)v; }
static void P4GL_APIENTRY stub_FramebufferTexture2D(GLenum t, GLenum a, GLenum tt, GLuint tex, GLint lvl) { (void)t; (void)a; (void)tt; (void)tex; (void)lvl; }
static GLenum P4GL_APIENTRY stub_CheckFramebufferStatus(GLenum t) { (void)t; return GL_FRAMEBUFFER_COMPLETE; }
static void P4GL_APIENTRY stub_ReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum fmt, GLenum ty, void *p)
{
    (void)x; (void)y; (void)w; (void)h; (void)fmt; (void)ty; (void)p;
}
static void P4GL_APIENTRY stub_RenderbufferStorage(GLenum t, GLenum ifmt, GLsizei w, GLsizei h) { (void)t; (void)ifmt; (void)w; (void)h; }
static void P4GL_APIENTRY stub_FramebufferRenderbuffer(GLenum t, GLenum a, GLenum rt, GLuint rb) { (void)t; (void)a; (void)rt; (void)rb; }

static int s_cull_enabled;
static GLenum s_cull_face = GL_BACK, s_front_face = GL_CCW;

static void native_update_cull(void)
{
    const int keep_ccw = (s_cull_face == GL_BACK) == (s_front_face == GL_CCW);
    p4_3ds_draw_state.cull = !s_cull_enabled ? P4_3DS_CULL_NONE :
        (keep_ccw ? P4_3DS_KEEP_CCW : P4_3DS_KEEP_CW);
}

static void P4GL_APIENTRY native_CullFace(GLenum face)
{
    if (face != GL_FRONT && face != GL_BACK) return;
    s_cull_face = face;
    native_update_cull();
}

static void P4GL_APIENTRY native_FrontFace(GLenum winding)
{
    if (winding != GL_CW && winding != GL_CCW) return;
    s_front_face = winding;
    native_update_cull();
}

static void P4GL_APIENTRY native_Enable(GLenum state)
{
    if (state == GL_BLEND) p4_3ds_draw_state.blend = 1;
    if (state == GL_DEPTH_TEST) p4_3ds_draw_state.ztest = 1;
    if (state == GL_CULL_FACE) {
        s_cull_enabled = 1;
        native_update_cull();
    }
}
static void P4GL_APIENTRY native_Disable(GLenum state)
{
    if (state == GL_BLEND) p4_3ds_draw_state.blend = 0;
    if (state == GL_DEPTH_TEST) p4_3ds_draw_state.ztest = 0;
    if (state == GL_CULL_FACE) {
        s_cull_enabled = 0;
        native_update_cull();
    }
}
static void P4GL_APIENTRY native_Blend(GLenum src, GLenum dst)
{ p4_3ds_draw_state.src = src; p4_3ds_draw_state.dst = dst; }
static void P4GL_APIENTRY native_BlendEquation(GLenum equation)
{ p4_3ds_draw_state.blendEquation = equation; }
static void P4GL_APIENTRY native_DepthFunc(GLenum func)
{ p4_3ds_draw_state.depthAlways = func == GL_ALWAYS; }
static void P4GL_APIENTRY native_DepthMask(GLboolean write)
{ p4_3ds_draw_state.zwrite = write != 0; }

const GLubyte *(P4GL_APIENTRY *p4gl_glGetString)(GLenum) = stub_GetString;
const GLubyte *(P4GL_APIENTRY *p4gl_glGetStringi)(GLenum, GLuint) = stub_GetStringi;
void (P4GL_APIENTRY *p4gl_glGetIntegerv)(GLenum, GLint *) = stub_GetIntegerv;
void (P4GL_APIENTRY *p4gl_glGenTextures)(GLsizei, GLuint *) = stub_GenIds;
void (P4GL_APIENTRY *p4gl_glDeleteTextures)(GLsizei, const GLuint *) = stub_DeleteIds;
void (P4GL_APIENTRY *p4gl_glBindTexture)(GLenum, GLuint) = stub_Bind2;
void (P4GL_APIENTRY *p4gl_glTexImage2D)(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void *) = stub_TexImage2D;
void (P4GL_APIENTRY *p4gl_glCopyTexSubImage2D)(GLenum, GLint, GLint, GLint, GLint, GLint, GLsizei, GLsizei) = stub_CopyTexSubImage2D;
void (P4GL_APIENTRY *p4gl_glActiveTexture)(GLenum) = stub_ActiveTexture;
void (P4GL_APIENTRY *p4gl_glTexSubImage2D)(GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *) = stub_TexSubImage2D;
void (P4GL_APIENTRY *p4gl_glTexParameteri)(GLenum, GLenum, GLint) = stub_TexParameteri;
void (P4GL_APIENTRY *p4gl_glPixelStorei)(GLenum, GLint) = stub_PixelStorei;
void (P4GL_APIENTRY *p4gl_glClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = stub_ClearColor;
void (P4GL_APIENTRY *p4gl_glClear)(GLbitfield) = stub_Clear;
void (P4GL_APIENTRY *p4gl_glFlush)(void) = stub_Flush;
void (P4GL_APIENTRY *p4gl_glViewport)(GLint, GLint, GLsizei, GLsizei) = stub_Viewport;
GLenum (P4GL_APIENTRY *p4gl_glGetError)(void) = stub_GetError;
void (P4GL_APIENTRY *p4gl_glEnable)(GLenum) = native_Enable;
void (P4GL_APIENTRY *p4gl_glDisable)(GLenum) = native_Disable;
void (P4GL_APIENTRY *p4gl_glBlendFunc)(GLenum, GLenum) = native_Blend;
void (P4GL_APIENTRY *p4gl_glGenVertexArrays)(GLsizei, GLuint *) = stub_GenIds;
void (P4GL_APIENTRY *p4gl_glBindVertexArray)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glGenBuffers)(GLsizei, GLuint *) = stub_GenIds;
void (P4GL_APIENTRY *p4gl_glBindBuffer)(GLenum, GLuint) = p4_3ds_bind_buffer;
void (P4GL_APIENTRY *p4gl_glBufferData)(GLenum, GLsizeiptr, const void *, GLenum) = p4_3ds_buffer_data;
void (P4GL_APIENTRY *p4gl_glEnableVertexAttribArray)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glVertexAttribPointer)(GLuint, GLint, GLenum, GLboolean, GLsizei, const void *) = stub_VertexAttribPointer;
void (P4GL_APIENTRY *p4gl_glVertexAttribDivisor)(GLuint, GLuint) = stub_VertexAttribDivisor;
GLuint (P4GL_APIENTRY *p4gl_glCreateShader)(GLenum) = stub_CreateShader;
void (P4GL_APIENTRY *p4gl_glDeleteShader)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glShaderSource)(GLuint, GLsizei, const GLchar *const *, const GLint *) = stub_ShaderSource;
void (P4GL_APIENTRY *p4gl_glCompileShader)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glGetShaderiv)(GLuint, GLenum, GLint *) = stub_GetShaderiv;
void (P4GL_APIENTRY *p4gl_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei *, GLchar *) = stub_GetShaderInfoLog;
GLuint (P4GL_APIENTRY *p4gl_glCreateProgram)(void) = stub_CreateProgram;
void (P4GL_APIENTRY *p4gl_glDeleteProgram)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glAttachShader)(GLuint, GLuint) = stub_AttachShader;
void (P4GL_APIENTRY *p4gl_glLinkProgram)(GLuint) = stub_Bind1;
void (P4GL_APIENTRY *p4gl_glGetProgramiv)(GLuint, GLenum, GLint *) = stub_GetShaderiv;
void (P4GL_APIENTRY *p4gl_glUseProgram)(GLuint) = stub_Bind1;
GLint (P4GL_APIENTRY *p4gl_glGetUniformLocation)(GLuint, const GLchar *) = stub_GetUniformLocation;
void (P4GL_APIENTRY *p4gl_glUniform2f)(GLint, GLfloat, GLfloat) = stub_Uniform2f;
void (P4GL_APIENTRY *p4gl_glUniform1i)(GLint, GLint) = stub_Uniform1i;
void (P4GL_APIENTRY *p4gl_glUniform1f)(GLint, GLfloat) = stub_Uniform1f;
void (P4GL_APIENTRY *p4gl_glDrawArrays)(GLenum, GLint, GLsizei) = stub_DrawArrays;
void (P4GL_APIENTRY *p4gl_glDrawArraysInstanced)(GLenum, GLint, GLsizei, GLsizei) = stub_DrawArraysInstanced;
void (P4GL_APIENTRY *p4gl_glDrawElements)(GLenum, GLsizei, GLenum, const void *) = stub_DrawElements;
void (P4GL_APIENTRY *p4gl_glDeleteBuffers)(GLsizei, const GLuint *) = p4_3ds_delete_buffers;
void (P4GL_APIENTRY *p4gl_glDepthFunc)(GLenum) = native_DepthFunc;
void (P4GL_APIENTRY *p4gl_glDepthMask)(GLboolean) = native_DepthMask;
void (P4GL_APIENTRY *p4gl_glCullFace)(GLenum) = native_CullFace;
void (P4GL_APIENTRY *p4gl_glBlitFramebuffer)(GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum) = stub_BlitFramebuffer;
void (P4GL_APIENTRY *p4gl_glFrontFace)(GLenum) = native_FrontFace;
void (P4GL_APIENTRY *p4gl_glColorMask)(GLboolean, GLboolean, GLboolean, GLboolean) = stub_ColorMask;
void (P4GL_APIENTRY *p4gl_glBlendEquation)(GLenum) = native_BlendEquation;
void (P4GL_APIENTRY *p4gl_glBlendFuncSeparate)(GLenum, GLenum, GLenum, GLenum) = stub_BlendFuncSeparate;
void (P4GL_APIENTRY *p4gl_glBlendColor)(GLfloat, GLfloat, GLfloat, GLfloat) = stub_BlendColor;
void (P4GL_APIENTRY *p4gl_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat) = stub_Uniform3f;
void (P4GL_APIENTRY *p4gl_glUniform3fv)(GLint, GLsizei, const GLfloat *) = stub_Uniform3fv;
void (P4GL_APIENTRY *p4gl_glUniform4f)(GLint, GLfloat, GLfloat, GLfloat, GLfloat) = stub_Uniform4f;
void (P4GL_APIENTRY *p4gl_glUniform4fv)(GLint, GLsizei, const GLfloat *) = stub_Uniform4fv;
void (P4GL_APIENTRY *p4gl_glProgramParameteri)(GLuint, GLenum, GLint) = stub_ProgramParameteri;
void (P4GL_APIENTRY *p4gl_glGetProgramBinary)(GLuint, GLsizei, GLsizei *, GLenum *, void *) = stub_GetProgramBinary;
void (P4GL_APIENTRY *p4gl_glProgramBinary)(GLuint, GLenum, const void *, GLsizei) = stub_ProgramBinary;
void (P4GL_APIENTRY *p4gl_glUniformMatrix3fv)(GLint, GLsizei, GLboolean, const GLfloat *) = stub_UniformMatrix;
void (P4GL_APIENTRY *p4gl_glUniformMatrix4fv)(GLint, GLsizei, GLboolean, const GLfloat *) = stub_UniformMatrix;
void (P4GL_APIENTRY *p4gl_glGenFramebuffers)(GLsizei, GLuint *) = stub_GenIds;
void (P4GL_APIENTRY *p4gl_glBindFramebuffer)(GLenum, GLuint) = stub_Bind2;
void (P4GL_APIENTRY *p4gl_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint) = stub_FramebufferTexture2D;
GLenum (P4GL_APIENTRY *p4gl_glCheckFramebufferStatus)(GLenum) = stub_CheckFramebufferStatus;
void (P4GL_APIENTRY *p4gl_glReadPixels)(GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, void *) = stub_ReadPixels;
void (P4GL_APIENTRY *p4gl_glGenRenderbuffers)(GLsizei, GLuint *) = stub_GenIds;
void (P4GL_APIENTRY *p4gl_glDeleteFramebuffers)(GLsizei, const GLuint *) = stub_DeleteIds;
void (P4GL_APIENTRY *p4gl_glDeleteRenderbuffers)(GLsizei, const GLuint *) = stub_DeleteIds;
void (P4GL_APIENTRY *p4gl_glBindRenderbuffer)(GLenum, GLuint) = stub_Bind2;
void (P4GL_APIENTRY *p4gl_glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei) = stub_RenderbufferStorage;
void (P4GL_APIENTRY *p4gl_glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint) = stub_FramebufferRenderbuffer;

int p4gl_gl_is_es(void) { return 1; }
int p4gl_gl_border_native(void) { return 1; }
GLuint p4gl_gl_compile_shader(GLenum stage, const char *body, const char *what)
{
    (void)stage; (void)body; (void)what;
    return s_next_id++;
}
uint64_t p4gl_gl_hitch_begin(void) { return 0; }
void p4gl_gl_hitch_api(const char *kind, uint64_t start, GLuint object, int width, int height)
{
    (void)kind; (void)start; (void)object; (void)width; (void)height;
}
int p4gl_gl_load(void) { return 0; }
const char *p4gl_gate_limit(const char *envName) { (void)envName; return NULL; }
void p4gl_gl_set_draw(int on) { s_draw_enabled = on; }
void p4gl_gl_suppress_draw(int suppressed) { s_suppressed = suppressed; }
int p4gl_gl_draw_enabled(void) { return s_draw_enabled && !s_suppressed && !s_offscreen_target; }
int p4gl_gl_prepare_draw(void) { return s_draw_enabled && !s_suppressed && !s_offscreen_target; }
void p4gl_gl_stats_report(unsigned frames, double swapMs, double presentMs)
{
    (void)frames; (void)swapMs; (void)presentMs;
}
unsigned p4gl_gl_caps(void) { return 0; }
GLuint p4gl_gl_build_program(const char *v, const char *f, const char *what)
{
    (void)v; (void)f; (void)what;
    return s_next_id++;
}
GLuint p4gl_gl_build_program_defs(const char *v, const char *f, const char *what, const char *const *p, int n)
{
    (void)v; (void)f; (void)what; (void)p; (void)n;
    return s_next_id++;
}
void p4gl_gl_uniform_locations(GLuint prog, int n, const char *const *names, GLint *out)
{
    (void)prog; (void)names;
    for (int i = 0; i < n; i++) out[i] = i;
}
int p4gl_gl_opt_in(const char *name) { (void)name; return 0; }
int p4gl_gl_feature(const char *name)
{
    const char *v = getenv(name);
    /* These shared CPU optimizations do not depend on unimplemented GL APIs. */
    if (!strcmp(name, "P4PC_SKIN_FAST") || !strcmp(name, "P4PC_PASSCULL"))
        return !v || v[0] != '0';
    return 0;
}
int p4gl_gl_pass_begin(void) { return 0; }
void p4gl_gl_pass_end(void) {}
void p4gl_gl_context_reset(void) {}
int p4gl_gl_round_bias(void) { return 0; }
void p4gl_gl_clear_black(void) {}
int p4gl_gl_window_srgb(void) { return 0; }
int p4gl_gl_present_decoded(unsigned tex, int fw, int fh, int dx, int dy, int dw, int dh, int lin)
{
    (void)tex; (void)fw; (void)fh; (void)dx; (void)dy; (void)dw; (void)dh; (void)lin;
    return 0;
}

/* ---- Context / Present ---- */
int p4gl_context_open(void)
{
    if (!s_ctx_open) {
        extern int32_t func_00401b80(void);
        if (citro3d_p4_init() != 0) return -1;
        p4gl_frame_rasters_open();
        if (!func_00401b80()) {
            fprintf(stderr, "[P4PyriteCTR] could not initialize the display raster\n");
            citro3d_p4_shutdown();
            return -1;
        }
        s_ctx_open = 1;
    }
    return 0;
}

void p4gl_context_open_device(void)
{
    if (p4gl_context_open() != 0) {
        fprintf(stderr, "[P4PyriteCTR] renderer startup failed\n");
        exit(EXIT_FAILURE);
    }
}

void p4gl_context_close(void)
{
    if (s_ctx_open) {
        citro3d_p4_shutdown();
        s_ctx_open = 0;
    }
}

int p4gl_context_is_current(void) { return s_ctx_open; }
int p4gl_device_ready(void) { return s_ctx_open; }

void p4gl_context_present(void)
{
    extern int p4pc_movie_is_active(void);
    extern void p4_3ds_bottom_set_movie(int active, int rendered);
    p4_3ds_bottom_set_movie(p4pc_movie_is_active(), citro3d_p4_bottom_drawn());
    s_frames++;
    citro3d_p4_present();
}

void p4gl_context_capture_next(const char *path) { (void)path; }
int p4gl_context_capture_written(void) { return 0; }
double p4gl_context_capture_mad(void) { return 0.0; }
double p4gl_context_capture_nonblack(void) { return 0.0; }
void p4gl_context_draw_between(unsigned delay, unsigned count) { (void)delay; (void)count; }
void p4gl_dynres_thermal(unsigned status) { (void)status; }

void p4snd_virtual_tick(void) {}
void p4snd_set_frame_driven(int on) { (void)on; }

int p4gl_context_menu_bounds(float out[4])
{
    if (out) { out[0] = 0.0f; out[1] = 0.0f; out[2] = 1.0f; out[3] = 1.0f; }
    return 1;
}
int p4save_import_dialog_result(void) { return 0; }
