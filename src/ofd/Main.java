package ofd;

/** jvmhost 的入口类（jvmhost 里 FindClass("ofd/Main") 是写死的）。 */
public final class Main {
    public static void init(int w, int h) { mindustry.android.MindustryEntry.init(w, h); }
    public static void touch(int phase, int slot, float x, float y) { mindustry.android.MindustryEntry.touch(phase, slot, x, y); }
    public static void key(int down, int code) { mindustry.android.MindustryEntry.key(down, code); }
    public static void render(long addr, int w, int h, int stride, float dt) { mindustry.android.MindustryEntry.render(addr, w, h, stride, dt); }
}
