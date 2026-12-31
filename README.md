# cv_lab

OpenCV の画像処理を Android のカメラ映像にリアルタイムで適用し、スライダーでパラメーターを変えながら観察する実験用アプリ。
UI とカメラ制御は Kotlin、画像処理は C++（NDK + OpenCV）で実装している。

対応している処理: GaussianBlur / Canny / SIFT / ORB / AKAZE / OpticalFlow / HoughLines / HoughCircles / Morphology

- 環境構築とビルド: [docs/setup.md](docs/setup.md)
- 機能とパラメーター: [docs/specification.md](docs/specification.md)
- アーキテクチャ: [docs/architecture.md](docs/architecture.md)
- 設計判断: [docs/design_decisions.md](docs/design_decisions.md)
