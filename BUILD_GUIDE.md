# Seeed XIAO BLE Trackball - Build & Flash Guide

## 前提条件

- ZMK リポジトリをクローン済み（`git clone -b main https://github.com/zmkfirmware/zmk.git`）
- west インストール済み：`pip install west`
- Zephyr SDK インストール済み
- USB ケーブル + XIAO BLE ボード

## クイックスタート

### 1. モジュール・シールド統合（確認）

リポジトリに以下ファイルが配置されていることを確認：

```
app/
├── modules/mx_trackball/
│   ├── mx8650.c              ✓
│   ├── CMakeLists.txt         ✓
│   ├── Kconfig                ✓
│   └── module.yml             ✓
├── boards/shields/seeed_xiao_trackball/
│   ├── seeed_xiao_trackball.overlay      ✓
│   ├── seeed_xiao_trackball.keymap       ✓
│   ├── seeed_xiao_trackball.conf         ✓
│   ├── seeed_xiao_trackball.zmk.yml      ✓
│   ├── Kconfig.defconfig                 ✓
│   ├── Kconfig.shield                    ✓
│   └── README.md                         ✓
├── devicetree/bindings/mx/
│   └── mx8650.yaml           ✓
└── prj.conf                   ✓（CONFIG_MX_TRACKBALL=y 追加済み）
```

### 2. ビルド

```bash
cd app

# モジュール・シールド付きでビルド（-- の後に CMake 引数を指定）
west build -b xiao_ble -- -DSHIELD=seeed_xiao_trackball

# 出力: build/zephyr/zmk.uf2
```

#### ビルドオプション詳細

```bash
west build -b <board> -- -DSHIELD=<shield_name>

-b xiao_ble                      # ターゲットボード（Seeed XIAO nRF52840）
-DSHIELD=seeed_xiao_trackball    # シールド（CMake 引数となるため -- の後に配置）
-d build/custom                  # ビルドディレクトリ（省略可）
--pristine                       # クリーンビルド
```

### 3. フラッシュ

#### 方法A：west flash（推奨）

```bash
cd app
west flash
```

USB が認識されていない場合は、XIAO を UF2 ブートローダーモードにして手動コピー：

```bash
# UF2 ブートローダー起動（リセットボタンダブルクリック or DFU 接続）
# → ファイルブラウザが起動し "XIAONRF52" ドライブが表示
# → build/zephyr/zmk.uf2 をドラッグ&ドロップ
```

#### 方法B：手動ファイルコピー

```bash
# ファイルエクスプローラ
cp build/zephyr/zmk.uf2 X:/  # X: = XIAONRF52 ドライブ
```

### 4. 動作確認

```bash
# シリアルログで起動確認
# ROM: c:\Program Files\puTTY (または minicom/screen)

# 期待される初期化メッセージ:
# [00:00:00.234,283] <inf> mx8650: MX8650 detected: Product=0xXX Revision=0xYY
# [00:00:00.235,107] <inf> mx8650: MX8650 initialized successfully
```

## トラブルシューティング

### 完全クリーンビルド

```bash
# ワークスペースルート（zmkfirmware）で実行
rm -rf build .west app/CMakeFiles

cd app
west init -l .
west update --fetch-opt=--filter=tree:0
west zephyr-export
west build -b xiao_ble -- -DSHIELD=seeed_xiao_trackball
```

**注意**: `.west` ディレクトリはワークスペースルート（zmkfirmware 直下）に作成されます。

### ビルドコマンドエラー: "source directory does not exist"
- **原因**: `--` を省略して `-DSHIELD=...` を直接指定した場合
- **解決**: `--` を west build の後に追加してから CMake 引数を指定
- **正しいコマンド**: `west build -b xiao_ble -- -DSHIELD=seeed_xiao_trackball`

### ビルドエラー: "can't find module mx_trackball"
- `app/modules/mx_trackball/module.yml` が存在するか確認
- ワークスペースルートでキャッシュをクリア: `rm -rf build .west`
- 再度：`cd app && west init -l . && west build -b xiao_ble -- -DSHIELD=seeed_xiao_trackball`

