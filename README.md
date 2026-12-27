# GameOfLifeOnCube

## 概要

![金属のキューブに、部屋の壁のライフゲームが映り込む (PC上での描画)](images/metal-cube.png)

部屋の壁で動くライフゲームが、金属のキューブに映り込みます。

メニューの一番下のアイコンで、従来の半透明のキューブに切り替えられます。

![Thumbnail](images/thumbnail.jpg)

## 操作方法

* ボタン A: 選択
* ボタン B: 決定
* ボタン C: キャンセル
* タッチ操作: キューブの回転

メニューは上から、再開、一時停止、配置し直し、モードの切り替えです。

## 動作環境

M5Core2 でのみ動作確認しています。

## ドキュメント

* [ビルドと書き込みの手順](docs/setup.md)
* [描画のしくみ](docs/rendering.md)

## 依存ライブラリ

* [m5stack/M5Core2](https://github.com/m5stack/M5Core2)
* [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX)
* [shapoco/shapo-gfx](https://github.com/shapoco/shapo-gfx)
