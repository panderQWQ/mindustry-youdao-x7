#!/usr/bin/env python3
"""从 AndroidGL20 抽取的签名生成完整 android.opengl.GLES20 shim + JNI 绑定。"""
import json, os

sigs = json.load(open('tools/and20_fixed.json'))
OUT_JAVA = 'shim/android/opengl'
OUT_C = 'native'
os.makedirs(OUT_JAVA, exist_ok=True)
os.makedirs(OUT_C, exist_ok=True)

JNI = {'int':'jint','float':'jfloat','boolean':'jboolean','String':'jstring',
       'Buffer':'jobject','FloatBuffer':'jobject','IntBuffer':'jobject',
       'int[]':'jintArray','float[]':'jfloatArray','byte[]':'jbyteArray'}
JT = {'int':'int','float':'float','boolean':'boolean','String':'String',
      'Buffer':'Buffer','FloatBuffer':'FloatBuffer','IntBuffer':'IntBuffer',
      'int[]':'int[]','float[]':'float[]','byte[]':'byte[]'}
CT = {'int':'int','float':'float','boolean':'unsigned char','String':'const char*',
      'Buffer':'void*','FloatBuffer':'float*','IntBuffer':'int*',
      'int[]':'int*','float[]':'float*','byte[]':'char*'}
CFOR = {'int':'jint','float':'jfloat','boolean':'jboolean','String':'jstring',
        'Buffer':'jobject','FloatBuffer':'jobject','IntBuffer':'jobject',
        'int[]':'jintArray','float[]':'jfloatArray','byte[]':'jbyteArray'}

def jparam(t, i):
    return f'{JT[t]} p{i}'

lines = ['package android.opengl;', '', 'import java.nio.Buffer;', 'import java.nio.FloatBuffer;',
         'import java.nio.IntBuffer;', '', 'public final class GLES20 {',
         '    static {',
         '        String dir = System.getProperty("rwx.libdir", "/tmp");',
         '        System.load(dir + "/libgles_jni.so");',
         '        if (nativeInit() != 1) System.err.println("[gles] nativeInit FAILED");',
         '    }', '',
         '    public static native int nativeInit();',
         '    public static native boolean nativeReadPixels(long addr, int w, int h);',
         '    public static native int nativeCreateFbo(int w, int h);',
         '    public static native void nativeBindFbo();',
         '']
# 常量（给简单直传用）
consts = {
 'GL_VERTEX_SHADER':'35633','GL_FRAGMENT_SHADER':'35632','GL_COMPILE_STATUS':'35713','GL_LINK_STATUS':'35714',
 'GL_TEXTURE_2D':'3553','GL_TEXTURE_MIN_FILTER':'10241','GL_TEXTURE_MAG_FILTER':'10240','GL_LINEAR':'9729','GL_NEAREST':'9728',
 'GL_TEXTURE_WRAP_S':'10242','GL_TEXTURE_WRAP_T':'10243','GL_CLAMP_TO_EDGE':'33071','GL_UNPACK_ALIGNMENT':'3317',
 'GL_RGBA':'6408','GL_UNSIGNED_BYTE':'5121','GL_BLEND':'3042','GL_SRC_ALPHA':'770','GL_ONE_MINUS_SRC_ALPHA':'771',
 'GL_ONE':'1','GL_ZERO':'0','GL_COLOR_BUFFER_BIT':'16384','GL_TRIANGLE_STRIP':'5','GL_TRIANGLES':'4',
 'GL_ARRAY_BUFFER':'34962','GL_STATIC_DRAW':'35044','GL_DYNAMIC_DRAW':'35048','GL_FLOAT':'5126','GL_SCISSOR_TEST':'3089',
 'GL_TEXTURE0':'33984','GL_MAX_TEXTURE_SIZE':'3379','GL_FRAMEBUFFER':'36160','GL_COLOR_ATTACHMENT0':'36064',
 'GL_FRAMEBUFFER_COMPLETE':'36053',
}
for k, v in consts.items():
    lines.append(f'    public static final int {k} = {v};')
lines.append('')

for s in sigs:
    nm, ts, rt = s['name'], s['types'], s['ret']
    params = ', '.join(jparam(t, i) for i, t in enumerate(ts))
    r = 'void' if rt == 'void' else JT[rt]
    lines.append(f'    public static native {r} {nm}({params});')
