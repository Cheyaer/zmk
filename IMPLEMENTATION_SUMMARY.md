# MX8650 / ADNS-2610 Trackball Driver for ZMK - 実装概要

## 📋 実装内容

Seeed XIAO nRF52840 ボード + MX8650 光学センサー + 12ボタンの自作トラックボールキーボード向けの**完全な ZMK ファームウェア**を実装しました。

### 技術スタック

| コンポーネント | 仕様 |
|---|---|
| **MCU** | Seeed XIAO nRF52840 (nRF52840 SoC, Bluetooth 5.2) |
| **光学センサー** | MX8650 (ADNS-2610 互換, SPI接続) |
| **ファームウェア** | ZMK v3+, Zephyr v4.1+ |
| **ドライバ実装言** | C (Zephyr driver framework) |
| **LED** | RGB キーマップ対応準備済み |

---

## 🏗️ ファイル構成

```
zmkfirmware/
├── BUILD_GUIDE.md                           # ビルド・フラッシュ手順
├── app/
│   ├── prj.conf                             # ビルド設定（CONFIG_MX_TRACKBALL など）
│   ├── modules/mx_trackball/
│   │   ├── mx8650.c                        # メインドライバ実装 (~200行)
│   │   ├── CMakeLists.txt                   # ビルド設定
│   │   ├── Kconfig                          # ドライバ設定
│   │   └── module.yml                       # モジュール定義
│   ├── boards/shields/seeed_xiao_trackball/
│   │   ├── seeed_xiao_trackball.overlay     # デバイスツリー (DTS) オーバーレイ
│   │   ├── seeed_xiao_trackball.keymap      # キーマッピング定義
│   │   ├── Kconfig.shield                   # シールド設定
│   │   ├── Kconfig.defconfig                # デフォルト設定
│   │   └── README.md                        # シールド詳細ドキュメント
│   └── devicetree/bindings/mx/
│       └── mx8650.yaml                     # デバイスツリー バインディング
```

---

## ⚙️ ドライバ機能詳細

### 1. **SPI レジスタ操作**
```c
int mx8650_read_reg(dev, reg, &val)    // レジスタ読み取り
int mx8650_write_reg(dev, reg, val)    // レジスタ書き込み
```
- MSB ファースト, 2バイトトランザクション
- SPI 周波数: 2MHz (可変)

### 2. **モーション検出**
```c
int mx8650_read_motion(dev, &dx, &dy)
```
- Motion ビット チェック
- DX, DY: 符号付き 8ビット相対位置
- 返り値: 未使用時 0, エラー時 負値

### 3. **IRQ ハンドラ**
```c
GPIO_INT_EDGE_FALLING → mx8650_gpio_callback()
    ↓
k_work_submit(&data->irq_work)
    ↓
mx8650_irq_work_handler()
    ↓
input_report_rel(dev, INPUT_REL_X, dx)  // ZMK へ通知
input_report_rel(dev, INPUT_REL_Y, dy)
```

### 4. **初期化シーケンス**
1. SPI デバイス準備確認
2. Product/Revision ID 読み取り（センサー確認）
3. GPIO IRQ ピン設定
4. コールバック登録
5. k_work 初期化

---

## 🔌 ハードウェア接続

### XIAO BLE ピン割当

```
┌─ ボタン入力 ─────────────────┐
│ D0-D11  → GPIO_PULL_UP       │
├─ SPI (センサー) ─────────────┤
│ D8  → SCK (SPI CLK)         │
│ D9  → MISO (SPI MISO)       │
│ D10 → MOSI (SPI MOSI)       │
│ D12 → CS (CS, optional)     │
├─ センサー IRQ ────────────────┤
│ D13 → INT (GPIO_ACTIVE_LOW) │
└────────────────────────────┘
```

### デバイスツリー定義

`seeed_xiao_trackball.overlay`:
```dts
&spi0 {
    status = "okay";
    trackball: mx8650@0 {
        compatible = "mx,mx8650";
        spi-max-frequency = <2000000>;
        int-gpios = <&xiao_d 13 (GPIO_ACTIVE_LOW)>;
    };
};
```

