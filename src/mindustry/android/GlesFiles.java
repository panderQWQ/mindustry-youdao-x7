package mindustry.android;

import arc.Core;
import arc.Files;
import arc.files.Fi;
import arc.util.ArcRuntimeException;
import java.io.File;

/** arc.Files 的 GLES 实现：外部目录可写，内部资源从 classpath(jar) 读。 */
public final class GlesFiles implements Files {
    // 外部存储根 = 游戏数据目录（MindustryEntry 会设 mindustry.data.dir 到 /userdisk/mindustry-data）。
    // 游戏自带的 FileChooserDialog 用 getExternalStoragePath() 当「家目录」的起点，
    // 以前写死 /tmp/rwx-mindustry（不存在）→ 文件选择框一打开是空的。
    public static final String externalPath =
        System.getProperty("mindustry.data.dir", System.getProperty("rwx.data.dir", "/tmp/rwx-mindustry")) + File.separator;
    public static final String localPath = "assets" + File.separator;

    @Override public Fi get(String fileName, Files.FileType type) { return new GlesFi(fileName, type); }
    @Override public String getExternalStoragePath() { return externalPath; }
    @Override public boolean isExternalStorageAvailable() { return true; }
    @Override public String getLocalStoragePath() { return localPath; }
    @Override public boolean isLocalStorageAvailable() { return true; }

    public static final class GlesFi extends Fi {
        public GlesFi(String fileName, Files.FileType type) { super(fileName, type); }
        public GlesFi(File file, Files.FileType type) { super(file, type); }
        @Override public Fi child(String name) {
            return this.file.getPath().length() == 0 ? new GlesFi(new File(name), this.type)
                : new GlesFi(new File(this.file, name), this.type);
        }
        @Override public Fi sibling(String name) {
            if (this.file.getPath().length() == 0) throw new ArcRuntimeException("Cannot get the sibling of the root.");
            return new GlesFi(new File(this.file.getParent(), name), this.type);
        }
        @Override public Fi parent() { return super.parent(); }
    }
}
