# Mindustry · 有道词典笔 X7 移植版（像素工厂）

> 预编译安装包（词典笔 X7）：[v0.0.0 release](https://github.com/panderQWQ/mindustry-youdao-x7/releases/tag/v0.0.0)

把开源塔防/RTS **Mindustry（Anuken/Mindustry，v160.8）** 移植到 **有道词典笔 X7**（960×266 条形屏、aarch64、Mali-G52、OpenFalcon `native-game-v1`）上的实验性工程。

这不是模拟器，也不是重新实现：它跑的是 Mindustry **desktop jar 里原封不动的 Java 游戏逻辑**（战役、建造、单位、AI、寻路、科技树、多人、UI），只把渲染与宿主换成能在词典笔上跑的形式。

## 关键特性

- **复用原版 Arc 引擎**：直接加载 `Mindustry-160.8-arm64.jar`，未修改游戏本体 class。
- **纯 GLES 后端**：新写 `arc.Graphics` / `arc.Input` / `arc.Files` / `GL20` 实现（`src/mindustry/android/`），JNI 打到真 Mali 驱动；自建 ES3 surfaceless 上下文 + FBO，读回 SHM 合成上屏。
- **完整多点触控**：按设备 slot 映射到独立 pointer，支持单指平移、双指缩放、点按放置建筑。
- **文件选择器**：`Vars.platform`（= `ClientLauncher`）的 `Platform.showFileChooser` 原版默认直接抛 `IllegalArgumentException("Not implemented on this platform!")`，所以「导入地图 / 蓝图 / 模组」点了没反应。`GlesLauncher` 覆写它，改用游戏自带的 `FileChooser.createFallbackFileChooser`（桌面版的 fallback 对话框）；`GlesFiles.getExternalStoragePath()` 改为数据目录 `/userdisk/mindustry-data`，选择框有内容可看。
- **共享 JVM 启动器**：游戏包**不含 JRE**；两个移植（本工程与铁锈战争）共用一个 `/userdisk/shared/jre-pen`，缺失时按配置自动下载。
- **日志与可选反馈**：记录设备型号、appid、事件；默认不上传，仅当用户在 `launcher.conf` 设 `FEEDBACK=1` 时上传。
- **完整声音**：`Core.audio = new Audio(true)` 走 Arc 自带的 SoLoud（miniaudio → ALSA，笔上 `libasound` + `rockaa` 可用）；默认音量音效 55% / 音乐 40%（一次性校准，之后用户在设置里改的不会被覆盖）。
- **主菜单「退出」有效**：`GlesApplication.exit()` 只置 `running=false`，由 `MindustryEntry.render()` 轮询后 `System.exit(0)` 真正退出。

## 运行环境

- 设备：有道词典笔 X7（aarch64，1GB RAM），OpenFalcon `native-game-v1`
- 共享 JVM：Java 25 jlink 裁剪版（约 60MB），路径 `/userdisk/shared/jre-pen`
- 共享配置：`/userdisk/shared/launcher.conf`（首次启动自动从包内 `launcher.conf.default` 部署，无需手动配置）
  ```
  JVM_URL=https://49.234.39.198:8443/jre-pen.tar.gz
  LOG_URL=https://49.234.39.198:8443/log
  TOKEN=<访问令牌>
  CERT=<服务器证书 PEM，\n 转义>
  FEEDBACK=0        # 1=用户同意上传日志（默认 0，不上传）
  ```

## 日志与隐私

- 启动器在本地 `/userdisk/shared/logs/<appid>_<日期>.log` 记录设备型号、appid、事件时间。
- **默认不上传**。只有用户在 `launcher.conf` 设 `FEEDBACK=1` 时，才把日志 POST 到日志服务器。
- 传输层用自签 HTTPS + 证书校验（`CERT`）+ 访问令牌（`X-Launcher-Token`）+ 来源 IP 白名单，防中间人与滥用。

## 实测性能

词典笔 X7（960×266，Mali-G52）实测：菜单约 **55 fps**，游戏内约 **25 fps**（主机侧同配置验证；受 readPixels 读回与窄屏地形渲染影响）。

## 目录结构

```
src/mindustry/android/   GlesApplication / GlesGraphics / GlesGL20 / GlesInput / GlesFiles / GlesLauncher / MindustryEntry
src/ofd/Main.java        jvmhost 入口（init/render/touch/key）
native/gles_jni.c        GLES20 全部原生绑定（由 gen_gl20.py 生成）
tools/gen_gl20.py        从 AndroidGL20 签名生成 Java shim + JNI C
tools/jvmhost_mind.c     OpenFalcon 宿主（JNI + 帧循环 + 共享启动器）
tools/build_amr_launcher.py  启动器 AMR 打包脚本
tools/guard/app.js.bin,index.js.bin  原厂环境守卫页（QuickJS bytecode，名字写「像素工厂」）
shared_launcher/launcher_boot.h  两个游戏共用的检测/下载/日志模块
```

## 构建

```bash
# 1) 生成 GLES JNI 绑定
python3 tools/gen_gl20.py
aarch64-linux-gnu-gcc -shared -fPIC -O2 -I$JDK/include -I$JDK/include/linux \
  -o build/libgles_jni.so native/gles_jni.c
# 2) 编译 Java 后端（javac，classpath = Mindustry-160.8-arm64.jar + android shim）
# 3) 编译宿主（含 shared_launcher/launcher_boot.h）
aarch64-linux-gnu-gcc -std=c11 -O2 -I<OpenFalcon-SDK>/native/include \
  -I$JDK/include -I$JDK/include/linux -I../shared_launcher \
  tools/jvmhost_mind.c -o build/game_arm64_launcher -lm -lpthread -ldl
# 4) 打包（不含 JRE）
python3 tools/build_amr_launcher.py
```

## 运行

```bash
python3 tools/sshrun2.py --put dist/mindustry_launcher_v0.1.0.amr /tmp/mind.amr
python3 tools/sshrun2.py "miniapp_cli install /tmp/mind.amr; \
  chmod +x <installPath>/of_game/bin/game_arm64; miniapp_cli start 8001891010070007"
```

首次启动若共享 JVM 缺失，会按 `/userdisk/shared/launcher.conf` 的 `JVM_URL` 自动下载并解压到 `/userdisk/shared/jre-pen`，供两个游戏共用。

## 致谢与许可

- Mindustry：© Anuken，遵循其仓库许可（GPL-3.0）。
- **本仓库整体按 GPL-3.0 授权**（见 [LICENSE](LICENSE)）：上游 Mindustry 是强 copyleft 许可证，衍生作品必须以同一许可证开源，没有选择其他许可证的余地。
- Arc 引擎 Android 后端：Anuken/Arc。
- OpenFalcon SDK：POSC-PMC/OpenFalcon-SDK（MIT）。
- 本工程的移植胶水、GLES 后端与启动器代码：实验性质，按原项目许可使用。