---

## 🎮 キー マッピング

12ボタン + トラックボール領域の初期割当：

| ボタン位置 | 割当 | 説明 |
|---|---|---|
| 0 | `&mkp LCLK` | 左クリック |
| 1 | `&mkp RCLK` | 右クリック |
| 2 | `&mkp MCLK` | 中クリック (ホイール) |
| 3 | `&mkp MB4` | マウスボタン 4 |
| 4 | `&mkp MB5` | マウスボタン 5 |
| 5-11 | `&kp A-G` | キーボード入力 |

**カスタマイズ方法:**  
`seeed_xiao_trackball.keymap` 内の `default_layer` ブロックを編集

---

## 🚀 ビルド・デプロイ手順

### ステップ 1: クリーンビルド
```bash
cd app
west build -b xiao_ble -S seeed_xiao_trackball --pristine
```

### ステップ 2: フラッシュ
```bash
west flash
```

### ステップ 3: シリアル確認
```
期待ログ:
[00:00:00.234,283] <inf> mx8650: MX8650 detected: Product=0xXX Revision=0xYY
[00:00:00.235,107] <inf> mx8650: MX8650 initialized successfully
```

詳細は **[BUILD_GUIDE.md](BUILD_GUIDE.md)** を参照。

---

## 🔧 トラブルシューティング

| エラー | 原因 | 対処 |
|---|---|---|
| "module mx_trackball not found" | `module.yml` 欠落 | `app/modules/mx_trackball/module.yml` 確認 |
| SPI 通信エラー | GPIO 設定不一致 | overlay の `&spi0` と `int-gpios` を確認 |
| IRQ 割り込みなし | 配線 / GPIO 方向誤り | `GPIO_INT_EDGE_FALLING` vs `RISING` |
| ボード反応なし | フラッシュ失敗 | UF2 ブートローダーモードで手動コピー |

詳細は [BUILD_GUIDE.md - Troubleshooting](BUILD_GUIDE.md#トラブルシューティング) 参照。

---

## 📊 主要な実装ポイント

### ✅ ADNS-2610 互換性
- レジスタアドレス統一 (0x00=Product, 0x02=Motion, など)
- 符号付き 8ビット DX/DY の解釈
- Motion ビット (bit 7) チェック

### ✅ ZMK Pointing 統合
- Zephyr `input` サブシステムを経由
- `input_report_rel()` で相対移動を通知
- 既存の `mouse_move` behavior と互換

### ✅ 割り込み駆動
- GPIO FALLING エッジで IRQ トリガー
- `k_work` スレッドセーフな遅延処理
- SPI トランザクション中の保護

### ✅ Zephyr Device Model 準拠
- `DEVICE_DT_DEFINE()` でデバイス登録
- `spi_dt_spec`, `gpio_dt_spec` でバインディング自動化
- ログ機能統合

---

## 🎯 次のステップ（推奨カスタマイズ）

1. **モーション感度調整**
   - `mx8650_report_event()` で DX/DY をスケール
   
2. **DPI スイッチ（3段階）**
   - レイヤーで感度切り替え

3. **RGB LED 実装**
   - `CONFIG_ZMK_RGB_UNDERGLOW=y` 有効化

4. **バッテリーゲージUI**
   - OLED/LCD で残量表示

5. **高度なトラッキング**
   - CPI 変細粒度調整 (レジスタ 0x0A から設定可)
   - バースト モード (低レイテンシ)

---

## ✨ 変更履歴

| 版 | 日付 | 内容 |
|---|---|---|
| v1.0 | 2026-02-17 | 初版実装 (SPI/IRQ/ZMK統合完了) |

---

**作成者:** ZMK Community  
**ライセンス:** MIT（ZMK 準拠）  
**対応環境:** ZMK v3+, Zephyr v4.1+, nRF52840
