# Io田んぼPY R16 Firmware v5（終端抵抗なしフロート・mV送信）
PY32F002AF15P6TU + E220-900T22S(JP) R2 + TPL5110 / Windows 11、VSCode、WCH-LinkE、USART1、Puya HAL

## 1. 開き方
1. ZIPを展開し、たとえば E:\IotanboPY\IoTamboPY_R16_Firmware_v5 に置く。
2. VSCodeの「ファイル」→「フォルダーを開く」で **IoTamboPY_R16_Firmware_v5** フォルダーを開く（.vscode、User、Libraries、toolsが見える階層）。
3. 推奨拡張機能 C/C++ と Task Buttons (spencerwmiles.vscode-task-buttons) をインストールする。Task Buttonsを入れるとステータスバーに Build / Flash / Bench / First setup / Clean が現れる。拡張なしでも Ctrl+Shift+B または「ターミナル→タスクの実行」で操作可能。
4. Buildを押す。GCC 10.3-2021.10の既存インストールを利用する。MSYS/makeは不要。Pythonが引数を直接渡すのでProgram Filesの空白にも対応する。HAL等の必要ファイルは同梱済みで、別途クローンは不要。
5. 出力は Build/release/app.elf, app.hex, app.bin, app.map。Buildターミナルで使用容量を確認する。

## 2. 書込み
既存環境の確認（PowerShell）：
```powershell
arm-none-eabi-gcc --version
py -3 -m pyocd list
py -3 -m pyocd list --targets | Select-String PY32F002A
```
パック未登録時のみ `py -3 -m pyocd pack install PY32F002Ax5`。
WCH-LinkEはARM CMSIS-DAPモード。COM番号は書き込みに使わない。

ボタン:
- Build: 通常運用版をビルドするだけ。
- Flash: 通常運用版のビルド→pyOCD書込み。
- Bench: DONEを出さない試験版をビルド→書込み。一度だけ測定・送信して停止。失敗時はエラーLEDを繰り返し点滅。
- First setup: E220設定を必ず一度書き込む試験版（DONEなし）。初回のみ使用し、終わったら通常版に戻す。同じ設定のまま再起動し続けない。
- Clean: ビルド生成物削除。

初回は電池を外し、J6を短絡して、安定した3.3Vの電源を使う。WCH-LinkEの3V3と別電源は同時接続しない。J5の向き、GND、SWDIO、SWCLK、NRSTを確認する。E220を載せる場合は適合アンテナを接続。書込み終了後は電源を落とし、J6を開放して電池運用に戻す。USBプローブの給電能力が不明なら独立した電流制限付き供給源を使う。
書込みコマンドはセクタ消去指定（チップ全消去はしない）。ID・送信回数用の最終4KiBをリンカで予約しているが、実際にIDが保持されるかは使用中のDFP/pyOCDで要試験。チップ消去ではIDと送信回数が初期値に戻る。プログラム更新前にはID・送信回数を控える。

コマンドで実行したいとき:
```powershell
py -3 tools/build.py build
py -3 tools/build.py flash
py -3 tools/build.py flash --profile bench
py -3 tools/build.py flash --profile commission
```
GCCが見つからない時は、GCCのbinフォルダーをPATHに追加してVSCodeを再起動するか、PowerShellから
```powershell
$env:ARM_TOOLCHAIN = 'C:\Program Files (x86)\GNU Arm Embedded Toolchain\10 2021.10\bin'
py -3 tools/build.py build
```
を実行する。C:\t\bin も自動探索する。

## 3. ピン配置（R16）
| ピン | 役割 |
|---|---|
| PA0 / PA1 | H / L 水位ADC |
| PA4 | 電池（VSW）ADC |
| PA2 / PA3 | USART1 TX / RX（AF1、9600 8N1） |
| PA5 / PA6 | E220 M0 / M1 |
| PB1 | E220 AUX入力 |
| PB0 | TPL5110 DONE（HIGHで電源遮断） |
| PB3 | LED（HIGH点灯） |
| PF0 / PF1 | I2C SDA / SCL（AF12） |
| PA13 / PA14 | SWD |

