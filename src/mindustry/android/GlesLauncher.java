package mindustry.android;

import arc.Core;
import arc.files.Fi;
import mindustry.ClientLauncher;
import mindustry.net.ArcNetProvider;
import mindustry.net.Net;
import mindustry.ui.FileChooser;
import mindustry.ui.dialogs.FileChooserDialog;

/**
 * Mindustry 的 GLES 启动器：继承原版 ClientLauncher（全部游戏逻辑/UI/加载流程），
 * 只替换 Platform 的网络实现和 Application 后端。
 *
 * 另外补上原版只在桌面调用、安卓走原生意图的「文件选择器」：
 * Vars.platform 就是本对象，Platform.showFileChooser 默认直接抛
 * IllegalArgumentException("Not implemented on this platform!")，
 * 导致「导入地图/蓝图/模组」点了没反应。这里改成用游戏自带的
 * FileChooserDialog（引擎内对话框，桌面版的 fallback）来选。
 */
public class GlesLauncher extends ClientLauncher {

    @Override
    public Net.NetProvider getNet() {
        return new ArcNetProvider();
    }

    @Override
    public void resize(int width, int height) {
        super.resize(width, height);
    }

    @Override
    public void showFileChooser(FileChooser.FileChooserParams params) {
        // 和桌面版一致：等当前帧逻辑跑完，再在渲染线程开对话框
        Core.app.post(() -> {
            try {
                FileChooserDialog dialog = FileChooser.createFallbackFileChooser(params);
                dialog.show();
            } catch (Throwable t) {
                arc.util.Log.err("showFileChooser failed", t);
            }
        });
    }
}
