# 依赖与许可

本仓库只包含移植胶水、GLES 后端与启动器源码，**不包含**以下第三方内容（构建时由用户自行准备）：

- Mindustry 游戏本体 `Mindustry-160.8-arm64.jar`（© Anuken，GPL-3.0）：https://github.com/Anuken/Mindustry
- Arc 引擎 Android 后端源码（Anuken/Arc）：用于生成 GLES20 签名
- OpenFalcon SDK 头文件（MIT）：https://github.com/POSC-PMC/OpenFalcon-SDK
- Java 25 jlink 裁剪版 JRE：由启动器运行时下载，不随仓库/安装包分发

`tools/and20_fixed.json` 为从 Arc `AndroidGL20` 抽取的方法签名清单，属接口描述。
