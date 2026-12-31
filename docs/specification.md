# アプリ仕様書 — cv_lab

バージョン: 1.1  
作成日: 2026-05-16  
更新日: 2026-12-31  
対象端末: Google Pixel 7a

---

## 1. プロジェクト概要

OpenCV の画像処理を Android スマートフォンのカメラ映像に対してリアルタイムで実行し、スライダーでパラメーターを変えながら動作を観察・比較できるアプリ。

---

## 2. 機能要件

| ID  | 機能 | 詳細 |
|-----|------|------|
| F-1 | カメラプレビュー | バックカメラのリアルタイム映像をプレビュー表示 |
| F-2 | 処理結果のオーバーレイ | 出力タイプに応じて円・グレースケール画像・線をカメラ映像上に描画 |
| F-3 | 処理の切替 | 登録済みプラグインからタブで 1 つ選択 |
| F-4 | パラメーター調整 | 各プラグインのパラメーターをスライダーでリアルタイム変更 |
| F-5 | 統計情報表示 | 処理時間（ms）と件数、CPU の負荷を画面下部に表示 |

F-5 の件数は、KEYPOINTS では `Keypoints`、POINT_VECTORS では `Vectors` として表示する。OVERLAY_IMAGE では処理時間のみ表示する。

F-5 の2行目には、CPU の負荷を小さい文字で表示する（DD-22）。

- `CPU <n> ms/frame`: 1フレームの処理の間に、cv_lab のプロセスのすべてのスレッドが使った CPU の時間。OpenCV が複数のコアで並列に処理すると、1行目の処理時間より大きくなる。
- `process <n>%`: cv_lab のプロセスの CPU の使用率。1つのコアを 100% とし、1秒ごとに更新する。最初の1秒が経つまでは `--` を表示する。

---

## 3. プラグインとパラメーター

各プラグインは、呼び出す OpenCV の関数の引数のうち、表示する結果を変えるものを、すべてスライダーに出す（issue #23）。次の引数は、結果を変えないか、画像の端だけを変えるので、スライダーに出さない。

- 記述子だけに使う引数（ORB の `WTA_K`、AKAZE の `descriptor_type`・`descriptor_size`・`descriptor_channels`）。cv_lab は記述子を作らない。
- 画像の端の扱い（`borderType`、`borderValue`）と、構造要素の基準点（`anchor`）。
- 入出力の配列、マスク、`calcOpticalFlowPyrLK` の `flags`。

スライダーの範囲は、Pixel 7a の解析のフレーム（640×480 を目標にし、端末を縦に持つと 480×640 に回転する）で、結果の変化が見て分かる値に絞っている（issue #11）。

### GaussianBlur

`cv::GaussianBlur` で、フレームをぼかした画像を表示する。HoughLines と HoughCircles が前段で使うぼかしを、単独で試すためのプラグインである。

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| kernelWidth | 1 – 31 の奇数（スライダーは 2 刻み） | 9 |
| kernelHeight | 1 – 31 の奇数（スライダーは 2 刻み） | 9 |
| sigmaX | 0 – 10（0 はカーネルの大きさから決める） | 0 |
| sigmaY | 0 – 10（0 は sigmaX と同じ値を使う） | 0 |

### Canny

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| threshold1 | 0 – 300 | 50 |
| threshold2 | 0 – 300 | 150 |
| apertureSize | 3, 5, 7（スライダーは 2 刻み） | 3 |
| L2gradient | 0=L1, 1=L2 | 0 |

### SIFT

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| nFeatures（最大特徴点数） | 0 – 2000 | 500 |
| nOctaveLayers | 1 – 6 | 3 |
| contrastThreshold | 0.01 – 0.10 | 0.04 |
| edgeThreshold | 2 – 30 | 10 |
| sigma | 0.5 – 3.0 | 1.6 |
| enablePreciseUpscale | 0=false, 1=true | 0 |

### ORB

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| nFeatures | 50 – 2000 | 500 |
| scaleFactor | 1.1 – 2.0 | 1.2 |
| nLevels | 1 – 12 | 8 |
| edgeThreshold | 1 – 63 | 31 |
| fastThreshold | 1 – 60 | 20 |
| firstLevel | 0 – 2（作れる段の数より小さくする） | 0 |
| scoreType | 0=HARRIS_SCORE, 1=FAST_SCORE | 0 |
| patchSize | 7 – 63 | 31 |

ピラミッド最上段が 1px 未満になる組み合わせ（例: scaleFactor 2.0 と nLevels 12）では、段数を画像サイズに収まる数に自動で制限する。

### AKAZE

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| threshold | 0.0001 – 0.003 | 0.001 |
| nOctaves | 1 – 5 | 4 |
| nOctaveLayers | 1 – 6 | 4 |
| diffusivity | 0=PM_G1, 1=PM_G2, 2=WEICKERT, 3=CHARBONNIER | 1 |
| maxPoints | 0 – 2000（0 は上限なし） | 0 |

### HoughLines

前処理として GaussianBlur と Canny を適用する。前処理のパラメーターは、HoughLinesP のパラメーターの下に並ぶ。

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| rho | 1 – 5 | 1 |
| threshold | 10 – 200 | 80 |
| minLineLength | 10 – 300 | 50 |
| maxLineGap | 0 – 50 | 10 |
| theta（度） | 0.1 – 5 | 1 |
| blurKernelSize | 1 – 15 の奇数 | 5 |
| blurSigma | 0 – 5（0 はカーネルの大きさから決める） | 0 |
| cannyThreshold1 | 0 – 300 | 50 |
| cannyThreshold2 | 0 – 300 | 150 |
| cannyApertureSize | 3, 5, 7 | 3 |
| cannyL2gradient | 0=L1, 1=L2 | 0 |

