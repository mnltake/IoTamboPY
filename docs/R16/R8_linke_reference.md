# AA2 SW-85S R8 — WCH-LinkE直接差込版（試作）
2026-12-18 / KiCad 10.0.8

## 変更点
- J5を1×5オスから2×5メス、2.54 mmピッチの上差しTHTソケットに変更。0.64 mm角ピン対応の部品を選び、実物の列間隔・ピン長・接点深さを購入前に確認。ユーザー写真のWCH-LinkE R0-1v3に合わせた。手実装のまま。
- J5ピン1を基板左上からX=20.54,Y=26 mm、ピン2はX=18.00,Y=26 mm。行間2.54 mm。基板表（メス差し込み口側）で左列上から2 SWCLK,4 SWDIO,6 GND,8 3V3,10 5V(NC)、右列上から1 RX(NC),3 TX(NC),5 TDO(NC),7 TDI(NC),9 RST。シルクに端子名・1 RX・5V NCを表示。
- MCU側: SWCLK PA14(U1 pin3)、SWDIO PA13(U1 pin2)、RST PF2/NRST。3V3はBAT_RAW入力、GND共通。RX/TX/TDO/TDI/5Vは個別未接続、配線・ビアなし。5Vは電源に接続しない。逆挿し・ずらし挿し防止の物理キーはないため、WCH-LinkEのシルクとJ5のシルクを照合すること。
- 左下へ移動してJ2抜差しスペースとJ6の操作を維持。プレビュー黄色点線は本体占有の暫定クリアランス（15×21.5mm）、現物サイズではない。蓋を開けて垂直差込みする。外付け電池ボックスは必要に応じて移動し、スペースを空ける。
- 76×50 mm、4層、SMA位置、J2横向き、その他40部品位置・角度・ネット不変。回路図ネットリストとPCBの全ピン照合済み。PCBA対象36点、19品種。BOM/CPLはR7同内容。J2/J5/J6/U3/BT1は手実装。新しいGerberを使うこと。
- ERC 0、DRC 0、未接続0、回路図との不一致0。815 tracks / 107 vias。除外チェックは報告書参照。
## 書込み手順
1. 電池2本を外し、J2の外部配線を外す。USB未接続状態でJ6を短絡。
2. WCH-LinkEをARM CMSIS-DAP/SWDモードで使用。J5のシルクと実物表示に合わせ、上から差す。180度逆・1行ずれを避ける。初回は3.3V出力・GND・5V NCをテスターで確認。
3. USB接続して書込み。PY32F002A用フラッシュアルゴリズムが必要（例: 対応したKeil/pyOCD設定）。WCH-LinkEの汎用ARM SWD機能は資料上あり、PY32との書込み実機試験は未実施。低速100～500kHz程度から確認。3.3V出力電流、突入・電圧降下に注意。通常の5V書込み給電は禁止。
4. USBを外し、WCH-LinkEとJ6短絡を外す。その後電池を戻す。外部給電と電池を同時接続しない。
## 未検証事項
実物のソケット嵌合、ピンピッチ/長さ、本体・ケース・USBケーブル・電池ボックス干渉、3.3V電源能力、SWD波形、PF2/NRSTオプションバイト、PY32書込みツール適合、書込み・読出し・リセット動作は未実測。従来R7/R6の電気/RF/ケースの未検証事項は継承。基板固定穴は未作成。
## 資料
WCH-LinkE R0-1v3回路図（JP1） https://img.wch.cn/uploads/file/20230523/1684843869494238.pdf
WCH-LinkEマニュアル https://akizukidenshi.com/goodsaffix/WCH-LinkUserManual.pdf
秋月商品 https://akizukidenshi.com/catalog/g/g118065/
PY32F002A datasheet https://www.puyasemi.com/download_path/数据手册/MCU%20微处理器/PY32F002A_Datasheet_V0.2.pdf
