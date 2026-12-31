パズルRPG Dragon Sword 1 リメイク版作成実験 読み物 By m@3

This software includes code generated with the assistance of [Gemini & Grok], an AI developed by [Google & xAI].

スプライトの無い機種向けに作成したゲームです。過去にMSX1でMSX-BASICで作ったゲームを元にしています。重力のついたパネルを、出てくる敵を倒したり逃げたりしつつ、ゴールまで運んでください。

MSX1版は全体のプロトタイプとして作成したので今のところ他と画面が違ったりしてます。→寄せてみました。

何故かIPL起動実験の続き(実践編)になってます。

・[MSX1版](MSX1)/[X1版](X1)/[PC-8801版](PC8801)/[MZ-1500版](MZ1500)

z88dk(Ver. 2.4で検証)でコンパイルしてください。X1版/PC-8801版は直接.d88を生成するように修正しました。

もしMSX1版が起動しない場合はスロット2に入れてみてください。

・[FM77AV版](FM77AV)

gcc6809(4.3.6 branch)でコンパイルしてください。直接.d77を生成するように修正しました。IPLはinufuto氏のソースを参考にしています。

・[PC-9801版](PC9801)

OpenWatcom(Ver. 2.0で検証)でコンパイルしてください。直接.xdfを生成します。

・[FM TOWNS版](TOWNS)

OpenWatcom(Ver. 2.0で検証)でコンパイルしてください。直接.xdfを生成します。IPL版はうんづではキー入力に対応しません。IPLやキー入力はFreeTOWNSOS(CaptainYS氏作)を参考にしています。

・[X68000版](X68K)

elf2x68kでコンパイルしてください。直接.xdfを生成します。

・TEST 各種実験版

[FM77AVSCROLL](TEST/FM77AVSCROLL)　縦スクロールテスト

[FM77AVLLVM](TEST/FM77AVLLVM)　llvm-mc6809 FM77AVテスト

[MSX1LLVM](TEST/MSX1LLVM)　llvm-z80 MSX1テスト

[X68KLLVM](TEST/X68KLLVM)　llvm -m68k X68000テスト 要Ubuntuなどの-m68k対応clang-24 & gcc-m68k-linux-gnu & binutils-m68k-linux-gnu

[TOWNSLLVM](TEST/TOWNSLLVM)　llvmとTOWNS-gcc クロスコンパイル環境で作成してRUN386で実行するFM TOWNSテスト/試作の試作

[C64LLVM](TEST/C64LLVM)　llvm-cmosテスト C64 IMJKで上下左右。

[AMIGAGCC](TEST/AMIGAGCC)　amigaos-gccテスト AMIGA 直接.adfファイルを生成します。(要gadf.exe)

[MZ2500](TEST/MZ2500)　z88dk MZ-2500テスト

[PC9801GCC](TEST/PC9801GCC)　gcc-ia16 PC-9801テスト

[PC8801LLVM](TEST/PC8801LLVM)　llvm-z80 PC-8801テスト

[X1LLVM](TEST/X1LLVM)　llvm-z80 X1テスト

[TOWNSDJGPP](TEST/TOWNSDJGPP)　DJGPP　FM TOWNSテスト 要TOWNS-gcc クロスコンパイル環境

[TOWNSGCC16](TEST/TOWNSGCC16)　gcc-ia16 FM TOWNSテスト

[MZ1500LLVM](TEST/MZ1500LLVM)　llvm-z80 MZ-1500テスト

[MZ2500LLVM](TEST/MZ2500LLVM)　llvm-z80 MZ-2500テスト

[PC88VAGCC](TEST/PC88VAGCC)　gcc-ia16 PC-88VAテスト

各機種のcommon.hは共通です。外側で固有の処理をしています。

各機種には互換ROMやWebエミュレーターが出ていますのでそちらで試せます(場所は探してください)。実機での動作は未保証です。

画像を差し替える場合は8bit版は付属の各コンバータ(コンパイルしてください)でバイナリ生成後(ダミーでマスクデータを指定してください)、適当なツール(xxdやTOOLにあるBIN2HEADERなど)でCのchar型配列形式に変換してください。

16/32bit版はTOOLのBMPTOOLSのBMP298でバイナリ生成後(PC-98用ですが共通です)、やはりC形式に変換して下さい。(容量を稼ぐため8色にして一部削っています)

各コンバータの説明はコンバータのソースを参照してください。

Pyxel版もWebの方にあります。

↓WebMSXでMSX1版を実行

https://webmsx.org/cbios/?MACHINE=MSX1J&rom=https://github.com/mazone-ma3/PRJ_DS1/raw/refs/heads/main/MSX1/BIN/ds1.rom

↓PC-8801版のスクリーンショット画像

<img width="640" height="400" alt="ds1test" src="https://github.com/user-attachments/assets/6c9270ea-ff4c-40f0-b95b-c6be3b23b770" />