## 4. 起動処理
- PB3を80ms 1回点滅。
- 内蔵FlashからIDと累積送信回数を読む。未設定ならID=123、カウンター=0。
- 電池分圧の安定待ち250ms → ADC平均（8サンプル）→ 電圧・水位算出。
- I2CでID変更要求を600ms待つ（通信があれば応答待ち最大1秒追加）。変更時のみ内蔵Flashへ書き込む。
- E220設定モードで0x09と0x00～0x05を読み出す。低電圧動作を確認、異なる設定のみ不揮発書込み・再読出し。0x06/07は読み出せないため初回セットアップで強制書込み。Strict Mode（チェックサム等）を使っていないJP R2が前提。
- 設定コマンドごとにAUX確認→30ms待機→UART残留データを処理。読み出しは最大3回試行し、6バイト一括読出しが失敗したら0x00～0x05を1バイトずつ読出し。書込は再試行せず、照合必須。
- 通常送受信モード、固定宛先のデータをUART送信。AUXのLOW→HIGHを確認、1000msの余裕時間後にmode 3へ移行してAUX待ち。
- 送信完了判定後に電源電圧を再測定し、送信回数をFlashへ保存・照合してからPB3を80ms×2回点滅、DONEで電源遮断。通常版では失敗時もDONEを出し、成功点滅なし（カウンター保存失敗も含む）。ベンチ版では失敗原因をLEDで反復表示する。
- 60分間隔はTPL5110による。ソフトで1時間待たない。
- ゲートウェイからのACKはないので成功点滅はローカル送信完了判定。実際のRF終了・キャリアセンス・受信成功の保証ではない。RF測定でguard時間を検証する。

## 5. 設定・データ
E220: C0 00 08 ID_H ID_L 70 E1 00 C7 00 00、SF9/BW125、CH0（920.6MHz）、13dBm設定、ペイロード32B、固定宛先、RSSI有効。
初期送信IDは123 (0x007B)。宛先0x0000。
送信フォーマット（packed、15バイト：固定宛先3バイト＋ペイロード12バイト）。複数バイト値はリトルエンディアン、floatはIEEE754 binary32。
| オフセット | 型 | 項目 |
|---:|---|---|
|0|uint8_t|targetAdressH=0|
|1|uint8_t|targetAdressL=0|
|2|uint8_t|targetChannel=0|
|3|uint16_t|sensorID|
|5|uint16_t|water_level|
|7|uint16_t|bootCount|
|9|float|battery_mV（mV値。2800mVは2800.0f）|
|13|uint16_t|no_water_hours（常に0）|

v2 ZIPから送信フォーマット変更なし。v1等の旧形式ではフィールド配置が異なるため、Gatewayをv2以降の形式に合わせる。
例: ID123、水位50、初回カウント1、2800mV: 00 00 00 7B 00 32 00 01 00 00 00 2F 45 00 00

### 送信回数保存
- 内部では32bit累積数、無線上は下位16bit。最初の送信は1、65535の次は0（60分間隔では約7.48年で一周）。ID変更でリセットしない。
- 0x08004C00, 0x08004C80, 0x08004D00, 0x08004D80の4ページ（各128B、計512B）を順番に使う。ID領域0x08004E00/0x08004E80は別。記録にマジック値、累積数、反転値、CRC16を含む。
- 送信フレームには prospective count（保存済み回数+1）を入れる。ローカル送信完了判定後に保存し、再読み出し検証後にDONE。失敗した送信では加算保存しない。
- 送信後、保存までに電源断や低電圧・Flashエラーがあれば同じ番号が次回送信で再利用されうる。ACKがないためGateway受信回数とは一致を保証しない。
- カウンター書込みはRF停止後の推定VSW>=2200mVに限る（暫定閾値。低電圧でのFlash書込み安定性、BOR、電池劣化時の電源安定性を実機検証する）。E220設定・IDの変更は従来の3000mV条件を維持。
- 4ページ均等使用×10万回/ページでは40万回（1時間に1回なら約45.7年）の耐久回数換算。実機寿命の保証ではない。
I2Cアドレス0x42（7bit）。IDの有効範囲は1～65534（0はGW、FFFFはブロードキャスト用に除外）。