lines.append('}')
open(f'{OUT_JAVA}/GLES20.java', 'w').write('\n'.join(lines) + '\n')

# ---- JNI C ----
def ctype(t, name):
    return f'{CT[t]} {name}'

c = ['#include <jni.h>', '#include <dlfcn.h>', '#include <stdint.h>', '#include <stdio.h>',
     '#include <string.h>', '#include <stdlib.h>', '',
     'static unsigned int g_fbo = 0, g_fboTex = 0, g_fboDepth = 0;',
     'static int g_fboW = 0, g_fboH = 0;',
     'static void *g_mali = NULL;',
     '',
     '/* Android GLES20 语义：Buffer 重载要加上 position() 的偏移 */',
     'static void *bufptr(JNIEnv *env, jobject buf, int elem) {',
     '    if (!buf) return NULL;',
     '    void *base = (*env)->GetDirectBufferAddress(env, buf);',
     '    if (!base) return NULL;',
     '    jclass c = (*env)->GetObjectClass(env, buf);',
          '    jmethodID mid = (*env)->GetMethodID(env, c, "position", "()I");',
     '    jint pos = mid ? (*env)->CallIntMethod(env, buf, mid) : 0;',
     '    /* position 的单位取决于 Buffer 子类：Float/Int=4 字节，Short=2，Byte=1 */',
     '    int unit = elem;',
     '    jclass bc = (*env)->FindClass(env, "java/nio/ByteBuffer");',
     '    jclass sc = (*env)->FindClass(env, "java/nio/ShortBuffer");',
     '    if (bc && (*env)->IsInstanceOf(env, buf, bc)) unit = 1;',
     '    else if (sc && (*env)->IsInstanceOf(env, buf, sc)) unit = 2;',
     '    return (char*)base + (long)pos * (long)unit;',
     '}',
     '',
     'static void *gles_proc(const char *name){',
     '    void *p = dlsym(RTLD_DEFAULT, name);',
     '    if (p) return p;',
     '    if (!g_mali) g_mali = dlopen("libmali.so.1", RTLD_NOW | RTLD_GLOBAL);',
     '    return g_mali ? dlsym(g_mali, name) : NULL;',
     '}', '']
# nativeInit / nativeReadPixels（沿用 RWX 版）
c.append('JNIEXPORT jint JNICALL Java_android_opengl_GLES20_nativeInit(JNIEnv *env, jclass cls);')
c.append('JNIEXPORT jboolean JNICALL Java_android_opengl_GLES20_nativeReadPixels(JNIEnv *env, jclass cls, jlong addr, jint w, jint h);')


# ---- JNI 名称：重载方法必须用长名（Java_..._name__<sig>）----
from collections import Counter as _C
_namecount = _C(x['name'] for x in sigs)

_JDESC = {'int':'I','float':'F','boolean':'Z','String':'Ljava/lang/String;',
          'Buffer':'Ljava/nio/Buffer;','FloatBuffer':'Ljava/nio/FloatBuffer;','IntBuffer':'Ljava/nio/IntBuffer;',
          'int[]':'[I','float[]':'[F','byte[]':'[B'}

def _mangle(sig):
    out = ''
    for ch in sig:
        if ch == '/': out += '_'
        elif ch == ';': out += '_2'
        elif ch == '[': out += '_3'
        elif ch == '_': out += '_1'
        else: out += ch
    return out

def jni_name(nm, ts):
    if _namecount[nm] <= 1:
        return nm
    sig = ''.join(_JDESC[t] for t in ts)
    return nm + '__' + _mangle(sig)

