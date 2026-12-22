package mindustry.android;

import arc.Core;
import arc.util.Log;
import mindustry.Vars;
import mindustry.core.Version;

/** jvmhost 调用的入口（对应 RWX 的 ofd.Main 角色）。 */
public final class MindustryEntry {
    private static GlesApplication app;
    private static GlesLauncher launcher;
    private static boolean started;
    private static int frames;
    private static long fpsStart;
    private static int fpsFrames;
    private static int width, height;

    public static void init(int w, int h) {
        if (started) return;
        started = true;
        width = w; height = h;
        String dataDir = System.getProperty("mindustry.data.dir", "/userdisk/mindustry-data");
        new java.io.File(dataDir).mkdirs();
        System.setProperty("mindustry.data.dir", dataDir);
        int fbo = android.opengl.GLES20.nativeCreateFbo(w, h);
        System.err.println("[mind] fbo=" + fbo + " data=" + dataDir);
        // 和笔上 RWX 一致：默认语言用简体中文（Locale.getDefault 在笔上是 en）
        java.util.Locale.setDefault(new java.util.Locale("zh", "CN"));
        Version.init();
        launcher = new GlesLauncher();
        app = new GlesApplication(launcher, w, h);
        try {
            app.fireInit();
        } catch (Throwable t) {
            Log.err("init failed", t);
            t.printStackTrace();
        }
        fpsStart = System.nanoTime();
    }

    /** 每帧：跑游戏逻辑/UI，然后把 FBO 读回 SHM（nativeReadPixels 已做 RGBA→BGRA）。 */
    public static void render(long addr, int w, int h, int stride, float dt) {
        if (app == null) return;
        try {
            android.opengl.GLES20.nativeBindFbo();
            app.loopFrame();
        } catch (Throwable t) {
            if (frames % 120 == 0) { System.err.println("[mind] loop err: " + t); t.printStackTrace(); }
        }
        if (addr != 0L) {
            try {
                android.opengl.GLES20.nativeBindFbo();
                android.opengl.GLES20.nativeReadPixels(addr, w, h);
            } catch (Throwable t) {
                if (frames % 300 == 0) t.printStackTrace();
            }
        }
        // 主菜单「退出」按钮：GlesApplication.exit() 只置 running=false，这里把它变成真的退出
        if (!app.isRunning()) {
            Log.info("[mind] exit requested -> shutting down");
            System.out.flush(); System.err.flush();
            System.exit(0);
        }
        if (frames - lastCmdCheck >= 6) { lastCmdCheck = frames; pollCmd(); pollStat(); }
        runPending();
        frames++;
        fpsFrames++;
        if (fpsFrames >= 120) {
            long now = System.nanoTime();
            double sec = (now - fpsStart) / 1e9;
            int fpsNow = (int)(fpsFrames / sec);
            System.err.println("[mind] fps=" + fpsNow + " frames=" + frames + " loaded=" + Vars.clientLoaded);
            try { Log.info("[mind] fps=" + fpsNow + " frames=" + frames); } catch (Throwable ignored) {}
            fpsStart = now;
            fpsFrames = 0;
        }
    }

    // ---- 设备自测用：/tmp/mind_cmd 每行一条，支持多点手势 ----
    //   tap <slot> <x> <y>        一次点按(down+up)
    //   down/move/up <slot> <x> <y>  精确控制单个触点
    //   wait <frames>             延迟若干帧
    //   例：双指平移
    //     down 0 300 130
    //     down 1 600 130
    //     move 0 400 130
    //     move 1 700 130
    //     up 0 400 130
    //     up 1 700 130
    private static long lastCmdCheck = 0;
    private static final java.util.ArrayList<long[]> pending = new java.util.ArrayList<>();
    // pending 元素: {atFrame, phase, slot, x, y}

    private static void pollCmd() {
        try {
            java.io.File f = new java.io.File("/tmp/mind_cmd");
            if (!f.exists()) return;
            String txt = new String(java.nio.file.Files.readAllBytes(f.toPath()), "UTF-8").trim();
            f.delete();
            long at = frames + 6;
            for (String line : txt.split("\n")) {
                String[] p = line.trim().split("\\s+");
                if (p.length < 2) continue;
                if (p[0].equals("wait")) { at += Integer.parseInt(p[1]); continue; }
                if (p[0].equals("tap") && p.length >= 4) {
                    int slot = Integer.parseInt(p[1]), x = Integer.parseInt(p[2]), y = Integer.parseInt(p[3]);
                    pending.add(new long[]{at, 0, slot, x, y});
                    pending.add(new long[]{at + 4, 2, slot, x, y});
                    at += 45;
                } else if ((p[0].equals("down") || p[0].equals("move") || p[0].equals("up")) && p.length >= 4) {
                    int phase = p[0].equals("down") ? 0 : (p[0].equals("move") ? 1 : 2);
                    int slot = Integer.parseInt(p[1]), x = Integer.parseInt(p[2]), y = Integer.parseInt(p[3]);
                    pending.add(new long[]{at, phase, slot, x, y});
                    at += 3;
                }
            }
            System.err.println("[mind] queued " + pending.size() + " touch cmds");
            Log.info("[mind-cmd] queued=" + pending.size() + " frames=" + frames);
        } catch (Throwable t) { System.err.println("[mind] cmd err " + t); }
    }

    // /tmp/mind_stat 存在时，把游戏/相机/触点状态写进 last_log.txt 后删除标记
    private static void pollStat() {
        try {
            java.io.File f = new java.io.File("/tmp/mind_stat");
            if (!f.exists()) return;
            f.delete();
            String s = "state=" + (mindustry.Vars.state == null ? "null" : String.valueOf(mindustry.Vars.state.getState()))
                + " touches=" + app.input().getTouches()
                + " cam=" + (arc.Core.camera == null ? "null" : ((int)arc.Core.camera.position.x + "," + (int)arc.Core.camera.position.y))
                + " zoom=" + (mindustry.Vars.renderer == null ? "null" : String.valueOf(mindustry.Vars.renderer.camerascale))
                + " planet=" + mindustry.Vars.ui.planet.isShown()
                + " menuGroup=" + mindustry.Vars.ui.menuGroup.visible;
            Log.info("[mind-stat] " + s);
        } catch (Throwable t) { Log.info("[mind-stat] err " + t); }
    }

    private static void runPending() {
        if (pending.isEmpty()) return;
        for (int i = pending.size() - 1; i >= 0; i--) {
            long[] t = pending.get(i);
            if (frames >= t[0]) {
                Log.info("[mind-cmd] fire phase=" + (int)t[1] + " slot=" + (int)t[2] + " xy=" + (int)t[3] + "," + (int)t[4]);
                touch((int) t[1], (int) t[2], t[3], t[4]);
                pending.remove(i);
            }
        }
    }

    public static void touch(int phase, int slot, float x, float y) {
        if (app == null) return;
        GlesInput in = app.input();
        int px = (int) x, py = height - 1 - (int) y;   // ofd 的 y 是自上而下，Mindustry 的内部坐标是自下而上
        if (phase == 0) in.touchDown(slot, px, py);
        else if (phase == 1) in.touchMove(slot, px, py);
        else in.touchUp(slot, px, py);
    }

    public static void key(int down, int code) {
        if (app == null) return;
        GlesInput in = app.input();
        arc.input.KeyCode k = arc.input.KeyCode.byOrdinal(code);
        if (k != null) in.keyEvent(k, down == 1);
    }
}
