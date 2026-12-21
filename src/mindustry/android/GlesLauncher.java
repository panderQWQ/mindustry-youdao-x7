package mindustry.android;

import arc.ApplicationListener;
import arc.Core;
import arc.util.Log;
import mindustry.ClientLauncher;
import mindustry.Vars;
import mindustry.core.Version;
import mindustry.net.ArcNetProvider;
import mindustry.net.Net;

/**
 * Mindustry 的 GLES 启动器：继承原版 ClientLauncher（全部游戏逻辑/UI/加载流程），
 * 只替换 Platform 的网络实现和 Application 后端。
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
}
