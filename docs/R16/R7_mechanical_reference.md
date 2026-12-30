# AA2 SW-85S R7 — J2横出しコネクタ版（試作）
2026-12-18 / KiCad 10.0.8

## R7の変更
- J2をJST S7B-XH-A(LF)(SN)（C157916、横出し、2.5 mmピッチ、7極）に変更。XHP-7ハウジング対応。手実装を維持。
- PCB左上原点でJ2ピン1をX=32.0、Y=22.0 mmに移動。ピン2～7は+X方向2.5 mmピッチ。挿抜方向は基板に平行、+Y側（基板下辺）へ抜く。コネクタ外形幅19.9 mm。KiCad courtyard下端Y=31.7 mm、基板下端Y=50.0 mmまで約18.3 mm確保。X=27～52 mm、Y=31.7～50 mmを着脱用に空ける。はんだ付けパッドと基板上の信号配列は維持。
- 1 H-SIG、2 L-SIG、3 GND、4 VREF (=VSW)、5 SDA、6 SCL、7 SWIO (SWDIO_EXT)。
- 基板76×50 mm、4層、厚さ1.6 mm案、SMA軸Y=8 mm、他40部品のランド/中心/角度/ネットを維持。J2周辺のみ再配線、GNDは内層接続。既存基板リビジョンとはGerberを混用しない。
- 電池ボックスは基板に取り付けず、BT1のリード線（赤＋/黒－）接続を維持。着脱用領域に電池ボックスや配線を固定しない。必要ならリード線の余長を取り、蓋を開けて電池ボックスを持ち上げられるようにする。
- SW-85S有効寸法77.8×52.8×32.7 mm（メーカーのカタログ値）で基板を中心に置く仮定。基板端からケースまで片側約0.9/1.4 mm。コネクタ開口をケース壁へ向けず基板内部に配置。開口から基板端まで約18.3 mm（XHP-7ハウジング、電線曲げ・つかみしろを含む最終適合は未実測）。ケース内部ボス・固定方法・工具/指の逃げ・蓋・電池ボックスとの干渉は実物確認。基板を固定する穴は従来どおり設けていない。
- PCB/Gerber/回路図更新。PCBA用BOM/CPLはR6と同じ内容（J2は手実装につき含めない）。C8 1206、SW1 Basic候補、HL2305、D1/D2 ESD、PY32F002A、TPL5110・60分設計を維持。J5/J6/U3/BT1も手実装。
- 41 footprints、780 tracks、104 vias。ERC 0、DRC 0、未接続0、回路図との不一致0。除外チェックはPCB_DRC.txt参照。回路図ネットリスト・全PCBパッド接続はR6と一致。PCBA 36実装参照、19品種。J1 CPL 180°の補正は維持。

## JLCPCB投入
R7_Gerber.zip、R7_BOM.csv、R7_CPL.csvの同じ版3ファイル。Hand_Assembly.csvは別途手配用。R6の未検証事項と発注時の注意事項は同梱R6_electrical_and_PCBA_reference.mdを参照。SMA角度は発注プレビューで現物形状と照合。J2長配線に伴うI2C・外部入力ノイズ、電圧降下、ESDの動作は実機試験。PCB DRCは電気的適合やケース適合を保証しない。現物試作後に量産すること。
## 資料
- JST XH: https://www.jst-mfg.com/product/pdf/jpn/XH.pdf
- J2: https://jlcpcb.com/partdetail/JST-S7B_XH_A_LF_SN/C157916
- SW-85S: https://www.takachi-el.co.jp/assets/attachments/images/sw_catalog.pdf
