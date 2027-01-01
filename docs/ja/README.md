<div align="center">

# ![blooqt](../blooqt.svg)

**QML を使わずに Blood で Qt Quick のインターフェースを構築。**

[ショーケースを試す](#showcase) · [アプリを作る](#first-app) · [ローカルで検証する](#checks) · [ライセンス](#licensing)

[English](../../README.md) | [العربية](../ar/README.md) | [বাংলা](../bn/README.md) | [Deutsch](../de/README.md) | [Español](../es/README.md) | [Français](../fr/README.md) | [हिन्दी](../hi/README.md)<br>
[Bahasa&nbsp;Indonesia](../id/README.md) | [**日本語**](README.md) | [한국어](../ko/README.md) | [Português&nbsp;do&nbsp;Brasil](../pt-BR/README.md) | [Русский](../ru/README.md) | [简体中文](../zh-Hans/README.md)

</div>

---

[Blood](https://blood-lang.org/) でタッチ、キーボード、マウスの操作に対応したインターフェースを構築し、Qt Quick で描画します。状態、ビュー、レイアウト、入力、トランジションは Blood で定義します。C++17 で実装したホストが描画コマンドを Qt のシーングラフに渡します。

**フェーズ 11 開発者向けプレビュー** · Apple シリコン · macOS 15+ · Ubuntu 24.04 x86-64 · Blood 0.0.28 · Qt 6.10.2

Ubuntu 24.04 x86-64 と macOS では、[CMake ビルドガイド](../phase11.md)を参照してください。以下のランチャーとギャラリーは macOS 用です。

[全 20 本のアプリを見る](../../showcase/README.md) · [操作ガイド動画を見る](../../showcase/media/tour.mp4) · [フレームワークガイドを読む](../../GUIDE.md) · [ベンチマークを確認する](../../bench/README.md) · [ロードマップ（英語）](../../ROADMAP.md) · [言語](../languages.md)

[![車内の空調操作パネル、オシロスコープ、ドット絵エディター、照明操作パネル、自動券売機など、20 本のアプリの画面](../../showcase/media/showcase-overview.png)](../../showcase/README.md)

<a name="showcase"></a>

## ショーケースを試す

まず Apple のコマンドラインツールをインストールしてください。初期設定スクリプトが Blood と Qt のツールチェーンをローカルキャッシュにダウンロードし、検証します。選択したアプリは初回起動時にランチャーがビルドします。

```sh
git clone https://github.com/wle8300/blooqt.git
cd blooqt/showcase
./bootstrap.sh
./Run.command
```

アプリを選んで **Present** をタップします。画面の上端から下にスワイプすると操作パネルが表示されます。ライブラリに戻るには Escape キーを押します。Room lighting を直接開くには `./Run.command --present 12` を実行してください。

各アプリはローカルデータを使います。たとえば、間取り図からキッチンの照明を調整したり、カフェで注文内容をカスタマイズしたり、映画館の座席を予約したりできます。ハードウェアの動作や取引はショーケース内でシミュレートします。これまでの動作テストは Apple シリコン搭載 Mac の macOS 環境で行っています。

<a name="first-app"></a>

## 最初のアプリをビルドする

リポジトリのルートディレクトリで作業を始めます。フレームワークとショーケースは別々の Blood ワークスペースで、それぞれ独自のビルドキャッシュを使います。ルートのワークスペースでは現在フェーズ 11 のバージョンを使用しています。同梱の計測データは、フェーズ 7 と 8 の Cabin の性能を比較したものです。ショーケースではさらに、ベクターグラフィックス、ジェスチャー処理、セッションデータの保存に対応しています。

```sh
./bootstrap.sh
./build.sh counter --dev
```

[カウンターのコード](../../examples/counter/app.blood)を編集して保存すると、ホットリロードを試せます。ダイヤルの連動、レイアウトの再利用、トランジションの実装は [Cabin](../../cabin/app.blood) を、対話的に操作できる波形の実装は [Signal Studio](../../examples/gallery/app.blood) を参照してください。

単独で動作するサンプル [Preferences](../../examples/preferences/app.blood) を `./build.sh preferences --dev` で起動します。プロファイル一覧をスクロールするか、**Studio** を検索します。このプロファイルを選び、音量スライダーをクリックして矢印キーで音量を調整します。スライダーを右クリックし、**Restore defaults** を選びます。Tab と Shift+Tab でコントロール間を移動できます。

オフスクリーンテストでは、Qt のアクセシビリティインターフェースを通じて各コントロールの名前、値、操作を確認します。VoiceOver など、OS 標準のスクリーンリーダーによる検証はまだ行っていません。

<a name="checks"></a>

## ローカルで検証する

リポジトリのルートで Cabin と Preferences の Blood ネイティブテストと Qt のオフスクリーン検証を実行し、付属の計測データからレポートを再生成します。

```sh
./build.sh cabin --test
./build.sh preferences --test
./bench/pooled.sh
```

[フェーズ 7 とフェーズ 8 の比較](../benchmark/pooled.md)では、Apple M1 上で 2 回の計測セッションを通じて、各ビルドで合計 39,168 フレームのアニメーションを計測しました。[計測方法と制約](../../bench/README.md)では、GPU のテールレイテンシ、ピクセル単位の比較、実行ごとのばらつきを説明しています。ショーケースの初期設定後、すべての操作フローを確認するスクリプト `./tests/rehearse.sh` を `showcase/` ディレクトリで実行してください。この検証には Metal へのアクセスが必要です。

<a name="licensing"></a>

## ライセンス

blooqt 独自のコードとドキュメントには [MIT ライセンス](../../LICENSE)が適用されます。Blood、Qt、およびその他のサードパーティ製コンポーネントには、それぞれのライセンスが引き続き適用されます。[サードパーティに関する通知](../../notices/)をご覧ください。

<!-- README.md sha256 6dd4996f633446c43d2123837cd7c2e342299214c49374b3a4f812fb52544819 -->