### 水位
v5の標準設定は終端抵抗なし。基板側10kΩプルアップは取り外さない。
フロート接点はJ2のHIGH-GND、LOW-GNDの間に接続する（無電圧接点、外部電源不要）。
下がっている時Close、上がっている時Openを前提とする。

| HIGH | LOW | water |
|---|---|---:|
|閉|閉|0|
|閉|開|50|
|開|開|100|
|開|閉|0（物理的に矛盾した状態）|

12bit ADC閾値（標準設定）：0～700=閉、3200～4095=開、その他=異常（water=0）。
終端抵抗なしでは断線も開と判定される。両配線が断線した場合やセンサーを外した場合は100となり得る。断線検出が必要なら下記の終端抵抗モードを使用する。
終端抵抗モードへ切り替える場合は User/app_config.h の FLOAT_EOL_ENABLED を 1 に変更し再ビルドする。各フロート接点に10kΩを並列接続する。閾値は従来の0～700=閉、1250～2800=開、その他=異常（water=0）。
いずれもADC閾値は暫定値。実機で確認する。

電池電圧は基板VSWであり、電池端子の直接測定値ではない。内部基準1.2V公称値による概算（資料1.17～1.23V）。量産前に実測較正を推奨。
暫定低電圧カットは推定VSW 2200mV。E220の設定変更およびID変更は推定VSW 3000mV以上に限る。閾値はデータシート保証値ではなく、安定3.3Vでのセットアップを意図した設計マージン。すでに設定済みなら3000mV未満でも送信可。E220送信中、実VDDが2.1Vを下回らないことを確認する。

## 6. I2C ID変更
初回試験では両側を安定した3.3Vで給電し、GND共通、SDA/SCLはオープンドレイン、R16基板のプルアップを使用。外部装置が無給電の基板へ電圧を注入しないようにする。J6バイパスを用いたBench版で、ターゲットをリセットして600msの受付時間を狙う（起動後約350msから）。examples/SetSensorID/SetSensorID.ino はESP32用のサンプル。ターゲットとマスターが共に給電されている状態でターゲットをリセットする。
コマンドは4バイト、STOP必須:
- 読出要求: A0 00 00 A0
- 書込み要求: A1 ID_H ID_L XOR（例124: A1 00 7C DD）
- 100ms程度後に4バイト読み出し: STATUS ID_H ID_L XOR
- STATUS=0成功、1不正、2電圧不足、3Flash書込み失敗。
- 1回の起動につき1要求。確認後は新しいIDでE220設定と送信を行う。I2Cの受付・応答は実機未検証。
内部Flashの0x08004E00/0x08004E80にCRC16+シーケンス番号つきで交互保存。消去・書込み途中の電源断で旧レコードが残ることを実機検証する。最終4KBはアプリから除外。

## 7. 検証状況
- R16のPin_net_mapとPY32F002A資料にてピン確認。
- E220T900JP-rev2.pdf の第5、9、10章でコマンド形式確認。
- 実際のPuya HALヘッダーおよび同梱したCソースに対するホストGCC構文・型チェック: PASS（通常、bench、commission）。
- tests/protocol_test.c: 新15バイトのバイナリフレーム、IEEE754 float、正常/異常水位、CRC16、カウンター記録形式・ロールオーバー・ページ循環: PASS。
- VSCode設定JSON、Python構文: PASS。
- この環境にはarm-none-eabi-gccがないため、v5のARM ELF最終リンク、実際の使用Flash/RAM容量、pyOCD書込み、実機動作は未検証。Win11の最初のBuildで容量を確認する。コード領域16KB、RAM3KB（スタック予約1KB）。
- 量産前に、起動LED、断線、電池低下時の動作、E220設定読戻し、Gatewayパケット長、送信中VDD、ID保持、RF終了、電源遮断の各試験が必要。
- SWDの変数 debug_id/debug_h/debug_l/debug_water/debug_mv/debug_vsw/debug_boot_count/debug_count_total/debug_result/debug_frame をベンチ版で調査可能。debug_result: 1送信処理完了、-1 ADC失敗、-2低電圧、-3 UART/設定失敗、-4送信失敗、-5送信完了後カウンター保存失敗。

