package mindustry.android;

import arc.Application;
import arc.ApplicationListener;
import arc.Core;
import arc.Settings;
import arc.audio.Audio;
import arc.struct.Seq;
import arc.util.Log;
import arc.util.ArcNativesLoader;
import arc.util.TaskQueue;
import android.opengl.GLES20;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * arc.Application 的 GLES 实现（替代 SDL 后端）。
 * 宿主 jvmhost 负责帧循环：每帧调 update()，再 readPixels 到 SHM。
 */
public class GlesApplication implements Application {
    private final Seq<ApplicationListener> listeners = new Seq<>();
    private final TaskQueue runnables = new TaskQueue();
    private final Thread mainThread = Thread.currentThread();
    private final AtomicBoolean running = new AtomicBoolean(true);
    private final int width, height;
    private GlesGraphics graphics;
    private GlesInput input;
    private GlesFiles files;

    public GlesApplication(ApplicationListener listener, int width, int height) {
        this.width = width; this.height = height;
        listeners.add(listener);
        initPlatform();
    }

    private void initPlatform() {
        ArcNativesLoader.load();   // 加载 arc 的 native 库（Buffers.newDisposableByteBuffer 等）
        this.files = new GlesFiles();
        Core.files = files;
        this.graphics = new GlesGraphics(this, width, height);
        Core.graphics = graphics;
        this.input = new GlesInput();
        Core.input = input;
        Core.settings = new GlesSettings();
        Core.app = this;                 // Audio.initialize() 会用到 Core.app.addListener
        Core.audio = new Audio(true);    // SoLoud (miniaudio/ALSA) 在笔上可用
        Log.info("[GlesApp] GLES application ready @x@", width, height);
    }

    /** 必须在 GlesGraphics 构造后调用（init 会用到 Core.graphics）。 */
    public void fireInit() {
        for (ApplicationListener l : listeners) l.init();
    }

    /** 每帧由宿主调用。 */
    public void loopFrame() {
        graphics.update();
        input.update();
        defaultUpdate();
        for (ApplicationListener l : listeners) l.update();
        runnables.run();
    }

    public void resize(int w, int h) {
        if (graphics != null) graphics.setSize(w, h);
        for (ApplicationListener l : listeners) l.resize(w, h);
    }

    public GlesGraphics graphics() { return graphics; }
    public GlesInput input() { return input; }

    @Override public Seq<ApplicationListener> getListeners() { return listeners; }
    @Override public ApplicationType getType() { return ApplicationType.android; }
    @Override public Thread getMainThread() { return mainThread; }
    @Override public String getClipboardText() { return ""; }
    @Override public void setClipboardText(String text) {}
    @Override public void post(Runnable runnable) { runnables.post(runnable); }
    @Override public void exit() { running.set(false); }
    @Override public void dispose() {}
    public boolean isRunning() { return running.get(); }
}