for s in sigs:
    nm, ts, rt = s['name'], s['types'], s['ret']
    # GL 原型
    if (nm.startswith('glUniform') and ts and ts[-1] == 'int' and any(t.endswith('[]') for t in ts)):
        # Java 侧的数组 offset：真实 GL 只接指针，offset 之后的 int 不入参
        glargs = ', '.join(ctype(t, f'p{i}') for i, t in enumerate(ts[:-1]))
    elif nm == 'glShaderSource':
        glargs = 'int, int, const char* const*, const int*'
    elif nm in ('glGetActiveAttrib','glGetActiveUniform'):
        glargs = 'int, int, int, int*, int*, int*, char*'
    elif nm in ('glGetShaderInfoLog','glGetProgramInfoLog'):
        glargs = 'int, int, int*, char*'
    elif nm in ('glVertexAttribPointer','glDrawElements') and ts and ts[-1] == 'int':
        glargs = ', '.join(ctype(t, f'p{i}') for i, t in enumerate(ts[:-1])) + ', void*' if ts[:-1] else 'void*'
    else:
        glargs = ', '.join(ctype(t, f'p{i}') for i, t in enumerate(ts)) or 'void'
    if nm in ('glGetActiveAttrib','glGetActiveUniform'):
        glret = 'void'
    elif nm in ('glGetShaderInfoLog','glGetProgramInfoLog'):
        glret = 'void'
    elif rt == 'String':
        glret = 'const char*'
    elif rt == 'boolean':
        glret = 'unsigned char'
    elif rt == 'int':
        glret = 'int'
    else:
        glret = 'void'
    jparams = ['JNIEnv *env', 'jclass cls'] + [f'{CFOR[t]} p{i}' for i, t in enumerate(ts)]
    jret = {'void':'void','int':'jint','boolean':'jboolean','String':'jobject'}[rt]
    c.append(f'JNIEXPORT {jret} JNICALL Java_android_opengl_GLES20_{jni_name(nm, ts)}({", ".join(jparams)}) {{')
    c.append(f'    typedef {glret} (*GLFN)({glargs});')
    c.append(f'    GLFN fn = (GLFN)gles_proc("{nm}");')
    for i, t in enumerate(ts):
        if t == 'String':
            c.append(f'    const char *s{i} = p{i} ? (*env)->GetStringUTFChars(env, p{i}, NULL) : NULL;')
        elif t == 'Buffer':
            if nm in ('glVertexAttribPointer','glDrawElements'):
                c.append(f'    void *b{i} = bufptr(env, p{i}, {"4" if nm == "glVertexAttribPointer" else "2"});')
            else:
                c.append(f'    void *b{i} = p{i} ? (*env)->GetDirectBufferAddress(env, p{i}) : NULL;')
        elif t == 'FloatBuffer':
            c.append(f'    float *b{i} = p{i} ? (float*)(*env)->GetDirectBufferAddress(env, p{i}) : NULL;')
        elif t == 'IntBuffer':
            c.append(f'    int *b{i} = p{i} ? (int*)(*env)->GetDirectBufferAddress(env, p{i}) : NULL;')
        elif t == 'int[]':
            c.append(f'    int *a{i} = p{i} ? (int*)(*env)->GetIntArrayElements(env, p{i}, NULL) : NULL;')
        elif t == 'float[]':
            c.append(f'    float *a{i} = p{i} ? (float*)(*env)->GetFloatArrayElements(env, p{i}, NULL) : NULL;')
        elif t == 'byte[]':
            c.append(f'    char *y{i} = p{i} ? (char*)(*env)->GetByteArrayElements(env, p{i}, NULL) : NULL;')
    # 是否有 array + 末尾 offset 模式
    off_of = {}
    for i, t in enumerate(ts):
        if t in ('int[]','float[]','byte[]') and i + 1 < len(ts) and ts[i+1] == 'int':
            off_of[i] = i + 1
    callargs = []
    for i, t in enumerate(ts):
        if t in ('int','float','boolean'):
            callargs.append(f'(unsigned char)p{i}' if t == 'boolean' else f'p{i}')
        elif t == 'String':
            callargs.append(f's{i}')
        elif t in ('Buffer','FloatBuffer','IntBuffer'):
            callargs.append(f'b{i}')
        elif t == 'int[]':
            callargs.append(f'(a{i} ? &a{i}[p{off_of[i]}] : NULL)' if i in off_of else f'a{i}')
        elif t == 'float[]':
            callargs.append(f'(a{i} ? &a{i}[p{off_of[i]}] : NULL)' if i in off_of else f'a{i}')
        elif t == 'byte[]':
            callargs.append(f'(y{i} ? &y{i}[p{off_of[i]}] : NULL)' if i in off_of else f'y{i}')
    call = ', '.join(callargs)
    if nm == 'glShaderSource':
        c.append('    const char *_srcs[1] = { s1 };')
        c.append('    int _len = s1 ? (int)strlen(s1) : 0;')
        c.append('    if (fn) fn(p0, 1, _srcs, &_len);')
    elif nm in ('glGetShaderInfoLog','glGetProgramInfoLog'):
        c.append('    char _buf[8192]; _buf[0]=0; int _len=0;')
        c.append('    typedef void (*GLIL)(int,int,int*,char*);')
        c.append(f'    if (fn) ((GLIL)fn)(p0, (int)sizeof(_buf), &_len, _buf);')
        c.append('    jstring _r = (*env)->NewStringUTF(env, _buf);')
    elif nm == 'glGetString':
        c.append(f'    const char *r = fn ? fn({call}) : NULL;')
        c.append('    jstring _r = r ? (*env)->NewStringUTF(env, r) : NULL;')
    elif rt == 'String' and nm in ('glGetActiveAttrib','glGetActiveUniform'):
        c.append('    jstring _r = NULL;')
        c.append('    if (fn) fn(p0, p1, p2, (a3 ? &a3[p4] : NULL), (a5 ? &a5[p6] : NULL), (a7 ? &a7[p8] : NULL), (y9 ? &y9[p10] : NULL));')
        c.append('    _r = (*env)->NewStringUTF(env, y9 ? y9 : "");')
    elif rt == 'boolean':
        c.append(f'    jboolean _r = fn ? (jboolean)fn({call}) : 0;')
    elif rt == 'int':
        c.append(f'    jint _r = fn ? (jint)fn({call}) : 0;')
    elif nm in ('glVertexAttribPointer','glDrawElements') and ts and ts[-1] == 'int' and nm in ('glVertexAttribPointer','glDrawElements'):
        # 最后一个 int 其实是缓冲偏移量（void*），必须按指针宽度传，否则 32 位写寄存器高 32 位未定义
        c.append('    if (fn) ((void(*)(int, int, int, unsigned char, int, void*))fn)(p0, p1, p2, (unsigned char)p3, p4, (void*)(intptr_t)p5);' if nm == 'glVertexAttribPointer' else '    if (fn) ((void(*)(int, int, int, void*))fn)(p0, p1, p2, (void*)(intptr_t)p3);')
    elif nm.startswith('glUniform') and ts and ts[-1] == 'int' and any(t.endswith('[]') for t in ts):
        a = []
        for i, t in enumerate(ts[:-1]):
            if t == 'boolean': a.append('(unsigned char)p%d' % i)
            elif t == 'float[]': a.append('(a%d ? &a%d[p%d] : NULL)' % (i, i, len(ts)-1))
            elif t == 'int[]': a.append('(a%d ? &a%d[p%d] : NULL)' % (i, i, len(ts)-1))
            elif t == 'float': a.append('p%d' % i)
            else: a.append('p%d' % i)
        c.append('    if (fn) fn(' + ', '.join(a) + ');')
    elif nm == 'glBindFramebuffer':
        c.append('    if (p1 == 0) p1 = (jint)g_fbo;   /* surfaceless EGL 没有 0 号默认帧缓冲，用自建 FBO */')
        c.append('    if (fn) fn(p0, p1);')
    elif nm == 'glShaderSource':
        pass
    elif nm in ('glGetActiveAttrib','glGetActiveUniform'):
        c.append('    if (fn) fn(p0, p1, p2, (a3 ? &a3[p4] : NULL), (a5 ? &a5[p6] : NULL), (a7 ? &a7[p8] : NULL), (y9 ? &y9[p10] : NULL));')
    else:
        c.append(f'    if (fn) fn({call});')
    for i, t in enumerate(ts):
        if t == 'String':
            c.append(f'    if (p{i} && s{i}) (*env)->ReleaseStringUTFChars(env, p{i}, s{i});')
        elif t == 'int[]':
            c.append(f'    if (p{i} && a{i}) (*env)->ReleaseIntArrayElements(env, p{i}, (jint*)a{i}, 0);')
        elif t == 'float[]':
            c.append(f'    if (p{i} && a{i}) (*env)->ReleaseFloatArrayElements(env, p{i}, (jfloat*)a{i}, 0);')
        elif t == 'byte[]':
            c.append(f'    if (p{i} && y{i}) (*env)->ReleaseByteArrayElements(env, p{i}, (jbyte*)y{i}, 0);')
    if rt in ('int','boolean','String'):
        c.append('    return _r;')
    c.append('}')
    c.append('')
