# アーキテクチャ設計書

---

## レイヤー構成図

```
Kotlin
  Compose UI
    MainScreen
    ├── PluginSelector      TabRow（プラグイン一覧から動的生成）
    ├── CameraPreview       CameraX + PreviewView
    ├── ProcessingOverlay   outputType に応じて円 / 画像 / 線を描画
    ├── StatsBar            件数・処理時間・CPU の負荷（DD-22）
    └── ParameterPanel      Slider × n（paramDefs から動的生成）
          │ collectAsStateWithLifecycle
          ▼
    MainViewModel（StateFlow<UiState>）
          │ IProcessorApi（テスト時はモック）
          ▼
    ProcessorJni            System.loadLibrary("cv_lab")
══════════ JNI 境界 ══════════
C++（libcv_lab.so）
    jni_bridge.cpp          型変換・例外変換・寿命管理のみ
          ▼
    ProcessorRegistry       プラグイン選択・排他制御・回転・時間計測
          ▼
    IProcessor
    ├── GaussianBlurProcessor / CannyProcessor
    ├── SIFTProcessor / ORBProcessor / AKAZEProcessor
    ├── OpticalFlowProcessor
    ├── MorphologyProcessor
    └── HoughLinesProcessor / HoughCirclesProcessor
          ▼
    OpenCV（core / imgproc / features2d / video）
```

`CameraPreview` のフレーム処理だけは、ViewModel を経由せず `ProcessorJni.processFrame` を直接呼ぶ。
結果は `MainViewModel.onFrameResult` に渡す。

---

## 出力タイプ

| 値 | OutputType | 描画 | プラグイン |
|----|------------|------|-----------|
| 0 | KEYPOINTS | 緑の円（`size` は直径） | SIFT, ORB, AKAZE, HoughCircles |
| 1 | OVERLAY_IMAGE | グレースケール画像 | GaussianBlur, Canny, Morphology |
| 2 | POINT_VECTORS | 黄色の線 | HoughLines, OpticalFlow |

プラグインの追加手順は `design_decisions.md` の DD-15 を参照。

---

## データフロー

### カメラフレーム処理（毎フレーム、CameraX 分析スレッド）

```
ImageAnalysis（YUV_420_888、640×480 を要求）
  ▼
CameraPreview.analyzeFrame()
  │  copyYPlane(): Y 平面のみ抽出し、行末パディングを除去
  ▼
ProcessorJni.processFrame(yuv, w, h, rotation)
  ▼
ProcessorRegistry::process_frame()
  │  cv::Mat でラップ → cv::rotate → current_->process(gray)
  ▼
jni_bridge.cpp: ProcessOutput を構築
  ▼
MainViewModel.onFrameResult()   StateFlow.update()
  ▼
ProcessingOverlay / StatsBar を再描画（メインスレッド）
```

処理が間に合わない場合、古いフレームは破棄される（`STRATEGY_KEEP_ONLY_LATEST`）。
処理中に例外が出た場合は、そのフレームだけを破棄する（DD-19）。

### パラメーター変更（メインスレッド）

```
Slider → ParameterPanel → MainViewModel.onParameterChanged()
  │  StateFlow 更新（即座に UI 反映）
  ▼
ProcessorJni.setParameter() → ProcessorRegistry::set_parameter()
  └  次に処理するフレームから反映
```

### 起動時・プラグイン切替

`MainViewModel.loadPlugins()` が `listPlugins()` と `getPluginDefs()` で一覧とパラメーター定義を取得し、先頭のプラグインを選択する。
切替時は、選択したプラグインのパラメーターをデフォルト値に戻す。

---

## スレッドモデル

| スレッド | 処理内容 |
|---------|---------|
| メインスレッド | UI 描画、`init` / `destroy`、`selectPlugin` / `setParameter` |
| CameraX 分析スレッド | `processFrame`、`onFrameResult` |
| OpenCV 内部 | 並列処理は OpenCV のスレッドプールに任せる |

ロックは 2 つある。

| ロック | 場所 | 守るもの |
|--------|------|---------|
| `g_lifetime_mutex` | `jni_bridge.cpp` | `g_registry` と `g_output_class` の寿命（DD-18） |
| `mutex_` | `ProcessorRegistry` | 選択中プラグインとパラメーター（DD-06） |

重い処理の実行中は、`setParameter` / `selectPlugin` / `destroy` がフレーム処理の完了を待つ。

---

## ファイル構成

```
cv_lab/
├── app/src/main/
│   ├── cpp/
│   │   ├── CMakeLists.txt
│   │   ├── jni_bridge.cpp
│   │   ├── i_processor.h             IProcessor / OutputType / ParamDef
│   │   ├── processor_registry.h/.cpp
│   │   └── plugins/                  プラグイン（1 処理 1 クラス）
│   └── java/com/hanzitong/cvlab/
│       ├── MainActivity.kt           パーミッション + JNI init/destroy
│       ├── jni/                      IProcessorApi / ProcessorJni / ProcessOutput
│       ├── viewmodel/                MainViewModel / UiState
│       └── ui/                       MainScreen / CameraPreview / ProcessingOverlay
│                                     ParameterPanel / PluginSelector / theme
├── app/src/test/                     Kotlin ユニットテスト（JVM）
├── app/src/androidTest/              JNI 統合テスト（端末）
├── tests/                            C++ テスト（ホスト Linux）
└── docs/
    └── skeleton/                     初期骨格のスナップショット（現行の実装とは異なる）
```
