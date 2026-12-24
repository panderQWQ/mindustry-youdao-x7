#!/usr/bin/env python3
"""打包 Mindustry 笔上移植 AMR：jvmhost + jre + GLES shim/JNI + Mindustry jar。"""
import os, json, hashlib, zipfile, shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RWX = os.path.join(ROOT, "..", "rwx-port")
APPID = "8001891010070007"
APP_NAME = "Mindustry"
VERSION = "0.0.8"
STAGE = os.path.join(ROOT, "build", "arm_stage")
OUT = os.path.join(ROOT, "..", "dist", "mindustry_launcher_v%s.amr" % VERSION)
JAR = "/home/pyx20130316/Desktop/AIworking/arc-build/Mindustry-160.8-arm64.jar"


def main():
    if os.path.isdir(STAGE):
        shutil.rmtree(STAGE)
    binDir = os.path.join(STAGE, "of_game", "bin")
    share = os.path.join(STAGE, "of_game", "share")
    os.makedirs(binDir, exist_ok=True)
    os.makedirs(share, exist_ok=True)

    shutil.copy2(os.path.join(ROOT, "build", "game_arm64_launcher"), os.path.join(binDir, "game_arm64"))
    # Java 侧：我们的 Android 后端 + android.opengl shim
    shutil.copytree(os.path.join(ROOT, "build", "cls"), os.path.join(share, "classes"))
    shutil.copytree(os.path.join(ROOT, "build", "shimcls"), os.path.join(share, "classes"), dirs_exist_ok=True)
    # GLES JNI
    lib = os.path.join(share, "lib")
    os.makedirs(lib, exist_ok=True)
    shutil.copy2(os.path.join(ROOT, "build", "libgles_jni.so"), os.path.join(lib, "libgles_jni.so"))
    # 游戏本体 jar
    libs = os.path.join(share, "libs")
    os.makedirs(libs, exist_ok=True)
    shutil.copy2(JAR, os.path.join(libs, os.path.basename(JAR)))
    # JRE 不再打进包里：两个游戏共用 /userdisk/shared/jre-pen，首次启动下载一次（38MB）。
    # 需要内嵌（离线包）时设环境变量 BUNDLE_JRE=1。
    if os.environ.get("BUNDLE_JRE") == "1":
        shutil.copytree(os.path.join(RWX, "tools", "jdk", "jre-pen"),
                        os.path.join(share, "jre"))

    # 守卫页 stub（app.js.bin / index.js.bin）
    # 注意：必须用「像素工厂」自己的 stub。以前是从 rwx 的 amr_stage 直接拷的，
    # 里面写的名字是「铁锈战争」——原厂环境打开时提示页就写成铁锈了。
    for fname in ("app.js.bin", "index.js.bin"):
        src = os.path.join(ROOT, "tools", "guard", fname)
        if not os.path.exists(src):
            src = os.path.join(RWX, "build", "amr_stage", fname)
        if os.path.exists(src):
            shutil.copy2(src, os.path.join(STAGE, fname))
    shutil.copy2(os.path.join(ROOT, "build", "app_icon.png"), os.path.join(STAGE, "app_icon.png"))

    # 默认共享配置占位（设备端可覆盖；给了地址后改这里即可）
    conf = os.path.join(STAGE, "of_game", "share", "launcher.conf.default")
    with open(conf, "w") as f:
        f.write('# 词典笔启动器共享配置（两个游戏共用）\nJVM_URL=https://49.234.39.198:8443/jre-pen.tar.gz\nLOG_URL=https://49.234.39.198:8443/log\nTOKEN=gcdMVhJhnqb1yCAZR86G8vYDAsNtUvksm-bcPdh1DNE\nCERT=-----BEGIN CERTIFICATE-----\\nMIIDIjCCAgqgAwIBAgIUBmFNDnGH6WhmWbHclB9ryg0Q13gwDQYJKoZIhvcNAQEL\\nBQAwGDEWMBQGA1UEAwwNNDkuMjM0LjM5LjE5ODAeFw0yNjEyMjExMjI0MzJaFw0z\\nNjEyMTgxMjI0MzJaMBgxFjAUBgNVBAMMDTQ5LjIzNC4zOS4xOTgwggEiMA0GCSqG\\nSIb3DQEBAQUAA4IBDwAwggEKAoIBAQDEZt/n0PWnmV+MinmXN4zdnbAJcYIJnoW+\\nD5GB3Nv6LkSJv1GyRIbtfu2sEDgoGbqnQm1bULwksurCNU2m0IDAqcpxAk6pLfic\\nO3TCKg5QvhNBx/CjiVRJ6H4KomcWzAF5WUbYbepROgHV8ff4PBfVIjEogY6NL7Fm\\n12KCpQgPtlI1n0yS+g1NzCItJ9YFAP6ea4PrAGHKXPzkFLQqRy+oD+1OTulOJj95\\nKMzqcJZ86qIcJF1icvNihHP+F++oxtoen0kozZcg0Va4JnX0Nxi0c+8cJKzriz1R\\nalRGDrulkWHTPyCFY/8WJqs6akEIupZakWFSBSz1EZwz+HMJCNC3AgMBAAGjZDBi\\nMB0GA1UdDgQWBBSf7VAY3InG5JZNoVamlzWsSY72jzAfBgNVHSMEGDAWgBSf7VAY\\n3InG5JZNoVamlzWsSY72jzAPBgNVHRMBAf8EBTADAQH/MA8GA1UdEQQIMAaHBDHq\\nJ8YwDQYJKoZIhvcNAQELBQADggEBAKtRkMalisgDgAsRXe2XxZqNGNl8L7CO5ls+\\nKnyZI723Mn3ioEPYC0egWyEBSGAmHC4l5hkvEQjqTVxxEqwYSnYZBRPY8v+DEW6G\\n6X1cPRataaiMO04kn7qqYe9Yy4fqtc01aR46TfLfDS90DUoGjWigRPwvrD/J3VfD\\nJVOi0sprVlTwHe2G3Q7IRnJyFU4C4JKavNtKswqyGBgzFFmRjILTEki/GYgbPHXo\\nacbgPOMssPHLqDEHF3ZFAA37G4NxeVg74ZglPwBJtUHElAZJj4nFI10p9Vpsql1v\\nsMWyH3MaH8wSRyrYEKbdxNytPFAnKGLWZxNwzDGMcsW6djcWWgA=\\n-----END CERTIFICATE-----\\n\nFEEDBACK=0\n')

    # 0 字节文件补 1 字节（install 的 zlib inflate 对 0 字节 entry 会失败）
    for root, _, files in os.walk(STAGE):
        for fn in files:
            fp = os.path.join(root, fn)
            if os.path.getsize(fp) == 0:
                with open(fp, "wb") as f:
                    f.write(b"\n")

    cert = {}
    for root, _, files in os.walk(STAGE):
        for fn in sorted(files):
            fp = os.path.join(root, fn)
            rel = os.path.relpath(fp, STAGE).replace(os.sep, "/")
            if rel == "manifest.json":
                continue
            data = open(fp, "rb").read()
            cert[rel] = {"size": len(data), "md5": hashlib.md5(data).hexdigest()}

    manifest = {
        "appName": APP_NAME, "appid": APPID, "version": VERSION, "icon": "app_icon.png",
        "openfalcon": {"runtime": "native-game-v1", "minApiLevel": 3, "immersive": True,
                       "requires": ["gpu.gles2", "runtime.native_game.v1", "input.multitouch", "game.immersive"]},
        "cert": cert,
    }
    with open(os.path.join(STAGE, "manifest.json"), "w", encoding="utf-8") as f:
        json.dump(manifest, f, ensure_ascii=False, indent=2)

    os.makedirs(os.path.dirname(OUT), exist_ok=True)
    with zipfile.ZipFile(OUT, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for root, _, files in os.walk(STAGE):
            for fn in sorted(files):
                fp = os.path.join(root, fn)
                z.write(fp, os.path.relpath(fp, STAGE))
    print("packaged", OUT, os.path.getsize(OUT), "bytes")


if __name__ == "__main__":
    main()
