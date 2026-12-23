# Mindustry · 有道词典笔 X7 移植版（像素工厂）

把开源塔防/RTS **Mindustry（Anuken/Mindustry，v160.8）** 移植到 **有道词典笔 X7**（960×266 条形屏、aarch64、Mali-G52、OpenFalcon `native-game-v1`）上的实验性工程。

这不是模拟器，也不是重新实现：它跑的是 Mindustry **desktop jar 里原封不动的 Java 游戏逻辑**（战役、建造、单位、AI、寻路、科技树、多人、UI），只把渲染与宿主换成能在词典笔上跑的形式。

## 关键特性

- **复用原版 Arc 引擎**：直接加载 `Mindustry-160.8-arm64.jar`，未修改游戏本体 class。
- **纯 GLES 后端**：新写 `arc.Graphics` / `arc.Input` / `arc.Files` / `GL20` 实现（`src/mindustry/android/`），JNI 打到真 Mali 驱动；自建 ES3 surfaceless 上下文 + FBO，读回 SHM 合成上屏。
- **完整多点触控**：按设备 slot 映射到独立 pointer，支持单指平移、双指缩放、点按放置建筑。
- **JRE 内嵌**：JRE（Java 25 jlink 裁剪版，约 61MB）直接打进包内 `of_game/share/jre`，装机即用、不联网下载；包内没有时回落到共享的 `/userdisk/shared/jre-pen`。
- **日志与可选反馈**：记录设备型号、appid、事件；默认不上传，仅当用户在 `launcher.conf` 设 `FEEDBACK=1` 时上传。
- **系统输入法**：笔上没有软键盘，Arc/RWX 的 TextField 点上去原本打不出字；现在对话框文本框出现时写 `/tmp/pen_ime_req`，宿主用 `of_game_request_ime()` 调起 OpenFalcon 统一输入法，结果写回 `/tmp/pen_ime_res` 后回填。
- **无声音**：两个游戏均为静音构建，不做任何声音相关测试。

## 运行环境

- 设备：有道词典笔 X7（aarch64，1GB RAM），OpenFalcon `native-game-v1`
- JRE：随包附带的 Java 25 jlink 裁剪版（约 61MB），`of_game/share/jre`
- 共享配置：`/userdisk/shared/launcher.conf`
  ```
  JVM_URL=https://<你的JVM下载服务>/jre-pen.tar.gz
  LOG_URL=https://<你的日志服务>/upload
  FEEDBACK=0        # 1=用户同意上传日志
  ```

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
# 4) 打包（含 JRE）
python3 tools/build_amr_launcher.py
```

## 运行

```bash
python3 tools/sshrun2.py --put dist/mindustry_launcher_v0.1.0.amr /tmp/mind.amr
python3 tools/sshrun2.py "miniapp_cli install /tmp/mind.amr; \
  chmod +x <installPath>/of_game/bin/game_arm64; miniapp_cli start 8001891010070007"
```

JRE 在包内，首次启动即可直接进游戏，不需要联网；旧包或精简包没有内嵌 JRE 时才按 `/userdisk/shared/launcher.conf` 的 `JVM_URL` 下载到 `/userdisk/shared/jre-pen`。

## 致谢与许可

- Mindustry：© Anuken，遵循其仓库许可（GPL-3.0）。
- Arc 引擎 Android 后端：Anuken/Arc。
- OpenFalcon SDK：POSC-PMC/OpenFalcon-SDK（MIT）。
- 本工程的移植胶水、GLES 后端与启动器代码：实验性质，按原项目许可使用。
