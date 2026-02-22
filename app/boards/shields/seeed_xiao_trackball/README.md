# Seeed XIAO Trackball Shield for ZMK

自作トラックボール用の ZMK ファームウェア実装（MX8650/ADNS-2610 光学センサー対応）。

## ハードウェア仕様

| 項目 | 値 |
|------|-----|
| MCU | Seeed XIAO nRF52840 (BLE対応) |
| センサー | MX8650 (ADNS-2610相当) |
| インターフェース | SPI (2MHz max) |
| ボタン | 12個 (GPIO直接接続) |
| トラッキング | 光学式, IRQ駆動 |

## ピン割当（既定値・カスタマイズ可）

### XIAO BLE GPIOs
```
D0-D11   : ボタン入力（&xiao_d 0..11）
D12      : SPI CS（オプション：自動制御）
D13      : センサー IRQ（割込み）
```

### SPI ピン（定義済み）
```
SCK  : D8  (xiao_d 8, SPI CLK)
MOSI : D10 (xiao_d 10, SPI MOSI)
MISO : D9  (xiao_d 9, SPI MISO)
```

## ファイル構成

```
app/
├── boards/shields/seeed_xiao_trackball/
│   ├── seeed_xiao_trackball.overlay    # DT オーバーレイ
│   ├── seeed_xiao_trackball.keymap     # キーマップサンプル
│   ├── Kconfig.defconfig
│   ├── Kconfig.shield
│   └── README.md
├── modules/mx_trackball/
│   ├── mx8650.c                       # ドライバ実装
│   ├── CMakeLists.txt
│   ├── Kconfig
│   └── module.yml
├── devicetree/bindings/mx/
│   └── mx8650.yaml                    # DT バインディング
└── prj.conf                            # ビルド設定
```

## ドライバ機能

- **ADNS-2610 互換** レジスタプロトコル実装
  - Product/Revision ID 検証
  - Motion, DX, DY レジスタ読み出し
  - 符号付き8ビット相対位置データ
 
- **IRQ 駆動** 高効率ポーリング
  - GPIO 割込み（FALLING エッジ）
  - k_work による遅延処理
  - SPI リード時のスレッド安全
 
- **ZMK Pointing 統合**
  - input_report_rel() 経由でマウス相対移動を報告
  - INPUT_REL_X, INPUT_REL_Y イベント
  - マウスボタン (MB1-MB5) キーマップ対応

## ビルド・フラッシュ

### 前提条件
```bash
# west 環境が整っている（ZMK リセットコマンドで確認）
cd app
west config manifest.path ..
west config manifest.branch main
west update
```

### ビルド
```bash
# Shield 付きでビルド
cd app
west build -b xiao_ble -S seeed_xiao_trackball

# または（全設定を明示）
west build -b xiao_ble -S seeed_xiao_trackball -d build/xiao_trackball
```

### フラッシュ
```bash
west flash
```

## トラブルシューティング

### SPI 通信エラー
- デバイスツリーの `&spi0` が有効か確認（overlay の `status = "okay"`）
- CS/IRQ GPIO ピンが正しくマッピングされているか確認
- `int-gpios` プロパティ名が DT バインディングと一致しているか確認

### IRQ が発火しない
- GPIO IRQ ピン（D13）と実際の配線を対応させる
- `GPIO_INT_EDGE_FALLING` か `GPIO_INT_EDGE_RISING` か確認

### センサーからデータが読めない
- 初期化ログ（`MX8650 detected: Product=...`）が出ているか確認
- SPI クロック周波数を下げる（`spi-max-frequency = <1000000>` とか）
- `west debug` でブレークポイント設定、受信バッファ確認

## カスタマイズ

### モーション感度調整
`app/modules/mx_trackball/mx8650.c` 内の `mx8650_report_event()` で DX/DY をスケーリング:
```c
input_report_rel(dev, INPUT_REL_X, dx * SCALE_X, false);
input_report_rel(dev, INPUT_REL_Y, dy * SCALE_Y, false);
```

### ボタン割当変更
`seeed_xiao_trackball.keymap` の `default_layer` ブロック内でキーバインディングを修正。

## 参考資料

- [MX8650 / ADNS-2610 レジスタマップ](データシート参照)
- [ZMK Documentation](https://zmk.dev)
- [Zephyr Device Tree](https://docs.zephyrproject.org/latest/build/dts)
- [Seeed XIAO nRF52840 pinout](https://wiki.seeedstudio.com/XIAO_nRF52840_Getting_Started/)
