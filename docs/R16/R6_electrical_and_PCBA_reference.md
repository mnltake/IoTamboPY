# AA2 SW-85S R6 — 拡張料金削減版（試作）
2026-12-18 / KiCad 10.0.8

## R6の変更
- C8: Samsung CL31A476MPHNNNE (C96123)、47uF 10V X5R ±20%、1206 Basic。KiCad標準 C_1206_3216Metric に交換。パッド中心はR5と同じ、幅のみ縮小。3V付近の実効容量・送信時の電圧低下・突入電流を要実測。
- SW1: XKB TS-1187A-B-A-B (C318884)、Basic、5.1x5.1mm、約1.5mm高さ。KiCad標準 SW_Push_1P1T_XKB_TS-1187A に変更し4ランドへの配線を修正。2端子NO接点を左右ランドペアで接続。ボタン高さがR5の4.3mmより低いためケース内操作を実物確認。シリーズ図面とKiCadライブラリを照合した机上検証。納入部品の向き/端子対をプレビュー・導通試験で確認する。
- Q1/Q2: Hongjiacheng HL2305 (C28646261)に試作変更。メーカー図の1=G, 2=S, 3=DはDMP2035U-7と同じ。VDS -12V、VGS ±12V、VGS=-1.8VでRDS(on) typ52/max90mΩ、VGS=-2.5Vでmax53mΩ。元のDMP2035Uの-1.8V最大62mΩより増加する。100mA仮定で2個合計18mVの抵抗降下（旧12.4mV）。定格・配置は本3V回路に対して机上適合、Preferred区分は第三者の部品一覧に基づく候補であり、JLCPCB注文画面では未確認。HL2305のゲート電荷、逆装/漏れ、突入、低温・終止電圧での送信、電源立上りを実機確認する。未適合時は同じランドのDMP2035U-7 (C110499)へ2個とも戻す。交換時はBOMのQ1/Q2とKiCad値を合わせる。43mAはメーカーの3.3V VCC給電時代表値でVDD低電圧給電時のピーク保証ではない。VSW最低2.1Vを送信中含め維持する。
- R1 200kΩ (C25811)、R2 330kΩ (C23137)：両Basic。並列124.5283kΩ、TI 60分推奨124.91kΩとの差-0.306%（抵抗値差であり時間誤差そのものではない）。周期要測定。R5 Low_Extendedで選択済みの値を回路図とPCBに反映。
- D1/D2、U1 PY32F002AF15P6TU、U2 TPL5110DDCR、その他回路とネット、全フットプリントの中心・回転は維持。送信回数、外付EEPROMなし。
- 手はんだ J2 XH7上差し、J5 1x5 2.54mm、J6 1x2 2.54mm、U3裸E220、BT1単3リード線付き2本用電池ボックス。各ランドと配線は残し、PCBA BOM/CPLから除外。J1 SMAは引き続きPCBA対象。J6短絡ピンはサービス時のみ装着。Hand_Assembly.csvは別途購入リスト（PCBAにアップロードしない）。
- 76×50mm、4層、厚さ1.6mm想定、SMA軸は基板長辺から8mm、SW-85S底配置を維持。基板ホルダーなし、固定穴なし、別体電池ボックス。実機寸法、蓋の閉まり、絶縁、RF適合は未確認。R5の電池配線：BT1上四角穴＋、下丸穴−、1.3mm穴・5.08mmピッチ。極性をテスター確認。

## 発注
Gerber ZIP、R6_BOM.csv、R6_CPL.csvを同じ版で使用。C8やSW1のランド変更のためR5 Gerberを流用しない。
- 36実装参照、19品種。5手はんだ参照除外。R5の注文表の拡張10品種からC8/SW1とJ2/J5/J6を除き、Q1/Q2がPreferredなら4品種（D1/D2, J1, U1, U2）。Economic PCBAで1品種$3と仮定：$30→$12（$18削減）、HL2305がExtendedなら$15（$15削減）。実際の注文額・在庫・区分・THT対応は要確認。
- CPL: mm、Top、Gerber/ドリルと同じ左下原点。J1だけ前回指定のJLCPCB実装角180°を維持（PCBランドは90°の元の形状で変更なし、CPLの部品ゼロ角度の補正）。実装プレビューでピン1/ボディ向きとランドが一致することを必ず確認。左右反転や物理回転ではない。
- 4層銅箔・1.6mm、外形76×50mm、L1-L2厚0.2104mm案継承。RF幅0.35mmは暫定、50Ω保証なし。ケース・認証対象アンテナ・JLCの製造条件を確認。SMAのはんだ・機構保持力も確認。試作のみ。

## 検査と未検証
ERC 0 errors/warnings、DRC 0 violations / 0 unconnected / 0 schematic parity issues（既定の除外チェックは報告書参照）。ゾーン再充填済み。41 footprints、ネットR5と同一、全パッド接続一致、663 tracks / 87 vias。PCBA BOM/CPL 36参照一致、外形/穴は維持。
電気的動作の実機試験なし。突入電流、逆装、逆給電、電源遮断、手動起動、DONE/AUXシーケンス、ID Flash書込み、SWD、電池低下、H/L断線しきい値、RF、ケース適合を確認してから量産。
E220は低電圧モード有効時にVDD pin15 2.1～3.6V給電。VCC pin10開放。一般の3.3V信号の外部注入不可。単3アルカリ/NiMH2本、14500等高電圧電池不可。フロート各現場端の接点へ10kΩ並列終端抵抗を接続する。閉=0、開=約VSW/2、断線=VSW、異常水位は0送信。電源断時J2外部機器を切断または高インピーダンス。
J5: SWCLK, SWDIO, GND, 3.3V IN, NRST。電池を外しJ6短絡、WCH-LinkE ARM CMSIS-DAPモード、PY32用書込アルゴリズムを使用。5V供給・電池同時給電不可。終了後J6短絡解除。書込み互換性は未実証。
過去R2～R4機構/電気資料は参考。R6 READMEとR6回路図・PCB・BOMを正本とする。

## 資料
HL2305メーカー図: https://datasheet.lcsc.com/datasheet/pdf/7be5d35984524c05529f9955eb221a93.pdf?productCode=C28646261
DMP2035Uメーカー資料: https://www.diodes.com/part/view/DMP2035U
HL2305 Preferred候補一覧（非公式）: https://lrks.github.io/jlcpcb-economic-parts/active.html
C8: https://jlcpcb.com/partdetail/97327-CL31A476MPHNNNE/C96123
C8メーカー: https://product.samsungsem.com/mlcc/CL31A476MPHNNN.do
SW1: https://jlcpcb.com/partdetail/C318884
SW1シリーズ図: https://datasheet.lcsc.com/lcsc/2002271432_XKB-Connectivity-TS-1187A-C-G-B_C318886.pdf
E220: https://dragon-torch.tech/rf-modules/lora/e220-900t22s-jp-r2/
TPL5110: https://www.ti.com/lit/ds/symlink/tpl5110.pdf
JLCPCB料金: https://jlcpcb.com/jp/help/article/pcb-assembly-price