### ビルドエラー: "no device mx8650"
- デバイスツリー バインディングが見つかっていない可能性
- `app/devicetree/bindings/mx/mx8650.yaml` ファイル確認
- キャッシュクリア後、再ビルド

### ビルドエラー: "couldn't parse" in Kconfig
- `app/boards/shields/seeed_xiao_trackball/Kconfig.shield` 存在確認
- `app/boards/shields/seeed_xiao_trackball/Kconfig.defconfig` 構文確認
- `config SHIELD_SEEED_XIAO_TRACKBALL` ディレクティブが正しく定義されているか確認
- キャッシュ削除：`rm -rf build .west`

### デバイスツリーパースエラー
- `app/boards/shields/seeed_xiao_trackball/seeed_xiao_trackball.overlay` の構文確認
- 特に `&xiao_d` `&spi0` ノードの定義を確認
- キャッシュ削除後、再ビルド

### Shield が見つからない ("No shield named")
- `app/boards/shields/seeed_xiao_trackball/seeed_xiao_trackball.zmk.yml` が存在するか確認
- `app/boards/shields/seeed_xiao_trackball/Kconfig.shield` が存在するか確認
- ワークスペースキャッシュをクリア：`rm -rf .west`
- west を再初期化：`cd app && west init -l . && west update`

### フラッシュ後、ボードが反応しない
- ボード LED の点灯確認（電源ON状態か）
- シリアルログ確認（上記参照）
- UF2 ファイルが正しく転送されたか確認

### west コマンド未認識 ("west: unknown command")
- ワークスペース初期化を実行：`cd app && west init -l .`
- モジュール更新：`west update --fetch-opt=--filter=tree:0`
- Zephyr エクスポート：`west zephyr-export`

## ログレベル調整

`app/prj.conf` に追加：

```
# ドライバのログレベル
CONFIG_LOG_DEFAULT_LEVEL=3              # 0=NONE, 1=ERR, 2=WRN, 3=INF, 4=DBG
CONFIG_MX_TRACKBALL_LOG_LEVEL_DBG=y     # MX8650用デバッグログ
```

## 設定カスタマイズ

### SPI 周波数変更（遅いボードの場合）

`app/boards/shields/seeed_xiao_trackball/seeed_xiao_trackball.overlay`:

```dts
trackball: mx8650@0 {
    spi-max-frequency = <1000000>;  /* 1MHz に低下 */
};
```

### ボタン・レイヤー変更

`app/boards/shields/seeed_xiao_trackball/seeed_xiao_trackball.keymap`:

```dts
default_layer {
    bindings = <
        &mkp LCLK            /* 左クリック */
        &mkp RCLK            /* 右クリック */
        ...
        &kp A                /* 'A' キー */
    >;
};
```

## Docker ビルド（Linux/macOS/WSL）

```bash
docker run --rm \
  -e ZEPHYR_SDK_VERSION=0.15.3 \
  -e ZEPHYR_SDK_INSTALL_DIR=/opt/zephyr-sdk-0.15.3 \
  -e ZEPHYR_TOOLCHAIN_VARIANT=zephyr \
  -v "$PWD":/work -w /work \
  zmk-docker:4.1 \
  bash -lc "pip3 install jsonschema && \
    cd app && \
    west init -l . && \
    west update --fetch-opt=--filter=tree:0 && \
    west zephyr-export && \
    west build -b xiao_ble -- -DSHIELD=seeed_xiao_trackball"
```

## 参考リソース

- [ZMK Docs](https://zmk.dev)
- [Seeed XIAO nRF52840 Wiki](https://wiki.seeedstudio.com/XIAO_nRF52840_Getting_Started/)
- [Zephyr DTS Guide](https://docs.zephyrproject.org/latest/build/dts/index.html)
- [west build documentation](https://docs.zephyrproject.org/latest/develop/west/manifest.html)
- MX8650 / ADNS-2610 データシート

---

_Updated for ZMK v3.2+, Zephyr v4.1+, nRF SDK v0.15.3_