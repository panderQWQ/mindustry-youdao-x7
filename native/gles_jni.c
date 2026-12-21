#include <jni.h>
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static unsigned int g_fbo = 0, g_fboTex = 0, g_fboDepth = 0;
static int g_fboW = 0, g_fboH = 0;
static void *g_mali = NULL;

/* Android GLES20 语义：Buffer 重载要加上 position() 的偏移 */
static void *bufptr(JNIEnv *env, jobject buf, int elem) {
    if (!buf) return NULL;
    void *base = (*env)->GetDirectBufferAddress(env, buf);
    if (!base) return NULL;
    jclass c = (*env)->GetObjectClass(env, buf);
    jmethodID mid = (*env)->GetMethodID(env, c, "position", "()I");
    jint pos = mid ? (*env)->CallIntMethod(env, buf, mid) : 0;
    /* position 的单位取决于 Buffer 子类：Float/Int=4 字节，Short=2，Byte=1 */
    int unit = elem;
    jclass bc = (*env)->FindClass(env, "java/nio/ByteBuffer");
    jclass sc = (*env)->FindClass(env, "java/nio/ShortBuffer");
    if (bc && (*env)->IsInstanceOf(env, buf, bc)) unit = 1;
    else if (sc && (*env)->IsInstanceOf(env, buf, sc)) unit = 2;
    return (char*)base + (long)pos * (long)unit;
}

