# Io田んぼPY (IoTamboPY)

単3乾電池2本で動作する、PY32F002A + E220-900T22S(JP) R2 のLoRa水位センサー。

## 現行版
- ハードウェア: AA2_SW85_R16（SW-85S、76 × 50 mm、2層）
- ファームウェア: R16 v5（2026-12-29、抵抗なしフロートスイッチ対応）
- 標準送信間隔: 60分（TPL5110）
- 電池電圧: mV（15バイトの既存通信形式を維持）

## ディレクトリ
| パス | 内容 |
|---|---|
| [firmware/](firmware/) | v5 のソース、CMSIS/HAL、VS Code のビルド・書込タスク、テスト |
| [hardware/R16/](hardware/R16/) | KiCad 回路図、PCB、シンボル・フットプリント |
| [manufacturing/R16/](manufacturing/R16/) | Gerber、BOM、CPL、手実装リスト |
| [tools/R16_ID_Setter/](tools/R16_ID_Setter/) | ID設定器 Arduino スケッチ |
| [docs/R16/](docs/R16/) | 回路図PDF、基板プレビュー、検査・過去改版の参考資料 |

## ファームウェアの開発
Windowsで arm-none-eabi-gcc、Python、pyOCD、WCH-LinkE を使用。
詳細は [firmware/README.md](firmware/README.md) と [基板の説明](hardware/R16/README_JP.md) を参照。
ハードウェア・製造データのリビジョンは揃えて利用すること。

## 初回移行
2026-12-30: 保存済みR16 KiCad/PCBAパッケージ、v5ファームウェア、回路図PDF、ID設定器を展開し登録。
ソースの動作変更は行っていない。抵抗なしでは開接点と断線を電気的に区別できない。
既存検査レポートは作成時点の資料であり、今回は移行作業として扱う。