print('written', len(sigs), 'methods')

# ---- nativeInit / nativeReadPixels 实现（ES3 surfaceless + readback + RGBA→BGRA） ----
c.append("""
JNIEXPORT jint JNICALL Java_android_opengl_GLES20_nativeInit(JNIEnv *env, jclass cls) {
    static int inited = 0;
    if (inited) return 1;
    if (!g_mali) g_mali = dlopen("libmali.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("/userdisk/openfalcon/current/gpu-runtime/mali/lib/libmali.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("libGLESv2.so.2", RTLD_NOW | RTLD_GLOBAL);
    if (!g_mali) g_mali = dlopen("libGLESv2.so", RTLD_NOW | RTLD_GLOBAL);
    void *ed = dlopen("libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!ed) ed = dlopen("/userdisk/openfalcon/current/gpu-runtime/mali/lib/libEGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    if (!ed || !g_mali) { fprintf(stderr, "[gles] dlopen EGL/mali failed\\n"); return 0; }
    void *(*eglGetDisplay)(void*) = (void*(*)(void*))dlsym(ed, "eglGetDisplay");
    unsigned (*eglInitialize)(void*,int*,int*) = (unsigned(*)(void*,int*,int*))dlsym(ed, "eglInitialize");
    unsigned (*eglChooseConfig)(void*,const int*,void**,int,int*) = (unsigned(*)(void*,const int*,void**,int,int*))dlsym(ed, "eglChooseConfig");
    void *(*eglCreateContext)(void*,void*,void*,const int*) = (void*(*)(void*,void*,void*,const int*))dlsym(ed, "eglCreateContext");
    unsigned (*eglMakeCurrent)(void*,void*,void*,void*) = (unsigned(*)(void*,void*,void*,void*))dlsym(ed, "eglMakeCurrent");
    void *(*eglBindAPI)(unsigned) = (void*(*)(unsigned))dlsym(ed, "eglBindAPI");
    if (eglBindAPI) eglBindAPI(0x30A0u);
    void *dpy = eglGetDisplay(NULL); int ma, mi;
    if (!dpy || eglInitialize(dpy, &ma, &mi) != 1u) { fprintf(stderr, "[gles] eglInit failed\\n"); return 0; }
    int attr[] = {0x3040, 0x0004, 0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8, 0x3038};
    void *cfg = NULL; int nc = 0;
    eglChooseConfig(dpy, attr, &cfg, 1, &nc);
    if (!cfg) { fprintf(stderr, "[gles] no ES3 config\\n"); return 0; }
    int cattr[] = {0x3098, 3, 0x3038};
    void *ctx = eglCreateContext(dpy, cfg, NULL, cattr);
    if (!ctx || eglMakeCurrent(dpy, NULL, NULL, ctx) != 1u) { fprintf(stderr, "[gles] ctx/makecurrent failed\\n"); return 0; }
    inited = 1;
    fprintf(stderr, "[gles] ES3 surfaceless context ready\\n");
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
""")


# ---- FBO 支持（surfaceless EGL 没有默认帧缓冲，需要自建 FBO 当"默认帧缓冲"）----
c.append("""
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
    if (st != 0x8CD5) fprintf(stderr, "[gles] FBO incomplete: %x\\n", st);
    g_fboW = w; g_fboH = h;
    ((PFN_bindfb)gles_proc("glBindFramebuffer"))(0x8D40, g_fbo);
    fprintf(stderr, "[gles] FBO %dx%d id=%u status=%x\\n", w, h, g_fbo, st);
    return (jint)g_fbo;
}

JNIEXPORT void JNICALL Java_android_opengl_GLES20_nativeBindFbo(JNIEnv *env, jclass cls) {
    if (g_fbo) ((PFN_bindfb)gles_proc("glBindFramebuffer"))(0x8D40, g_fbo);
}
""")

open(f'{OUT_C}/gles_jni.c','w').write('\n'.join(c) + '\n')
print('jni written')