static void *gles_proc(const char *name){
    void *p = dlsym(RTLD_DEFAULT, name);
    if (p) return p;
    if (!g_mali) g_mali = dlopen("libmali.so.1", RTLD_NOW | RTLD_GLOBAL);
    return g_mali ? dlsym(g_mali, name) : NULL;
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_nativeInit(JNIEnv *env, jclass cls);
JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_nativeReadPixels(JNIEnv *env, jclass cls, jlong addr, jint w, jint h);
JNIEXPORT void JNICALL Java_android_opengl_GLES20_glActiveTexture(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glActiveTexture");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glAttachShader(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glAttachShader");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBindAttribLocation(JNIEnv *env, jclass cls, jint p0, jint p1, jstring p2) {
    typedef void (*GLFN)(int p0, int p1, const char* p2);
    GLFN fn = (GLFN)gles_proc("glBindAttribLocation");
    const char *s2 = p2 ? (*env)->GetStringUTFChars(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, s2);
    if (p2 && s2) (*env)->ReleaseStringUTFChars(env, p2, s2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBindBuffer(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBindBuffer");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBindFramebuffer(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBindFramebuffer");
    if (p1 == 0) p1 = (jint)g_fbo;   /* surfaceless EGL 没有 0 号默认帧缓冲，用自建 FBO */
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBindRenderbuffer(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBindRenderbuffer");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBindTexture(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBindTexture");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBlendColor(JNIEnv *env, jclass cls, jfloat p0, jfloat p1, jfloat p2, jfloat p3) {
    typedef void (*GLFN)(float p0, float p1, float p2, float p3);
    GLFN fn = (GLFN)gles_proc("glBlendColor");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBlendEquation(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glBlendEquation");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBlendEquationSeparate(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBlendEquationSeparate");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBlendFunc(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glBlendFunc");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBlendFuncSeparate(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glBlendFuncSeparate");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBufferData(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, void* p2, int p3);
    GLFN fn = (GLFN)gles_proc("glBufferData");
    void *b2 = p2 ? (*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glBufferSubData(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, void* p3);
    GLFN fn = (GLFN)gles_proc("glBufferSubData");
    void *b3 = p3 ? (*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, p2, b3);
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glCheckFramebufferStatus(JNIEnv *env, jclass cls, jint p0) {
    typedef int (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glCheckFramebufferStatus");
    jint _r = fn ? (jint)fn(p0) : 0;
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glClear(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glClear");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glClearColor(JNIEnv *env, jclass cls, jfloat p0, jfloat p1, jfloat p2, jfloat p3) {
    typedef void (*GLFN)(float p0, float p1, float p2, float p3);
    GLFN fn = (GLFN)gles_proc("glClearColor");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glClearDepthf(JNIEnv *env, jclass cls, jfloat p0) {
    typedef void (*GLFN)(float p0);
    GLFN fn = (GLFN)gles_proc("glClearDepthf");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glClearStencil(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glClearStencil");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glColorMask(JNIEnv *env, jclass cls, jboolean p0, jboolean p1, jboolean p2, jboolean p3) {
    typedef void (*GLFN)(unsigned char p0, unsigned char p1, unsigned char p2, unsigned char p3);
    GLFN fn = (GLFN)gles_proc("glColorMask");
    if (fn) fn((unsigned char)p0, (unsigned char)p1, (unsigned char)p2, (unsigned char)p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCompileShader(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glCompileShader");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCompressedTexImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jobject p7) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, void* p7);
    GLFN fn = (GLFN)gles_proc("glCompressedTexImage2D");
    void *b7 = p7 ? (*env)->GetDirectBufferAddress(env, p7) : NULL;
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, b7);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCompressedTexSubImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jint p7, jobject p8) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, void* p8);
    GLFN fn = (GLFN)gles_proc("glCompressedTexSubImage2D");
    void *b8 = p8 ? (*env)->GetDirectBufferAddress(env, p8) : NULL;
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, p7, b8);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCopyTexImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jint p7) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7);
    GLFN fn = (GLFN)gles_proc("glCopyTexImage2D");
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, p7);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCopyTexSubImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jint p7) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7);
    GLFN fn = (GLFN)gles_proc("glCopyTexSubImage2D");
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, p7);
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glCreateProgram(JNIEnv *env, jclass cls) {
    typedef int (*GLFN)(void);
    GLFN fn = (GLFN)gles_proc("glCreateProgram");
    jint _r = fn ? (jint)fn() : 0;
    return _r;
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glCreateShader(JNIEnv *env, jclass cls, jint p0) {
    typedef int (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glCreateShader");
    jint _r = fn ? (jint)fn(p0) : 0;
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glCullFace(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glCullFace");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteBuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glDeleteBuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteFramebuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glDeleteFramebuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteProgram(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glDeleteProgram");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteRenderbuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glDeleteRenderbuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteShader(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glDeleteShader");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDeleteTextures(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glDeleteTextures");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDepthFunc(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glDepthFunc");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDepthMask(JNIEnv *env, jclass cls, jboolean p0) {
    typedef void (*GLFN)(unsigned char p0);
    GLFN fn = (GLFN)gles_proc("glDepthMask");
    if (fn) fn((unsigned char)p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDepthRangef(JNIEnv *env, jclass cls, jfloat p0, jfloat p1) {
    typedef void (*GLFN)(float p0, float p1);
    GLFN fn = (GLFN)gles_proc("glDepthRangef");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDetachShader(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glDetachShader");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDisable(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glDisable");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDisableVertexAttribArray(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glDisableVertexAttribArray");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDrawArrays(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2) {
    typedef void (*GLFN)(int p0, int p1, int p2);
    GLFN fn = (GLFN)gles_proc("glDrawArrays");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDrawElements__IIILjava_nio_Buffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, void* p3);
    GLFN fn = (GLFN)gles_proc("glDrawElements");
    void *b3 = bufptr(env, p3, 2);
    if (fn) fn(p0, p1, p2, b3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glDrawElements__IIII(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, void*);
    GLFN fn = (GLFN)gles_proc("glDrawElements");
    if (fn) ((void(*)(int, int, int, void*))fn)(p0, p1, p2, (void*)(intptr_t)p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glEnable(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glEnable");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glEnableVertexAttribArray(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glEnableVertexAttribArray");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glFinish(JNIEnv *env, jclass cls) {
    typedef void (*GLFN)(void);
    GLFN fn = (GLFN)gles_proc("glFinish");
    if (fn) fn();
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glFlush(JNIEnv *env, jclass cls) {
    typedef void (*GLFN)(void);
    GLFN fn = (GLFN)gles_proc("glFlush");
    if (fn) fn();
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glFramebufferRenderbuffer(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glFramebufferRenderbuffer");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glFramebufferTexture2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4);
    GLFN fn = (GLFN)gles_proc("glFramebufferTexture2D");
    if (fn) fn(p0, p1, p2, p3, p4);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glFrontFace(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glFrontFace");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGenBuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glGenBuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGenerateMipmap(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glGenerateMipmap");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGenFramebuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glGenFramebuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGenRenderbuffers(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glGenRenderbuffers");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGenTextures(JNIEnv *env, jclass cls, jint p0, jintArray p1, jint p2) {
    typedef void (*GLFN)(int p0, int* p1, int p2);
    GLFN fn = (GLFN)gles_proc("glGenTextures");
    int *a1 = p1 ? (int*)(*env)->GetIntArrayElements(env, p1, NULL) : NULL;
    if (fn) fn(p0, (a1 ? &a1[p2] : NULL), p2);
    if (p1 && a1) (*env)->ReleaseIntArrayElements(env, p1, (jint*)a1, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetActiveAttrib(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jintArray p3, jint p4, jintArray p5, jint p6, jintArray p7, jint p8, jbyteArray p9, jint p10) {
    typedef void (*GLFN)(int, int, int, int*, int*, int*, char*);
    GLFN fn = (GLFN)gles_proc("glGetActiveAttrib");
    int *a3 = p3 ? (int*)(*env)->GetIntArrayElements(env, p3, NULL) : NULL;
    int *a5 = p5 ? (int*)(*env)->GetIntArrayElements(env, p5, NULL) : NULL;
    int *a7 = p7 ? (int*)(*env)->GetIntArrayElements(env, p7, NULL) : NULL;
    char *y9 = p9 ? (char*)(*env)->GetByteArrayElements(env, p9, NULL) : NULL;
    if (fn) fn(p0, p1, p2, (a3 ? &a3[p4] : NULL), (a5 ? &a5[p6] : NULL), (a7 ? &a7[p8] : NULL), (y9 ? &y9[p10] : NULL));
    if (p3 && a3) (*env)->ReleaseIntArrayElements(env, p3, (jint*)a3, 0);
    if (p5 && a5) (*env)->ReleaseIntArrayElements(env, p5, (jint*)a5, 0);
    if (p7 && a7) (*env)->ReleaseIntArrayElements(env, p7, (jint*)a7, 0);
    if (p9 && y9) (*env)->ReleaseByteArrayElements(env, p9, (jbyte*)y9, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetActiveUniform(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jintArray p3, jint p4, jintArray p5, jint p6, jintArray p7, jint p8, jbyteArray p9, jint p10) {
    typedef void (*GLFN)(int, int, int, int*, int*, int*, char*);
    GLFN fn = (GLFN)gles_proc("glGetActiveUniform");
    int *a3 = p3 ? (int*)(*env)->GetIntArrayElements(env, p3, NULL) : NULL;
    int *a5 = p5 ? (int*)(*env)->GetIntArrayElements(env, p5, NULL) : NULL;
    int *a7 = p7 ? (int*)(*env)->GetIntArrayElements(env, p7, NULL) : NULL;
    char *y9 = p9 ? (char*)(*env)->GetByteArrayElements(env, p9, NULL) : NULL;
    if (fn) fn(p0, p1, p2, (a3 ? &a3[p4] : NULL), (a5 ? &a5[p6] : NULL), (a7 ? &a7[p8] : NULL), (y9 ? &y9[p10] : NULL));
    if (p3 && a3) (*env)->ReleaseIntArrayElements(env, p3, (jint*)a3, 0);
    if (p5 && a5) (*env)->ReleaseIntArrayElements(env, p5, (jint*)a5, 0);
    if (p7 && a7) (*env)->ReleaseIntArrayElements(env, p7, (jint*)a7, 0);
    if (p9 && y9) (*env)->ReleaseByteArrayElements(env, p9, (jbyte*)y9, 0);
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glGetAttribLocation(JNIEnv *env, jclass cls, jint p0, jstring p1) {
    typedef int (*GLFN)(int p0, const char* p1);
    GLFN fn = (GLFN)gles_proc("glGetAttribLocation");
    const char *s1 = p1 ? (*env)->GetStringUTFChars(env, p1, NULL) : NULL;
    jint _r = fn ? (jint)fn(p0, s1) : 0;
    if (p1 && s1) (*env)->ReleaseStringUTFChars(env, p1, s1);
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetBooleanv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, int* p1);
    GLFN fn = (GLFN)gles_proc("glGetBooleanv");
    int *b1 = p1 ? (int*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetBufferParameteriv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetBufferParameteriv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glGetError(JNIEnv *env, jclass cls) {
    typedef int (*GLFN)(void);
    GLFN fn = (GLFN)gles_proc("glGetError");
    jint _r = fn ? (jint)fn() : 0;
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetFloatv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, float* p1);
    GLFN fn = (GLFN)gles_proc("glGetFloatv");
    float *b1 = p1 ? (float*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetFramebufferAttachmentParameteriv(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int* p3);
    GLFN fn = (GLFN)gles_proc("glGetFramebufferAttachmentParameteriv");
    int *b3 = p3 ? (int*)(*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, p2, b3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetIntegerv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, int* p1);
    GLFN fn = (GLFN)gles_proc("glGetIntegerv");
    int *b1 = p1 ? (int*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetProgramiv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetProgramiv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT jobject JNICALL Java_android_opengl_GLES20_glGetProgramInfoLog(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int, int, int*, char*);
    GLFN fn = (GLFN)gles_proc("glGetProgramInfoLog");
    char _buf[8192]; _buf[0]=0; int _len=0;
    typedef void (*GLIL)(int,int,int*,char*);
    if (fn) ((GLIL)fn)(p0, (int)sizeof(_buf), &_len, _buf);
    jstring _r = (*env)->NewStringUTF(env, _buf);
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetRenderbufferParameteriv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetRenderbufferParameteriv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetShaderiv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetShaderiv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT jobject JNICALL Java_android_opengl_GLES20_glGetShaderInfoLog(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int, int, int*, char*);
    GLFN fn = (GLFN)gles_proc("glGetShaderInfoLog");
    char _buf[8192]; _buf[0]=0; int _len=0;
    typedef void (*GLIL)(int,int,int*,char*);
    if (fn) ((GLIL)fn)(p0, (int)sizeof(_buf), &_len, _buf);
    jstring _r = (*env)->NewStringUTF(env, _buf);
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetShaderPrecisionFormat(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, int* p2, int* p3);
    GLFN fn = (GLFN)gles_proc("glGetShaderPrecisionFormat");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    int *b3 = p3 ? (int*)(*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, b2, b3);
}

JNIEXPORT jobject JNICALL Java_android_opengl_GLES20_glGetString(JNIEnv *env, jclass cls, jint p0) {
    typedef const char* (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glGetString");
    const char *r = fn ? fn(p0) : NULL;
    jstring _r = r ? (*env)->NewStringUTF(env, r) : NULL;
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetTexParameterfv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glGetTexParameterfv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetTexParameteriv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetTexParameteriv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetUniformfv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glGetUniformfv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetUniformiv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetUniformiv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT jint JNICALL Java_android_opengl_GLES20_glGetUniformLocation(JNIEnv *env, jclass cls, jint p0, jstring p1) {
    typedef int (*GLFN)(int p0, const char* p1);
    GLFN fn = (GLFN)gles_proc("glGetUniformLocation");
    const char *s1 = p1 ? (*env)->GetStringUTFChars(env, p1, NULL) : NULL;
    jint _r = fn ? (jint)fn(p0, s1) : 0;
    if (p1 && s1) (*env)->ReleaseStringUTFChars(env, p1, s1);
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetVertexAttribfv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glGetVertexAttribfv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glGetVertexAttribiv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glGetVertexAttribiv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glHint(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glHint");
    if (fn) fn(p0, p1);
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsBuffer(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsBuffer");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsEnabled(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsEnabled");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsFramebuffer(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsFramebuffer");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsProgram(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsProgram");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsRenderbuffer(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsRenderbuffer");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsShader(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsShader");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_glIsTexture(JNIEnv *env, jclass cls, jint p0) {
    typedef unsigned char (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glIsTexture");
    jboolean _r = fn ? (jboolean)fn(p0) : 0;
    return _r;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glLineWidth(JNIEnv *env, jclass cls, jfloat p0) {
    typedef void (*GLFN)(float p0);
    GLFN fn = (GLFN)gles_proc("glLineWidth");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glLinkProgram(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glLinkProgram");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glPixelStorei(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glPixelStorei");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glPolygonOffset(JNIEnv *env, jclass cls, jfloat p0, jfloat p1) {
    typedef void (*GLFN)(float p0, float p1);
    GLFN fn = (GLFN)gles_proc("glPolygonOffset");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glReadPixels(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jobject p6) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, void* p6);
    GLFN fn = (GLFN)gles_proc("glReadPixels");
    void *b6 = p6 ? (*env)->GetDirectBufferAddress(env, p6) : NULL;
    if (fn) fn(p0, p1, p2, p3, p4, p5, b6);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glReleaseShaderCompiler(JNIEnv *env, jclass cls) {
    typedef void (*GLFN)(void);
    GLFN fn = (GLFN)gles_proc("glReleaseShaderCompiler");
    if (fn) fn();
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glRenderbufferStorage(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glRenderbufferStorage");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glSampleCoverage(JNIEnv *env, jclass cls, jfloat p0, jboolean p1) {
    typedef void (*GLFN)(float p0, unsigned char p1);
    GLFN fn = (GLFN)gles_proc("glSampleCoverage");
    if (fn) fn(p0, (unsigned char)p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glScissor(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glScissor");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glShaderSource(JNIEnv *env, jclass cls, jint p0, jstring p1) {
    typedef void (*GLFN)(int, int, const char* const*, const int*);
    GLFN fn = (GLFN)gles_proc("glShaderSource");
    const char *s1 = p1 ? (*env)->GetStringUTFChars(env, p1, NULL) : NULL;
    const char *_srcs[1] = { s1 };
    int _len = s1 ? (int)strlen(s1) : 0;
    if (fn) fn(p0, 1, _srcs, &_len);
    if (p1 && s1) (*env)->ReleaseStringUTFChars(env, p1, s1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilFunc(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2) {
    typedef void (*GLFN)(int p0, int p1, int p2);
    GLFN fn = (GLFN)gles_proc("glStencilFunc");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilFuncSeparate(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glStencilFuncSeparate");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilMask(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glStencilMask");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilMaskSeparate(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glStencilMaskSeparate");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilOp(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2) {
    typedef void (*GLFN)(int p0, int p1, int p2);
    GLFN fn = (GLFN)gles_proc("glStencilOp");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glStencilOpSeparate(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glStencilOpSeparate");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jint p7, jobject p8) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, void* p8);
    GLFN fn = (GLFN)gles_proc("glTexImage2D");
    void *b8 = p8 ? (*env)->GetDirectBufferAddress(env, p8) : NULL;
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, p7, b8);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexParameterf(JNIEnv *env, jclass cls, jint p0, jint p1, jfloat p2) {
    typedef void (*GLFN)(int p0, int p1, float p2);
    GLFN fn = (GLFN)gles_proc("glTexParameterf");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexParameterfv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glTexParameterfv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexParameteri(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2) {
    typedef void (*GLFN)(int p0, int p1, int p2);
    GLFN fn = (GLFN)gles_proc("glTexParameteri");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexParameteriv(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glTexParameteriv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glTexSubImage2D(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4, jint p5, jint p6, jint p7, jobject p8) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4, int p5, int p6, int p7, void* p8);
    GLFN fn = (GLFN)gles_proc("glTexSubImage2D");
    void *b8 = p8 ? (*env)->GetDirectBufferAddress(env, p8) : NULL;
    if (fn) fn(p0, p1, p2, p3, p4, p5, p6, p7, b8);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1f(JNIEnv *env, jclass cls, jint p0, jfloat p1) {
    typedef void (*GLFN)(int p0, float p1);
    GLFN fn = (GLFN)gles_proc("glUniform1f");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1fv__IILjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform1fv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1fv__II_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jfloatArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform1fv");
    float *a2 = p2 ? (float*)(*env)->GetFloatArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseFloatArrayElements(env, p2, (jfloat*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1i(JNIEnv *env, jclass cls, jint p0, jint p1) {
    typedef void (*GLFN)(int p0, int p1);
    GLFN fn = (GLFN)gles_proc("glUniform1i");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1iv__IILjava_nio_IntBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform1iv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform1iv__II_3II(JNIEnv *env, jclass cls, jint p0, jint p1, jintArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform1iv");
    int *a2 = p2 ? (int*)(*env)->GetIntArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseIntArrayElements(env, p2, (jint*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2) {
    typedef void (*GLFN)(int p0, float p1, float p2);
    GLFN fn = (GLFN)gles_proc("glUniform2f");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2fv__IILjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform2fv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2fv__II_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jfloatArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform2fv");
    float *a2 = p2 ? (float*)(*env)->GetFloatArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseFloatArrayElements(env, p2, (jfloat*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2i(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2) {
    typedef void (*GLFN)(int p0, int p1, int p2);
    GLFN fn = (GLFN)gles_proc("glUniform2i");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2iv__IILjava_nio_IntBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform2iv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform2iv__II_3II(JNIEnv *env, jclass cls, jint p0, jint p1, jintArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform2iv");
    int *a2 = p2 ? (int*)(*env)->GetIntArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseIntArrayElements(env, p2, (jint*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2, jfloat p3) {
    typedef void (*GLFN)(int p0, float p1, float p2, float p3);
    GLFN fn = (GLFN)gles_proc("glUniform3f");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3fv__IILjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform3fv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3fv__II_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jfloatArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform3fv");
    float *a2 = p2 ? (float*)(*env)->GetFloatArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseFloatArrayElements(env, p2, (jfloat*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3i(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glUniform3i");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3iv__IILjava_nio_IntBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform3iv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform3iv__II_3II(JNIEnv *env, jclass cls, jint p0, jint p1, jintArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform3iv");
    int *a2 = p2 ? (int*)(*env)->GetIntArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseIntArrayElements(env, p2, (jint*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2, jfloat p3, jfloat p4) {
    typedef void (*GLFN)(int p0, float p1, float p2, float p3, float p4);
    GLFN fn = (GLFN)gles_proc("glUniform4f");
    if (fn) fn(p0, p1, p2, p3, p4);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4fv__IILjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform4fv");
    float *b2 = p2 ? (float*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4fv__II_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jfloatArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, float* p2);
    GLFN fn = (GLFN)gles_proc("glUniform4fv");
    float *a2 = p2 ? (float*)(*env)->GetFloatArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseFloatArrayElements(env, p2, (jfloat*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4i(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3, jint p4) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3, int p4);
    GLFN fn = (GLFN)gles_proc("glUniform4i");
    if (fn) fn(p0, p1, p2, p3, p4);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4iv__IILjava_nio_IntBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jobject p2) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform4iv");
    int *b2 = p2 ? (int*)(*env)->GetDirectBufferAddress(env, p2) : NULL;
    if (fn) fn(p0, p1, b2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniform4iv__II_3II(JNIEnv *env, jclass cls, jint p0, jint p1, jintArray p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int* p2);
    GLFN fn = (GLFN)gles_proc("glUniform4iv");
    int *a2 = p2 ? (int*)(*env)->GetIntArrayElements(env, p2, NULL) : NULL;
    if (fn) fn(p0, p1, (a2 ? &a2[p3] : NULL));
    if (p2 && a2) (*env)->ReleaseIntArrayElements(env, p2, (jint*)a2, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix2fv__IIZLjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix2fv");
    float *b3 = p3 ? (float*)(*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, b3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix2fv__IIZ_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jfloatArray p3, jint p4) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix2fv");
    float *a3 = p3 ? (float*)(*env)->GetFloatArrayElements(env, p3, NULL) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, (a3 ? &a3[p4] : NULL));
    if (p3 && a3) (*env)->ReleaseFloatArrayElements(env, p3, (jfloat*)a3, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix3fv__IIZLjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix3fv");
    float *b3 = p3 ? (float*)(*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, b3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix3fv__IIZ_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jfloatArray p3, jint p4) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix3fv");
    float *a3 = p3 ? (float*)(*env)->GetFloatArrayElements(env, p3, NULL) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, (a3 ? &a3[p4] : NULL));
    if (p3 && a3) (*env)->ReleaseFloatArrayElements(env, p3, (jfloat*)a3, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix4fv__IIZLjava_nio_FloatBuffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jobject p3) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix4fv");
    float *b3 = p3 ? (float*)(*env)->GetDirectBufferAddress(env, p3) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, b3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUniformMatrix4fv__IIZ_3FI(JNIEnv *env, jclass cls, jint p0, jint p1, jboolean p2, jfloatArray p3, jint p4) {
    typedef void (*GLFN)(int p0, int p1, unsigned char p2, float* p3);
    GLFN fn = (GLFN)gles_proc("glUniformMatrix4fv");
    float *a3 = p3 ? (float*)(*env)->GetFloatArrayElements(env, p3, NULL) : NULL;
    if (fn) fn(p0, p1, (unsigned char)p2, (a3 ? &a3[p4] : NULL));
    if (p3 && a3) (*env)->ReleaseFloatArrayElements(env, p3, (jfloat*)a3, 0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glUseProgram(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glUseProgram");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glValidateProgram(JNIEnv *env, jclass cls, jint p0) {
    typedef void (*GLFN)(int p0);
    GLFN fn = (GLFN)gles_proc("glValidateProgram");
    if (fn) fn(p0);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib1f(JNIEnv *env, jclass cls, jint p0, jfloat p1) {
    typedef void (*GLFN)(int p0, float p1);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib1f");
    if (fn) fn(p0, p1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib1fv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, float* p1);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib1fv");
    float *b1 = p1 ? (float*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib2f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2) {
    typedef void (*GLFN)(int p0, float p1, float p2);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib2f");
    if (fn) fn(p0, p1, p2);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib2fv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, float* p1);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib2fv");
    float *b1 = p1 ? (float*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib3f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2, jfloat p3) {
    typedef void (*GLFN)(int p0, float p1, float p2, float p3);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib3f");
    if (fn) fn(p0, p1, p2, p3);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib3fv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, float* p1);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib3fv");
    float *b1 = p1 ? (float*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib4f(JNIEnv *env, jclass cls, jint p0, jfloat p1, jfloat p2, jfloat p3, jfloat p4) {
    typedef void (*GLFN)(int p0, float p1, float p2, float p3, float p4);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib4f");
    if (fn) fn(p0, p1, p2, p3, p4);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttrib4fv(JNIEnv *env, jclass cls, jint p0, jobject p1) {
    typedef void (*GLFN)(int p0, float* p1);
    GLFN fn = (GLFN)gles_proc("glVertexAttrib4fv");
    float *b1 = p1 ? (float*)(*env)->GetDirectBufferAddress(env, p1) : NULL;
    if (fn) fn(p0, b1);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttribPointer__IIIZILjava_nio_Buffer_2(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jboolean p3, jint p4, jobject p5) {
    typedef void (*GLFN)(int p0, int p1, int p2, unsigned char p3, int p4, void* p5);
    GLFN fn = (GLFN)gles_proc("glVertexAttribPointer");
    void *b5 = bufptr(env, p5, 4);
    if (fn) fn(p0, p1, p2, (unsigned char)p3, p4, b5);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glVertexAttribPointer__IIIZII(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jboolean p3, jint p4, jint p5) {
    typedef void (*GLFN)(int p0, int p1, int p2, unsigned char p3, int p4, void*);
    GLFN fn = (GLFN)gles_proc("glVertexAttribPointer");
    if (fn) ((void(*)(int, int, int, unsigned char, int, void*))fn)(p0, p1, p2, (unsigned char)p3, p4, (void*)(intptr_t)p5);
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_glViewport(JNIEnv *env, jclass cls, jint p0, jint p1, jint p2, jint p3) {
    typedef void (*GLFN)(int p0, int p1, int p2, int p3);
    GLFN fn = (GLFN)gles_proc("glViewport");
    if (fn) fn(p0, p1, p2, p3);
}


JNIEXPORT jint JNICALL Java_android_opengl_GLES20_nativeInit(JNIEnv *env, jclass cls) {
    static int inited = 0;
    if (inited) return 1;
    if (!g_mali) g_mali = dlopen("libmali.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("/userdisk/openfalcon/current/gpu-runtime/mali/lib/libmali.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("libGLESv2.so", RTLD_NOW | RTLD_GLOBAL);
    void *ed = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!ed) ed = dlopen("/userdisk/openfalcon/current/gpu-runtime/mali/lib/libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!ed || !g_mali) { fprintf(stderr, "[gles] dlopen EGL/mali failed\n"); return 0; }
    void *(*eglGetDisplay)(void*) = (void*(*)(void*))dlsym(ed, "eglGetDisplay");
    unsigned (*eglInitialize)(void*,int*,int*) = (unsigned(*)(void*,int*,int*))dlsym(ed, "eglInitialize");
    unsigned (*eglChooseConfig)(void*,const int*,void**,int,int*) = (unsigned(*)(void*,const int*,void**,int,int*))dlsym(ed, "eglChooseConfig");
    void *(*eglCreateContext)(void*,void*,void*,const int*) = (void*(*)(void*,void*,void*,const int*))dlsym(ed, "eglCreateContext");
    unsigned (*eglMakeCurrent)(void*,void*,void*,void*) = (unsigned(*)(void*,void*,void*,void*))dlsym(ed, "eglMakeCurrent");
    void *(*eglBindAPI)(unsigned) = (void*(*)(unsigned))dlsym(ed, "eglBindAPI");
    if (eglBindAPI) eglBindAPI(0x30A0u);
    void *dpy = eglGetDisplay(NULL); int ma, mi;
    if (!dpy || eglInitialize(dpy, &ma, &mi) != 1u) { fprintf(stderr, "[gles] eglInit failed\n"); return 0; }
    int attr[] = {0x3040, 0x0004, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8, 0x3038};
    void *cfg = NULL; int nc = 0;
    eglChooseConfig(dpy, attr, &cfg, 1, &nc);
    if (!cfg) { fprintf(stderr, "[gles] no ES3 config\n"); return 0; }
    int cattr[] = {0x3098, 3, 0x3038};
    void *ctx = eglCreateContext(dpy, cfg, NULL, cattr);
    if (!ctx || eglMakeCurrent(dpy, NULL, NULL, ctx) != 1u) { fprintf(stderr, "[gles] ctx/makecurrent failed\n"); return 0; }
    inited = 1;
    fprintf(stderr, "[gles] ES3 surfaceless context ready\n");
    return 1;
}

JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_nativeReadPixels(JNIEnv *env, jclass cls, jlong addr, jint w, jint h) {
    if (!addr) return 0;
    typedef void (*GLRP)(int,int,int,int,unsigned int,unsigned int,void*);
    GLRP fn = (GLRP)gles_proc("glReadPixels");
    if (!fn) return 0;
    fn(0, 0, w, h, 0x1908u, 0x1401u, (void*)(intptr_t)addr);
    unsigned char *p = (unsigned char*)(intptr_t)addr;
    for (int i = 0; i < w*h; ++i) { unsigned char t = p[i*4]; p[i*4] = p[i*4+2]; p[i*4+2] = t; }
    /* GL 的 readPixels 第 0 行是屏幕底部；SHM 第 0 行是屏幕顶部 → 逐行翻转 */
    {
        unsigned char *row = (unsigned char*)malloc((size_t)w * 4);
        if (row) {
            for (int y = 0; y < h / 2; ++y) {
                unsigned char *a = p + (size_t)y * w * 4;
                unsigned char *b = p + (size_t)(h - 1 - y) * w * 4;
                memcpy(row, a, (size_t)w * 4);
                memcpy(a, b, (size_t)w * 4);
                memcpy(b, row, (size_t)w * 4);
            }
            free(row);
        }
    }
    return 1;
}


typedef void (*PFN_genfb)(int, unsigned int*);
typedef void (*PFN_bindfb)(unsigned int, unsigned int);
typedef void (*PFN_delfb)(int, const unsigned int*);
typedef void (*PFN_gentex)(int, unsigned int*);
typedef void (*PFN_deltex)(int, const unsigned int*);
typedef void (*PFN_bindtex)(unsigned int, unsigned int);
typedef void (*PFN_texparam)(unsigned int, unsigned int, int);
typedef void (*PFN_teximage2d)(unsigned int, int, int, int, int, int, unsigned int, unsigned int, const void*);
typedef void (*PFN_fbtex2d)(unsigned int, unsigned int, unsigned int, unsigned int, int);
typedef void (*PFN_genrb)(int, unsigned int*);
typedef void (*PFN_bindrb)(unsigned int, unsigned int);
typedef void (*PFN_rbstore)(unsigned int, unsigned int, int, int);
typedef void (*PFN_fbrb)(unsigned int, unsigned int, unsigned int, unsigned int);
typedef unsigned int (*PFN_checkfb)(unsigned int);
typedef void (*PFN_delrb)(int, const unsigned int*);


JNIEXPORT jint JNICALL Java_android_opengl_GLES20_nativeCreateFbo(JNIEnv *env, jclass cls, jint w, jint h) {
    if (g_fbo != 0 && g_fboW == w && g_fboH == h) return (jint)g_fbo;
    if (g_fbo != 0) {
        ((PFN_delfb)gles_proc("glDeleteFramebuffers"))(1, &g_fbo);
        ((PFN_deltex)gles_proc("glDeleteTextures"))(1, &g_fboTex);
        ((PFN_delrb)gles_proc("glDeleteRenderbuffers"))(1, &g_fboDepth);
        g_fbo = 0;
    }
    ((PFN_genfb)gles_proc("glGenFramebuffers"))(1, &g_fbo);
    ((PFN_bindfb)gles_proc("glBindFramebuffer"))(0x8D40, g_fbo);
    ((PFN_gentex)gles_proc("glGenTextures"))(1, &g_fboTex);
    ((PFN_bindtex)gles_proc("glBindTexture"))(0x0DE1, g_fboTex);
    ((PFN_texparam)gles_proc("glTexParameteri"))(0x0DE1, 0x2801, 0x2601);
    ((PFN_texparam)gles_proc("glTexParameteri"))(0x0DE1, 0x2800, 0x2601);
    ((PFN_teximage2d)gles_proc("glTexImage2D"))(0x0DE1, 0, 0x1908, w, h, 0, 0x1908, 0x1401, NULL);
    ((PFN_fbtex2d)gles_proc("glFramebufferTexture2D"))(0x8D40, 0x8CE0, 0x0DE1, g_fboTex, 0);
    ((PFN_genrb)gles_proc("glGenRenderbuffers"))(1, &g_fboDepth);
    ((PFN_bindrb)gles_proc("glBindRenderbuffer"))(0x8D41, g_fboDepth);
    ((PFN_rbstore)gles_proc("glRenderbufferStorage"))(0x8D41, 0x88F0, w, h);
    ((PFN_fbrb)gles_proc("glFramebufferRenderbuffer"))(0x8D40, 0x821A, 0x8D41, g_fboDepth);
    unsigned int st = ((PFN_checkfb)gles_proc("glCheckFramebufferStatus"))(0x8D40);
    if (st != 0x8CD5) fprintf(stderr, "[gles] FBO incomplete: %x\n", st);
    g_fboW = w; g_fboH = h;
    ((PFN_bindfb)gles_proc("glBindFramebuffer"))(0x8D40, g_fbo);
    fprintf(stderr, "[gles] FBO %dx%d id=%u status=%x\n", w, h, g_fbo, st);
    return (jint)g_fbo;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_nativeBindFbo(JNIEnv *env, jclass cls) {
    if (g_fbo) ((PFN_bindfb)gles_proc("glBindFramebuffer"))(0x8D40, g_fbo);
}

