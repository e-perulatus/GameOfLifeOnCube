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

## ライセンス

このアプリのソースコードは [MIT License](LICENSE) です。背景画像は含みません。

### 背景画像

従来のモードの背景には、NASAのスピッツァー宇宙望遠鏡が赤外線で撮影した北アメリカ星雲の画像
([PIA13844](https://www.nasa.gov/image-article/swirling-landscape-of-stars/)) の一部を使っています
(`src/GameOfLifeOnCube/Data/BackGround/`)。

クレジット: NASA/JPL-Caltech/L. Rebull (SSC/Caltech)

利用条件は [JPL Image Use Policy](https://jpl.nasa.gov/jpl-image-use-policy) に従います。NASA、JPL、Caltech がこのアプリを推奨しているという意味ではありません。

### 依存ライブラリ

ビルドのときに各リポジトリから取得します。このリポジトリには、ライブラリのコードを含めていません。

| ライブラリ | ライセンス |
|---|---|
| [m5stack/M5Core2](https://github.com/m5stack/M5Core2) | [MIT](https://github.com/m5stack/M5Core2/blob/f9589994bfc432119a9121f3f42f8a1ade7105f9/LICENSE)。`M5Timer` と `CommUtil` は LGPL 2.1 |
| [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX) | [BSD 2-Clause (FreeBSD)](https://github.com/lovyan03/LovyanGFX/blob/fa1e250bff49e933a5d2eeccd15dab0b8f5dfb02/license.txt)。Adafruit GFX などの表示を含む |
| [shapoco/shapo-gfx](https://github.com/shapoco/shapo-gfx) | [MIT](https://github.com/shapoco/shapo-gfx/blob/v1.35.0/LICENSE)。Adafruit GFX、LVGL、フォントなどの表示を含む |
| [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32) | [LGPL 2.1](https://github.com/espressif/arduino-esp32/blob/2.0.17/LICENSE.md) |

ビルドした `.bin` を配布するときは、上のライブラリも中に含まれるので、それぞれの著作権表示とライセンス文を添えてください。
LGPL の部分には、ライブラリを差し替えてビルドし直せるようにするための条件もあります。