### HoughCircles

前処理として GaussianBlur を適用する。前処理のパラメーターは、HoughCircles のパラメーターの下に並ぶ。検出した円は実寸で描画する。

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| dp | 1 – 3 | 1.5 |
| minDist | 10 – 300 | 50 |
| param1 | 50 – 300 | 100 |
| param2 | 10 – 100 | 30 |
| minRadius | 0 – 150 | 10 |
| maxRadius | 10 – 240 | 200 |
| method | 0=HOUGH_GRADIENT, 1=HOUGH_GRADIENT_ALT | 0 |
| blurKernelSize | 1 – 15 の奇数 | 9 |
| blurSigma | 0 – 5 | 2 |

minRadius が maxRadius より大きいときは、maxRadius を minRadius に合わせて検出する。method が HOUGH_GRADIENT_ALT のときは、param2 を 100 で割った値（0.1 – 1.0 の円らしさ）を OpenCV に渡す。

### OpticalFlow

Lucas-Kanade 法のオプティカルフロー（DD-21）。前のフレームで Shi-Tomasi のコーナー（`cv::goodFeaturesToTrack`）を検出し、各コーナーがいまのフレームでどこへ動いたかを `cv::calcOpticalFlowPyrLK` で求める。追跡できたコーナーごとに、前のフレームの位置から、動いた向きに矢印を描く。矢印の長さは、1フレームの間の動きに Arrow Scale を掛けたものである。

最初のフレーム、端末を回転した直後のフレーム、別のプラグインから切り替えた直後のフレームでは、比べる前のフレームがないので、矢印を出さない。

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| winSize | 5 – 41 | 21 |
| maxLevel | 0 – 5 | 3 |
| arrowScale | 1 – 20 | 5 |
| maxIterations | 1 – 50 | 30 |
| epsilon | 0.001 – 0.1 | 0.01 |
| minEigThreshold | 0.00001 – 0.001 | 0.0001 |
| maxCorners | 20 – 500 | 150 |
| qualityLevel | 0.001 – 0.1 | 0.01 |
| minDistance | 1 – 50 | 10 |
| blockSize | 2 – 15 | 3 |
| gradientSize | 1 – 7 の奇数 | 3 |
| useHarrisDetector | 0=Shi-Tomasi, 1=Harris | 0 |
| harrisK | 0.01 – 0.2 | 0.04 |

maxCorners から下は、前処理（goodFeaturesToTrack）のパラメーターである。

### Morphology

| パラメーター | 範囲 | デフォルト |
|-------------|------|---------|
| operation | 0=Erosion, 1=Dilation, 2=Opening, 3=Closing, 4=Gradient, 5=TopHat, 6=BlackHat | 4 |
| kernelShape | 0=RECT, 1=CROSS, 2=ELLIPSE | 2 |
| kernelWidth | 1 – 21 の奇数（スライダーは 2 刻み） | 5 |
| kernelHeight | 1 – 21 の奇数（スライダーは 2 刻み） | 5 |
| iterations | 1 – 5 | 1 |

---

## 4. 技術スタック

| レイヤー | 技術 |
|---------|------|
| UI / カメラ制御 | Kotlin + CameraX + Jetpack Compose |
| JNIブリッジ | JNI（C++ ↔ Kotlin） |
| 画像処理 | C++17 + OpenCV 4.x 系列 (NDK)。5.x 系列は使わない（DD-20） |
| ビルド | CMake 3.22+ + Android NDK + Gradle 8.7 |
| 状態管理 | ViewModel + StateFlow (MVVM) |
| 最低SDK | API 33（Android 13） |
| ABI | arm64-v8a のみ |

---

## 5. JNI インターフェース

```
init()
destroy()
listPlugins(): Array<String>
getPluginDefs(name: String): Array<String>   // "key|displayName|min|max|default|isInt|sliderStep"
selectPlugin(name: String)
setParameter(key: String, value: Float)
processFrame(yuvBytes: ByteArray, width: Int, height: Int, rotationDegrees: Int): ProcessOutput
```

`processFrame` は、`init` 前または `destroy` 後に呼ぶと `IllegalStateException`、処理中に C++ 例外が発生すると `RuntimeException` を投げる。
`ProcessOutput` の構造は `design_decisions.md` の DD-16 を参照。

---

## 6. 画面レイアウト

```
┌──────────────────────────────────────┐
│  [GaussianBlur] [Canny] [SIFT] …  →  │  ← ScrollableTabRow（登録順）
├──────────────────────────────────────┤
│                                      │
│   カメラプレビュー                   │
│   ＋ 処理結果のオーバーレイ(Canvas)  │
│                                      │
│   Keypoints: 342  |  18 ms           │  ← StatsBar（半透明）
│   CPU 45 ms/frame | process 160% (…) │
├──────────────────────────────────────┤
│  Max Features     ──●──────  500     │
│  Scale Factor     ─●───────  1.2000  │  ← ParameterPanel
│  ...                                 │
└──────────────────────────────────────┘
```

---

## 7. 非機能要件

| 要件 | 目標値 |
|------|-------|
| フレーム処理遅延 | 30ms以内（ORB基準） |
| スライダー反映遅延 | 次フレーム（~33ms）以内 |
| カメラ解像度 | 640×480（処理用） |
| 画面向き | 縦固定（portrait） |
