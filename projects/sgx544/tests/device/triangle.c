// SPDX-License-Identifier: MIT
// Standalone EGL/GLES2 reference probe. Uses the installed SGX544 driver.
#include <EGL/egl.h>
#include <GLES2/gl2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s failed, EGL=%x GL=%x\n", \
    #x, eglGetError(), glGetError()); exit(2); } } while (0)

static GLuint compile(GLenum stage, const char *src)
{
    GLuint s = glCreateShader(stage);
    CHECK(s);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024] = {0};
        glGetShaderInfoLog(s, sizeof log, NULL, log);
        fprintf(stderr, "%s\n", log);
        exit(2);
    }
    return s;
}

int main(void)
{
    EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    CHECK(d != EGL_NO_DISPLAY);
    CHECK(eglInitialize(d, NULL, NULL));
    CHECK(eglBindAPI(EGL_OPENGL_ES_API));
    EGLint cfg[] = {EGL_SURFACE_TYPE,EGL_PBUFFER_BIT,EGL_RENDERABLE_TYPE,EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_NONE};
    EGLConfig c;
    EGLint n;
    CHECK(eglChooseConfig(d,cfg,&c,1,&n) && n == 1);
    EGLint size[] = {EGL_WIDTH,64,EGL_HEIGHT,64,EGL_NONE};
    EGLSurface s = eglCreatePbufferSurface(d,c,size);
    CHECK(s != EGL_NO_SURFACE);
    EGLint version[] = {EGL_CONTEXT_CLIENT_VERSION,2,EGL_NONE};
    EGLContext ctx = eglCreateContext(d,c,EGL_NO_CONTEXT,version);
    CHECK(ctx != EGL_NO_CONTEXT);
    CHECK(eglMakeCurrent(d,s,s,ctx));
    const char *renderer = (const char *)glGetString(GL_RENDERER);
    CHECK(renderer);
    printf("Renderer %s\nVersion %s\n",renderer,(const char *)glGetString(GL_VERSION));
    CHECK(strstr(renderer,"SGX 544") || strstr(renderer,"SGX544"));
    GLuint vs=compile(GL_VERTEX_SHADER,"attribute vec2 a;void main(){gl_Position=vec4(a,0.,1.);}");
    GLuint fs=compile(GL_FRAGMENT_SHADER,"precision mediump float;void main(){gl_FragColor=vec4(1.,0.,0.,1.);}");
    GLuint prog=glCreateProgram();
    glAttachShader(prog,vs);
    glAttachShader(prog,fs);
    glBindAttribLocation(prog,0,"a");
    glLinkProgram(prog);
    GLint linked;
    glGetProgramiv(prog,GL_LINK_STATUS,&linked);
    if (!linked) {
        char log[1024]={0};
        glGetProgramInfoLog(prog,sizeof log,NULL,log);
        fprintf(stderr,"%s\n",log);
        return 2;
    }
    glUseProgram(prog);
    glViewport(0,0,64,64);
    glDisable(GL_DITHER);
    const GLfloat xy[]={-.75f,-.75f,.75f,-.75f,0,.75f};
    glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,0,xy);
    glEnableVertexAttribArray(0);
    glClearColor(0,0,1,1);
    glClear(GL_COLOR_BUFFER_BIT);
    glDrawArrays(GL_TRIANGLES,0,3);
    GLubyte pixels[64][64][4];
    glReadPixels(0,0,64,64,GL_RGBA,GL_UNSIGNED_BYTE,pixels);
    CHECK(glGetError()==GL_NO_ERROR);
    unsigned red=0,blue=0;
    for (int y=0;y<64;y++) for (int x=0;x<64;x++) {
        const GLubyte *p=pixels[y][x];
        red+=p[0]==255 && !p[1] && !p[2] && p[3]==255;
        blue+=!p[0] && !p[1] && p[2]==255 && p[3]==255;
    }
    printf("red=%u blue=%u center_R=%u corner_B=%u\n",red,blue,pixels[32][32][0],pixels[1][1][2]);
    int ok=red==1152 && blue==2944 && pixels[32][32][0]==255 && pixels[1][1][2]==255;
    glDeleteProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);
    eglMakeCurrent(d,EGL_NO_SURFACE,EGL_NO_SURFACE,EGL_NO_CONTEXT);
    eglDestroyContext(d,ctx);
    eglDestroySurface(d,s);
    eglTerminate(d);
    puts(ok ? "PASS" : "MISMATCH");
    return ok ? 0 : 1;
}
