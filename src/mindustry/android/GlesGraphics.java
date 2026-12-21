package mindustry.android;

import arc.Application;
import arc.Core;
import arc.Graphics;
import arc.graphics.GL20;
import arc.graphics.GL30;
import arc.graphics.Pixmap;
import arc.graphics.gl.GLVersion;
import arc.util.ArcRuntimeException;
import android.opengl.GLES20;

/** arc.Graphics 的 GLES 实现（宿主由 GlesApplication 驱动）。 */
public class GlesGraphics extends Graphics {
    private GL20 gl20;
    private GL30 gl30;
    private GLVersion glVersion;
    private final Graphics.BufferFormat bufferFormat =
        new BufferFormat(8, 8, 8, 8, 16, 8, 0, false);
    private final GlesApplication app;

    private float deltaTime;
    private long frameId;
    private int frames;
    private int fps;
    private int width, height;
    private long lastFrameTime = -1;
    private long frameCounterStart;
    private boolean continuous = true;

    GlesGraphics(GlesApplication app, int width, int height) {
        this.app = app;
        this.width = width;
        this.height = height;
        GlesGL20 gl = new GlesGL20();
        this.gl20 = gl;
        Core.gl20 = gl;
        Core.gl = gl;
        String versionString = gl20.glGetString(GL20.GL_VERSION);
        String vendorString = gl20.glGetString(GL20.GL_VENDOR);
        String rendererString = gl20.glGetString(GL20.GL_RENDERER);
        this.glVersion = new GLVersion(Application.ApplicationType.android, versionString, vendorString, rendererString);
        if (!glVersion.atLeast(2, 0)) {
            throw new ArcRuntimeException("OpenGL ES 2.0 or higher is required. Got: " + versionString);
        }
    }

    void update() {
        long time = System.nanoTime();
        if (lastFrameTime == -1) lastFrameTime = time;
        deltaTime = (time - lastFrameTime) / 1e9f;
        lastFrameTime = time;
        if (time - frameCounterStart >= 1000000000L) {
            fps = frames;
            frames = 0;
            frameCounterStart = time;
        }
        frames++;
        frameId++;
    }

    void setSize(int w, int h) {
        this.width = w;
        this.height = h;
    }

    @Override public boolean isGL30Available() { return gl30 != null; }
    @Override public GL20 getGL20() { return gl20; }
    @Override public void setGL20(GL20 gl20) { this.gl20 = gl20; Core.gl20 = gl20; Core.gl = gl20; }
    @Override public GL30 getGL30() { return gl30; }
    @Override public void setGL30(GL30 gl30) { this.gl30 = gl30; if (gl30 != null) { gl20 = gl30; Core.gl20 = gl30; Core.gl = gl30; } }
    @Override public int getWidth() { return width; }
    @Override public int getHeight() { return height; }
    @Override public int getBackBufferWidth() { return width; }
    @Override public int getBackBufferHeight() { return height; }
    @Override public long getFrameId() { return frameId; }
    @Override public float getDeltaTime() { return deltaTime; }
    @Override public int getFramesPerSecond() { return fps; }
    @Override public GLVersion getGLVersion() { return glVersion; }
    @Override public float getPpiX() { return 0f; }
    @Override public float getPpiY() { return 0f; }
    @Override public float getPpcX() { return 0f; }
    @Override public float getPpcY() { return 0f; }
    @Override public float getDensity() { return 1f; }
    @Override public void setTitle(String title) {}
    @Override public void setVSync(boolean vsync) {}
    @Override public Graphics.BufferFormat getBufferFormat() { return bufferFormat; }
    @Override public boolean supportsExtension(String extension) { return false; }
    @Override public boolean isContinuousRendering() { return continuous; }
    @Override public void setContinuousRendering(boolean isContinuous) { continuous = isContinuous; }
    @Override public void requestRendering() {}
    @Override public boolean isFullscreen() { return true; }
    @Override public Graphics.Cursor newCursor(Pixmap pixmap, int xHotspot, int yHotspot) { return null; }
    @Override protected void setCursor(Graphics.Cursor cursor) {}
    @Override protected void setSystemCursor(Graphics.Cursor.SystemCursor cursor) {}
    @Override public void dispose() { super.dispose(); }
}
