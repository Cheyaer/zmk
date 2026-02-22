# MX8650 Trackball Sensor - MCU ピン接続ガイド

## Seeed XIAO nRF52840 ピンアウト

`
        USB
        |||
    5V  GND GND
    A0  3.3V D0
    A1  D1   D1
    A2  D2   D2
    A3  D3   D3
    A4  D4   D4
    A5  D5   D5
    A6  D6   D6
    A7  D7   D7
    A8  D8   D8 (SCK - SPI)
    A9  D9   D9 (MISO - SPI)
   A10  D10  D10 (MOSI - SPI)
   GND  D11  D12 (CS - Trackball)
   RST  D13  D13 (IRQ - Trackball)
`

## SPI インターフェース接続

| 信号 | XIAO ピン | MX8650 ピン | 用途 |
|------|----------|-------------|------|
| SCK  | D8       | CLK         | SPI クロック |
| MOSI | D10      | DIN/MOSI    | マスターアウト |
| MISO | D9       | DOUT/MISO   | マスターイン |
| CS   | D12      | CS/SS       | チップセレクト |

## インタラプト & 電源

| 信号 | XIAO ピン | MX8650 ピン | 用途 |
|------|----------|-------------|------|
| INT  | D13      | NAVI/IRQ    | 割り込み（FALLING） |
| VCC  | 3.3V     | VCC         | センサー電源 |
| GND  | GND      | GND         | グラウンド |

## ハードウェア接続図

\\\
Seeed XIAO nRF52840              MX8650 Trackball Sensor
┏━━━━━━━━━━━━━━━━━┓             ┏??????????????????????┓
┃ 3.3V ──────────→ VCC           ┃
┃ D8   (SCK) ────→ CLK           ┃
┃ D10  (MOSI)───→ DIN/MOSI       ┃
┃ D9   (MISO)←── DOUT/MISO       ┃
┃ D12  (CS) ─────→ CS/SS         ┃
┃ D13  (INT)←────+ NAVI/IRQ      ┃ (FALLING edge)
┃ GND ────────────→ GND          ┃
┗━━━━━━━━━━━━━━━━━┛             ┗??????????????????????┛
\\\

## ボタンピン割り当て（D0～D11）

12個のボタンがXIAO の以下のデジタルピンに接続：

\\\
D0  - Button 0
D1  - Button 1
D2  - Button 2
D3  - Button 3
D4  - Button 4
D5  - Button 5
D6  - Button 6
D7  - Button 7
D8  - (SPI SCK - 使用不可)
D9  - (SPI MISO - 使用不可)
D10 - (SPI MOSI - 使用不可)
D11 - Button 11
\\\

※ D8, D9, D10 は SPI で使用しているため、ボタンには割り当てできません。

## デバイスツリー設定

\\\dts
&spi0 {
    status = \"okay\";
    cs-gpios = <&xiao_d 12 (GPIO_ACTIVE_LOW)>;

    trackball: mx8650@0 {
        compatible = \"mx,mx8650\";
        reg = <0>;
        spi-max-frequency = <2000000>;
        int-gpios = <&xiao_d 13 (GPIO_ACTIVE_LOW)>;
    };
};
\\\

## 配線チェックリスト

- [ ] **3.3V** → MX8650 VCC
- [ ] **GND** → MX8650 GND (複数接続推奨)
- [ ] **D8 (SCK)** → MX8650 CLK
- [ ] **D9 (MISO)** → MX8650 DOUT/MISO
- [ ] **D10 (MOSI)** → MX8650 DIN/MOSI
- [ ] **D12 (CS)** → MX8650 CS/SS
- [ ] **D13 (INT)** → MX8650 NAVI/IRQ
- [ ] **D0～D7, D11** → 12本のボタン (GND または VCC)

## 重要な注意事項

1. **電圧**: 3.3V のみ対応（5V は厳禁）
2. **SPI速度**: デフォルト 2MHz（MX8650仕様）
3. **グラウンド**: 複数ポイント接続でノイズ低減
4. **インタラプト**: D13 は FALLING エッジで動作
5. **配線**: SPI信号は可能な限り短く配線

## カスタマイズ例

別のボタンピンを使用したい場合（例：A0パッドをボタンに）は、\seeed_xiao_trackball.overlay\ の \kscan0\ セクションで:

\\\dts
input-gpios = <&xiao_d 0 ...>, <&xiao_d 1 ...>, ..., <&xiao_a 0 ...>;
\\\

ただし SPI 用 D8/D9/D10 と Trackball 用 D12/D13 は固定です。