## 8. v3の変更と試験記録
2026-12-29、R16のUART2デバッグ版にて受信成功（起動1回＋成功2回点滅）。
ユーザーのPPK2実測：2.4V、送信時約60mA、1動作31.30mC、待機40nA（測定誤差含む）。
60分間隔の概算平均8.73µA。これらはv2 UART2デバッグ版の実測であり、v3自体の測定ではない。
実機で有効だったコマンド間待機、読出し再試行、1バイトずつの読出しフォールバックを保持。
通信の各対策の寄与は未分離。RFガード1000ms、600ms I2C受付、送信フォーマット、設定値、Flash保存方式は変更しない。
水位異常は元のv2 ZIP仕様の0を維持（単独ファイル版に見られた255とは異なる）。
通常版とベンチ版で失敗時の動作のみ切替。通常版は失敗時もDONEを出す。ベンチ版はDONEなし、エラーを繰り返し点滅。起動1回、成功2回は共通。
通常版のエラーでも必ずDONE処理に到達するのはプログラムが正常に進行して故障判定が返る場合。ハードウェア停止などを監視する独立ウォッチドッグは未導入。

| ベンチ点滅数 | 内容 |
|---:|---|
|3|ADC測定失敗|
|4|低電圧停止|
|5|UART初期化失敗|
|6|設定モード移行/AUX異常|
|7|0x09読み出し失敗|
|8|Strict Mode未対応|
|9|設定変更に必要な電圧不足|
|10|低電圧モード設定・確認失敗|
|11|一括読出し段階（個別失敗は16～21）|
|12|設定書込・照合失敗|
|13|通常モード移行失敗|
|14|送信処理失敗|
|15|送信後カウンター保存失敗|
|16～21|0x00～0x05の個別読出し失敗|

SWD追加変数: debug_error_led, debug_e220_ext, debug_e220_current[6],
debug_reg_addr, debug_reg_len, debug_reg_reason, debug_reg_reply[11]。
読出し失敗原因は debug_reg_reason: 1=準備/AUX、2=UART送信、3=UART受信、4=応答形式不一致、5=応答後AUX。0=成功。
現場運用時はFlash（release）を使用し、Bench/First setupのまま設置しない。
PPK2で通常版の送信成功・設定失敗時の電源遮断を確認し、J6を開放してTPL5110の間欠動作を確認してから運用する。

## 9. v5変更点
- v3を基に作成。v4のV単位への変更は採用せず、電池電圧をfloatのmVで送信する。
- User/app_config.h の FLOAT_EOL_ENABLED=0 を標準設定とし、終端抵抗なしフロートに対応。
- E220設定・UART安定化・送信パケット15B・電源制御・保存処理はv3から変更しない。
- 終端抵抗なしモードと10kΩ付きモードの両方の水位判定をホストテストで確認。
- v5の実機ビルド・実機水位判定・消費電荷は未検証。

## 10. SDK
Puya HAL/CMSIS/起動ファイルは IOsetting/py32f0-template (https://github.com/IOsetting/py32f0-template) のPY32F002A向け必要部分を同梱。元の著作権・ライセンス表示を維持。リンカ、HAL設定ファイル、IRQファイルはR16用に変更。CMSISはApache-2.0、Puya HAL/deviceは各ファイルに記載のBSD-3-Clause。追加ライセンスは Libraries/LICENSES を参照。
