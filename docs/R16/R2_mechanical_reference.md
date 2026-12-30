# AA2 SW-85S R2 機構レビュー（発注不可）
2026-12-18 / KiCad 10.0.8
本版は寸法・部品配置の検討データ。回路図、ネット、配線、RF・取付穴、実装用BOM/CPL、Gerberは含めない。既存の単3×1 R7とは別設計。PCB DRCは配置した8点だけの結果であり、電気設計の検証ではない。

## R2 変更点
- 基板短辺51→50 mm、長辺76 mmを維持。電池ホルダーは2本一体型のみ、表面配置と筐体内の張り出しを許容。
- SMA軸位置、その他の部品位置、電気設計候補はR1を維持。

## 機構
- ケース SW-85S 外形85×60×40 mm。カタログ有効77.8×52.8×32.7 mmを保守的に採用（Web表は78.7×53.7×32.7 mm）。外形・有効矩形は同心仮定。ボス・段差・隅Rは未検証。
- PCB 76×50×1.6 mm、中心配置なら長さ方向の片側余裕0.9 mm、幅方向の片側余裕1.4 mm（有効77.8×52.8 mmで計算）。底面固定、蓋側に電池・J2・SW1・J5・J6。スペーサー3 mmは仮値。底面ボス・固定穴は現物採寸するまで未作成。
- 基板左上を(0,0)、右方向X、下方向Y。SMA軸はY=8.00 mm、左短辺から外向き。SMAのPCBランド、ケース穴高さ、軸の突出長は現物の寸法図が必要。
- 電池ホルダー領域 X=2～60.8, Y=18～50.8 mm、寸法参考BH-321-2P24。JLCPCB候補C9900249580（2本直列の表記）のランド図・寸法・在庫未確認。ユーザー指定により単3×2本用ホルダー1個を採用。単1本用2個の案は廃止。仮外形はPCB下辺から0.8 mmはみ出す。ケース有効幅端までの余裕は0.6 mm（矩形・中心配置仮定）。ホルダー本体のみの張り出しを許容し、端子・パッド・固定穴を基板外に出さない。実際のホルダー外形・端子位置により再配置する。ケース下部との干渉、電池着脱、配線・蓋との干渉を要確認。
- J2 B7B-XH-A(LF)(SN) C144398、垂直挿入。KiCad純正フットプリント、1番ピンX=43,Y=5。XHP-7ケーブルが適合。上に抜くためのワイヤ・指の逃げ要検証。
- 参考高さ: 3 mmスペーサー + 1.6 PCB + 16 mm電池込み想定 =20.6 mm、32.7 mm内で12.1 mm余裕。コネクタ嵌合高さ、電池突出、ボスは実測要。
- E220 26×16×3.15 mm、左RF側。実際のランド形状とRFのGND設計をメーカー図で検証するまで機構矩形のみ。E220以外はJLCPCBで実装する方針。SMAも部品候補確定後にランドを作る。

