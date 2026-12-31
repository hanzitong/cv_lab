# 開発環境セットアップ手順

対象端末: Google Pixel 7a  
開発環境: Android Studio Hedgehog 以降推奨

---

## 1. Android Studio のセットアップ

Android Studio を起動後、SDK Manager から以下をインストール:

```
SDK Tools タブ:
  ☑ NDK (Side by side)  — バージョン 30.0.16248370（app/build.gradle.kts の ndkVersion と同じ版）
  ☑ CMake               — バージョン 3.22.1 以上
```

NDK は、`app/build.gradle.kts` の `ndkVersion` に書いた版を入れる。NDK 28 以降は、`.so` を既定で 16 KB のページに揃えてリンクする。NDK 27 以前でビルドすると、`.so` が 4 KB に揃う。そのため、デバッグ版のアプリを起動すると、Android が 16 KB の互換性の警告を出す（Pixel 7a の Android 17 で確かめた。issue #6）。

ターミナルから入れるときは、次のコマンドを使う。

```bash
~/Android/Sdk/cmdline-tools/latest/bin/sdkmanager --install "ndk;30.0.16248370" "cmake;3.22.1"
```

### Gradle を動かす JDK

Gradle は、JDK 17 の上で動かす。cv_lab は Gradle 8.7 と Android Gradle Plugin 8.5.2 でビルドするが、Gradle 8.7 は JDK 25 の上では動かず、`Unsupported class file major version 69` などのエラーで止まる。

- Android Studio を使うとき: Settings → Build, Execution, Deployment → Build Tools → Gradle の **Gradle JDK** で、JDK 17 を選ぶ。いまの Android Studio に付いてくる JDK は 25 なので、既定のままでは Gradle の同期が失敗する。
- ターミナルから `./gradlew` を実行するとき: `./gradlew` は、`JAVA_HOME` が指す JDK を使う。`JAVA_HOME` がなければ、`PATH` の上の `java` を使う。そのため、どちらかが JDK 17 を指すようにしてから実行する。

```bash
# Ubuntu で JDK 17 を入れて、この端末でだけ JAVA_HOME に指定する例
sudo apt install openjdk-17-jdk
export JAVA_HOME=/usr/lib/jvm/java-17-openjdk-amd64
./gradlew :app:assembleDebug
```

`export` を `~/.bashrc` に書くと、ほかのプロジェクトの Java のツールも JDK 17 を使うようになる。cv_lab だけで JDK 17 を使いたいときは、上の例のように、`./gradlew` を実行する端末でだけ `export` する。

---

## 2. OpenCV Android SDK のダウンロード

1. 4.x 系列の最新版の OpenCV Android SDK をダウンロード（DD-20）:
   - URL: https://github.com/opencv/opencv/releases
   - ファイル名: `opencv-4.14.0-android-sdk.zip`（2026-12-30 の時点の 4.x 系列の最新版）
   - 5.x 系列（`opencv-5.x.x-android-sdk.zip`）は使わない。5.x 系列の公式の SDK には AKAZE が入っておらず、cv_lab をビルドできない。

2. 任意のディレクトリに展開:
   ```
   /path/to/OpenCV-android-sdk/
   ├── sdk/
   │   ├── native/
   │   │   ├── jni/          ← CMake find_package ターゲット
   │   │   └── libs/arm64-v8a/  ← .so ファイル
   │   └── java/
   ```

3. git管理対象外: OpenCV SDKは `.gitignore` 済みのため、各開発者がローカルに配置する。

---

## 3. local.properties の設定

プロジェクトルートの `local.properties` に以下を追記:

```properties
# Android SDK（Android Studio が自動設定）
sdk.dir=/Users/yourname/Library/Android/sdk

# OpenCV Android SDK のパス（展開先に合わせて変更）
opencv.sdk.path=/path/to/OpenCV-android-sdk
```

> `local.properties` は `.gitignore` 済みなので、git は追跡しない。

---

## 4. プロジェクトを Android Studio で開く

1. Android Studio で `cv_lab/` ディレクトリを開く
2. Gradle Sync を実行（自動で促される場合はそのまま実行）

Gradle Wrapper（`gradlew`、`gradlew.bat`、`gradle/wrapper/gradle-wrapper.jar`）はリポジトリに含まれている。Android Studio を使わないときは、ターミナルから次の「5. ビルドと実行」の `./gradlew` をそのまま実行できる。

---

## 5. ビルドと実行

```bash
# デバッグビルド（Android Studio Run ボタンでも可）
./gradlew :app:assembleDebug

# Pixel 7a に直接インストール
./gradlew :app:installDebug
```

---

## 6. CMake / NDK ビルドの確認

OpenCV SDK パスが正しく設定されていない場合、以下のエラーが出る:
```
CMake Error: OPENCV_SDK_PATH is not set.
Add 'opencv.sdk.path=/path/to/OpenCV-android-sdk' to local.properties
```

→ `local.properties` の `opencv.sdk.path` を確認すること。

---

## 7. .gitignore の確認

以下がgit管理対象外であることを確認:

```
OpenCV-android-sdk/    # SDKはダウンロードが必要
local.properties       # 各開発者の環境差異
build/                 # ビルド成果物
.gradle/
```

---

## 8. 実装フェーズ計画

| フェーズ | 内容 | 状態 |
|---------|------|------|
| Ph.1 | プロジェクト骨格・NDKビルド疎通確認 | 骨格完成 |
| Ph.2 | ORB実装 + processFrame動作確認 | 骨格完成 |
| Ph.3 | CameraX映像 + Canvas描画の疎通確認 | 骨格完成 |
| Ph.4 | SIFT・AKAZE追加、タブ切替 | 骨格完成 |
| Ph.5 | ParameterPanel リアルタイム反映 | 骨格完成 |
| Ph.6 | 座標スケーリング精度検証・パフォーマンスチューニング | 未着手 |
