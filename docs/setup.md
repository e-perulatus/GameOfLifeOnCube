# ビルドと書き込みの手順

## 動作確認済みのバージョン

| 対象 | バージョン | 固定している場所 |
|---|---|---|
| PlatformIO Core | 6.2.0 | 固定していない (各自のPCに入っているもの) |
| platform espressif32 | 6.12.0 | `platformio.ini` |
| Arduino core for ESP32 | 2.0.17 | 上の platform が決める |
| コンパイラ | GCC 8.4.0 (esp-2021r2-patch5) | 上の platform が決める |
| M5Core2 | 0.1.5 (コミット f958999) | `platformio.ini` |
| LovyanGFX | 1.1.2 (コミット fa1e250) | `platformio.ini` |
| ShapoGFX | 1.35.0 | `platformio.ini` |

確認したのは、Linux上でこの組み合わせのビルドが通ることまでです。Core2実機では、半透明のキューブを2コアで描いていた版まで確認済みです (`draw` は27～28ms、25～26fps)。金属のキューブの版は計測待ちです。
部品はPlatformIOのレジストリからではなく、GitHubで配布されている同じバージョンのものを使いました。
ライブラリ3つは、`platformio.ini` でもGitHubから直接取得します。レジストリに古い版が見つからず、`UnknownPackageError` になることがあるためです。

以前の `platformio.ini` は `platform = espressif32` とだけ書いてあり、新しく環境を作ると最新版が入る状態でした。
最新版は Arduino core もコンパイラも世代が違うため、番号を固定しました。

## 手順

VS Code の PlatformIO 拡張では、下のコマンドの代わりに画面下の Build (✓) と Upload (→) を使えます。
コマンドは PlatformIO のターミナル (PlatformIO Core CLI) で実行します。

1. PlatformIO 自体を更新する

   ```
   pio upgrade
   pio --version
   ```

2. ビルドする。初回は、固定したバージョンのコンパイラとライブラリが自動で入る

   ```
   pio run
   ```

3. Core2 をUSBでつないで書き込む

   ```
   pio run -t upload
   ```

4. ログを見る場合

   ```
   pio device monitor
   ```

## 実機で確認するところ

- 画面左上に `fps: 25  draw: xx ms` と出る。`draw` は1コマの描画と転送にかかった時間で、40msまでなら毎秒25回を保てる
- 暗い部屋の中に金属のキューブがあり、壁のライフゲームが映り込んで動く。横縞、ちらつき、色の入れ替わり、三角形の欠けがない
- キューブを回しても、映り込む部屋は一緒に回らない
- 一番下のキューブのアイコンを選んで決定すると、宇宙の背景と半透明のキューブに切り替わり、もう一度決定すると戻る
- タッチでなぞるとキューブが回り、指を離すとゆっくり止まる
- ボタンAでアイコンを選び、Bで決定、Cで取り消せる

## うまくいかないとき

| 症状 | 試すこと |
|---|---|
| 以前のビルドの残りが疑わしい | プロジェクトの `.pio` フォルダーを消して、`pio run` をやり直す (自動で作り直される) |
| `UnknownPackageError` でライブラリが見つからない | `platformio.ini` の `lib_deps` が `https://github.com/` で始まる形か確かめる。取得には Git が必要なので、`git --version` が動くかも見る |
| `ShapoGFX requires C++17` | `platformio.ini` の `build_src_flags` があるか確かめる |
| `quaternionFilters.cpp` の `beta` でエラー | C++17 が M5Core2 にも掛かっている。`build_flags` ではなく `build_src_flags` に書く |
| `ILI9341_Defines.h` や `pixel.hpp` で `numeric constant` のエラー | `M5Core2.h` を ShapoGFX より先に読んでいる。`main.cpp` の `#include` の順を守る |
| `MAX88 is not captured` | `build_flags` の `-DSHAPOGFX3D_GOURAUD=0` があるか確かめる |
| 書き込み先のポートが見つからない | `pio device list` で確かめる。出ない場合は、データ通信用のUSBケーブルか、USBシリアルのドライバー (CP210x または CH9102) を確かめる |
| 画面に `Renderer: out of memory` | 内蔵メモリに、`Renderer.h` の `ArenaSize` の大きさの連続した空きがない。`setup()` で最初に確保しているか確かめる |
| 画面に `Room: out of PSRAM` | 外付けの PSRAM が使えていない。`platformio.ini` の `board` が `m5stack-core2` か確かめる |
| `draw` が40msを超える (描画の設定) | `GameOfLifeOnCube.h` の `CornerDivisions` を1にするか、`Room.h` の `FramesPerGeneration` を増やして、どちらが効くか試す |
| 起動しない、起動をくり返す | `platformio.ini` の `board_build.f_flash` の行を消して書き込み直す (フラッシュの読み出しが元の40MHzに戻る) |
| `draw` が40msを超える | `platformio.ini` に `board_build.flash_mode = qio` を足して試す (フラッシュを4本の線で読む。未計測) |

それでも進まない場合は、`pio run -v` の出力と `pio pkg list` の結果があると原因を調べやすくなります。