## 電気設計候補（未配線）
- PY32F002AF15P6TU TSSOP20 / C5292059 / 1.7–5.5 V仕様。E220 VDD pin15で給電しVCC pin10は開放。低電圧モード設定時2.1–3.6 V給電。信号は給電電圧と3.3 Vを超えてはならないため、直接接続方式の電池範囲を負荷時2.1～3.3 V以内に限定。新品電池・低温時の変動を含め要測定。1.5V系アルカリまたはNiMH想定。高電圧の一次リチウム電池や14500 Li-ionは使用しない。UART波形とロジック閾値を最低電圧で実測。
- TPL5110: VBATから常時給電、EN/ONE_SHOT=VBAT、DELAY/M_DRVに221kと287k並列=124.86kΩ。TI式では約3600s、部品誤差と実測を確認。手動SWでDELAY/M_DRVを一時VBATへ引き上げる。DRVはP-MOSの制御、DONEは立上りパルス。長時間放置、タイムアウト、初回起動を確認すること。
- DMP2035U-7（C110499）候補。VGS=-1.8VでRDS(on)規定。P-MOSのゲート抵抗、ソフトスタート、放電、突入電流、VSW立上り・MUX・POR要検討。電池逆装保護は未設計。VDD pin15付近100nF、バルク47–100uF候補、実効容量を確認。AUX 100nF推奨。送信完了(AUXとモジュール仕様を照合)後DONE、電源OFF。
- 1MΩ×2+100nFの電池測定はVSWから分圧して電源OFF時の逆給電と定常電流を避ける。ADC基準=VCCなので分圧比だけでは絶対電圧を測れない。VREFINT(1.2V公称、個体校正推奨)からVCCを算出するか併用して電圧計測。分圧RC=50ms、5時定数約250ms待機、ADCサンプル時間・リークを要検証。負荷印加時VSWを測るためVBATとの差に注意。
- H/L 両方: VSWから10k pullup、現場スイッチの接点に10k並列の終端抵抗。接点閉=0、開=約0.5VSW、断線=VSW。暫定判定0.25、0.75を境界、断線または矛盾時はwater=0。終端は基板側ではなく各フロート側に必要。外部サージ、ESD、長線フィルタを要設計。
- I2C PF0/PF1（AF12、内部RCクロック使用）、外部設定器は3.3V固定で駆動しない。VREF=VSW出力であり電源注入不可。GND共通。外部pullupは同一VSW、またはIoff対応の絶縁。ID書き込みモードではDONEを遅らせる仕様を検討。内部Flashの書換時電圧、消去単位、書換耐久、電源断保護要確認。
- SWDIO PA13、SWCLK PA14、NRSTをJ5へ。WCH-LinkE ARM CMSIS-DAPモード、PY32用Flashアルゴリズム必要（実機未確認）。常時電源が必要なのでJ6でVBAT-VSWを一時短絡するサービス案。電池・J2外部機器を外し、J5経由の3.3VはVBAT入力に供給。電流不足の場合は外部安定3.3Vを使用しLinkEの3V3を未接続とする。同時給電禁止、J6短絡は運用時禁止。電源逆流を実測。J5仮配列 1=SWCLK,2=SWDIO,3=GND,4=VBAT_SERVICE_3V3,5=NRST。WCH-LinkEとの実配線はピン名照合（5V禁止）。
- E220手はんだ、適合技適アンテナを使用。50Ω RF設計とGNDビア検討。SMA候補C7498154、穴・はんだ・突出長未確認。
- 回路図ERC未実施（回路図未作成）。PCB配置DRC 0件（ネット未定義のため未接続0という値に電気的意味はない）。

## 資料
- https://www.takachi-el.co.jp/assets/attachments/images/sw_catalog.pdf
- https://www.takachi-el.co.jp/products/SW
- https://www.takachi-el.co.jp/assets/attachments/images/SW-85S.pdf
- https://www.ti.com/lit/ds/symlink/tpl5110.pdf
- https://www.puyasemi.com/download_path/数据手册/MCU%20微处理器/PY32F002A_Datasheet_V0.2.pdf
- https://redmine.kw-chip.com/attachments/download/147/PY32F002A%20datasheet%20Rev0.6.pdf
- https://support.dragon-torch.tech/docs/lora/E220_ver.1.5/E220_ver.1.5_3/
- https://dragon-torch.tech/rf-modules/lora/e220-900t22s-jp-r2/
- https://jlcpcb.com/partdetail/JST-B7B_XH_A_LF_SN/C144398
- https://jlcpcb.com/partdetail/PY32F002AF15P6TU/C5292059
- https://jlcpcb.com/partdetail/C9900249580
- https://akizukidenshi.com/catalog/g/g110197/
- https://jlcpcb.com/partdetail/DiodesIncorporated-DMP2035U7/C110499
- https://jlcpcb.com/partdetail/Lian_XinTechnology-SMAKWE/C7498154
