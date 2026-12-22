package mindustry.android;

import arc.Settings;
import arc.util.Log;

/**
 * 笔上专用 Settings：首次启动把「界面缩放比例」默认设为 65%
 * （960x266 的条屏上 100% 字号过大，原版也没有 65% 这个默认档）。
 *
 * 只做一次：设置里写入 pen_uiscale65 标记，之后用户在设置里改的缩放值不会被覆盖。
 */
public class GlesSettings extends Settings {
    @Override
    public synchronized void load() {
        super.load();
        try {
            /* 一次性：没写过标记就把界面缩放设成 65%；之后用户改的值不再覆盖 */
            /* 一次性：笔上喇叭音量偏大，默认把音节/音乐音量调到 55% / 40%（之后用户在设置里改的不会被覆盖） */
            if (!has("pen_vol_calib")) {
                if (!has("sfxvol") || getInt("sfxvol") > 55) put("sfxvol", 55);
                if (!has("musicvol") || getInt("musicvol") > 40) put("musicvol", 40);
                put("pen_vol_calib", true);
                Log.info("[GlesSettings] default volume sfx=55 music=40 applied");
            }
            if (!has("pen_uiscale65")) {
                put("uiscale", 65);
                put("pen_uiscale65", true);
                Log.info("[GlesSettings] default uiscale=65 applied");
            }
        } catch (Throwable t) {
            Log.err("[GlesSettings] uiscale default failed", t);
        }
    }
}
