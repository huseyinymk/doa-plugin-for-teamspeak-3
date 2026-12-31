<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="最新リリース" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>TeamSpeak 3 に足りなかったツールを、1つのオープンソースプラグインにまとめました。大勢への一括操作、自分のチャンネルの保護、BANとチャンネルの管理ツール、チャットログ、テーマなど、機能は多彩です。29言語に対応しています。</p>
</div>

<div align="center">
  <p><b>🌐 言語 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <b>日本語</b> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="チャンネルのメニューに表示される DOA Plugin の項目"> <img src="../images/settings.png" width="500" alt="Dark テーマの設定ウィンドウ"></p>

---

<a id="get-started"></a>
## 導入方法

**動作環境：** Windows（64ビット）と TeamSpeak 3 クライアント 3.6

1. [リリースページ](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest)から最新の `.ts3_plugin` ファイルをダウンロードします。
2. ファイルをダブルクリックし、**Install** を押して、2つの質問にどちらも「はい」と答えます。この質問は、どのプラグインを入れるときにも TeamSpeak が表示するものです。
3. TeamSpeak を起動します。**DOA Plugin** メニューは、メニューバーと、チャンネルや人を右クリックしたときのメニューにあります。
4. **DOA Plugin › 全般オプション** を開いて設定します。言語やテーマをはじめ、すべての設定がここにあります。

> サーバーでできることは、これまでどおり、そのサーバーでの自分の権限によって決まります。許可されていないキック、BAN、移動、閲覧は、このプラグインを使ってもできません。

---

<a id="features"></a>
## 機能（クリックで展開）

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>一括操作</b></summary>

**サーバーの全員**

- **全クライアントをポーク**
- **全クライアントにメッセージ** — 長い文章は複数のメッセージに分けて送信します
- **全クライアントにオフラインメッセージ** — 相手がすでに退出していても、あとで読んでもらえます
- **全チャンネルにメッセージ** — すべてのチャンネルを回ってメッセージを書き込み、元のチャンネルに戻ります
- **全クライアントを自分のチャンネルに移動**
- **サーバーグループを自分のチャンネルに移動** — グループに入っていない人全員を移動することもできます
- **全クライアントをチャンネルからキック**
- **サーバーから全クライアントをキック**
- **サーバーの全クライアントをBAN**
- **全チャンネルを削除** — `DELETE` と入力したときだけ実行されます

**1つのチャンネル（右クリック）**

- **チャンネル内の全クライアントにメッセージ**
- **チャンネル内の全クライアントをポーク**
- **クライアントを自分のチャンネルに移動**
- **自分のチャンネルのクライアントをここに移動**
- **サーバーの全クライアントをここに移動**
- **選択したクライアントをここに移動** — 先にサーバーツリーで Ctrl または Shift を使って複数の人を選択します。まとめてドラッグしても移動できます。確認用の一覧は表示されず、すぐに移動します
- **チャンネル内のクライアントにトーク権限を付与**
- **チャンネルからクライアントをキック**
- **クライアントをチャンネルBAN** — BANされた人用のチャンネルグループを割り当て、チャンネルから退出させます
- **サーバーからクライアントをキック**
- **サーバーのクライアントをBAN**

**安心して使うために**

- **対象者を事前に確認** — 人に対する操作では、最初に対象者の一覧がチャンネル別に表示され、検索もできます。除外したい人はチェックを外してください。自分自身が一覧に入ることはありません
- **信頼リスト** — このリストに入れた人やグループは、自分でチェックを入れない限り、すべての一括操作の対象から外れます
- **直前の一括BANを元に戻す**
- **全チャンネルの削除を元に戻す**
- **実行中の操作をキャンセル**
- **フラッド保護** — コマンドを1つずつ送信します。一度に多くのコマンドを送れないサーバー向けです

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>保護</b></summary>

- **移動ブロック** — 誰かに移動されたり、チャンネルからキックされたりすると、元のチャンネルに戻します。自分を移動してよい人と、移動先として許可するチャンネルを選べます
- **居座りブロック** — 自分がいるチャンネルに他の人を入れません。元の場所に戻す、キックする、自分にだけ聞こえないようミュートする、警告だけする、のいずれかを選べます
- **チャンネル入室ブロック** — 選んだチャンネルを同じように守ります。ルールはチャンネルごとに設定できます。何度も戻ってくる人はサーバーからキックできます
- **スパムブロッカー** — 空のもの、長すぎるもの、同じ内容の繰り返し、頻繁すぎるもの、禁止ワードを含むものなど、迷惑なポークやメッセージを非表示にします
- **ブロックしたメッセージを表示** — 非表示にしたメッセージは直近の50件をあとから読めます。それより古いものは「チャットログ」にあります
- **録音アラート** — 誰かが録音を始めると知らせます。録音が終わるまで自分のマイクをミュートすることもできます

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>通知</b></summary>

- **チャンネル通知** — 選んだチャンネルに誰かが入室または退室すると、チャットの1行、サウンド、Windows の通知で知らせます。入室した人にメッセージを送ることもできます
- **フレンド通知** — 自分がいるサーバーにフレンドが来たときや、サーバーから退出したときに、同じように知らせます
- **フレンド** — フレンドの一覧です。ラベルと、最後に見かけた日時も表示します

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>チャンネル</b></summary>

- **削除したチャンネルを再作成** — すべてのチャンネルをバックグラウンドでバックアップします。削除されたチャンネルは、設定、説明、権限、サブチャンネルごと元に戻せます
- **このチャンネルを今すぐバックアップ**
- **空き待ち参加** — 満員のチャンネルに、空きができしだい入室します
- **直前のチャンネルに戻る**
- **チャンネル名をコピー**
- **チャンネルの説明をコピー** — 書式コードも含めてコピーします

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>クライアント</b></summary>

- **クライアントを検索** — 接続中のすべてのサーバーから人を探します。以前使っていた名前でも見つかります。ダブルクリックすると、その人のチャンネルに移動します
- **ニックネーム履歴** — これまでに見かけた相手の名前をすべて、日付とサーバーとともに表示します
- **クライアントのメモ** — 人ごとに自分用のメモとタグを付けられます。見えるのは自分だけです
- **フォロー / フォロー解除** — 相手がチャンネルを移るたびに、一緒に移動します
- **オフラインメッセージを送信**
- **UIDでオフラインメッセージを送信** — サーバーにいない人に送れます
- **IDでサーバーグループを追加/削除**
- **ユニークIDをコピー**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>BANリスト管理</b></summary>

- **検索と並べ替え** — IPアドレス、名前、ユニークID、myTeamSpeak ID、理由、BANした人を条件にできます
- **BANの追加、変更、削除** — 複数のBAN、またはすべてのBANを一度に削除できます
- **履歴からBAN** — すでにサーバーから退出した人をBANします
- **エクスポートとインポート** — BANを別のサーバーに移したり、控えとして保存したりできます

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>チャットログ</b></summary>

- **メッセージを保存** — サーバー、チャンネル、プライベートの各メッセージとポークを、自分のコンピューター上のデータベースに保存します。対象のサーバー、保存する件数と期間を選べます
- **全文検索** — 人、サーバー、種類、日付でも絞り込めます。サーバーに接続していなくても使えます
- **会話** — 1人の相手とのプライベートメッセージをすべて順番に表示します
- **テキストでエクスポート**、**HTMLでエクスポート**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>離席と自動返信</b></summary>

- **自動で離席** — キーボードとマウスを数分間使わなかったとき、または Windows がロックされたときに離席にします。ミュートやAFKチャンネルへの移動もでき、戻ってくるとすべて元に戻します
- **離席/復帰を切り替え** — メニューまたはホットキーで、手動で切り替えます
- **自動返信** — プライベートメッセージとポークに、自分で決めた文章で返信します。離席中だけにするか、常に返信するかを選べます

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>ツール</b></summary>

- **接続履歴** — これまでに接続したすべてのサーバーを、アドレス、自分のニックネーム、日付とともに表示します。ダブルクリックで再接続します
- **追加情報** — TeamSpeak の情報パネルに、サーバー、チャンネル、クライアントの情報を追加します。表示する項目は自分で選べます
- **イベントログ** — TeamSpeak がプラグインに知らせるすべてのイベントを、リアルタイムで表示します。フィルターも使えます
- **Queryコンソール** — いま接続しているサーバーに ServerQuery コマンドを送信します
- **以前の接続をキック** — 接続したときに、残っている自分の以前の接続（タイムアウトしたものや、別のコンピューターからのもの）を取り除き、ニックネームを取り戻します

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>テーマ</b></summary>

- **Dark**、**Black** — 組み込みのテーマです。TeamSpeak のウィンドウ全体の見た目が変わります
- **自分のテーマ** — テーマを複製して、25色を変更できます。変更はその場で画面に反映されます
- **Normal** — TeamSpeak 標準の見た目

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>全般</b></summary>

- **言語** — 29言語に対応しています。別の言語を選ぶまでは Windows の言語に合わせます
- **ホットキー** — よく使う操作に割り当てられます。TeamSpeak の **Tools › Options › Hotkeys** で設定します
- **チャットコマンド** — `/doa help`、`/doa version`、`/doa cancel`、`/doa theme <name>`
- **設定をバックアップ**、**設定を復元**
- **1 日 1 回、新しいバージョンを確認する**

</details>

---

<a id="faq"></a>
## よくある質問

**操作を実行できません。**
そのサーバーで必要な権限を持っていない可能性が高いです。サーバーからの応答はチャットに表示されます。

**メニュー項目に「使用できません」と表示されます。**
その機能でエラーが発生し、TeamSpeak が動き続けられるように自動で無効になりました。もう一度使うには TeamSpeak を再起動してください。あわせて、[不具合の報告](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)をお願いします。

**言語を変更するには？**
**DOA Plugin › 全般オプション › 言語** で変更します。再起動は不要です。TeamSpeak のホットキー一覧に表示される名前だけは、再起動後に変わります。

**日本語の表示におかしなところがあります。**
[報告](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)をお願いします。文章は [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n) にあり、言語ごとに1つのファイルになっています。

**再作成したチャンネルのパスワードも元に戻りますか？**
いいえ。TeamSpeak はチャンネルのパスワードをプラグインに渡さないため、新しいパスワードの入力を求められます。

**プラグインが自分のデータをどこかに送信することはありますか？**
いいえ。設定、チャットログ、見かけた人の記録、チャンネルのバックアップは、自分のコンピューターの `%APPDATA%\TS3Client\doa-plugin` にファイルとして保存されます。詳しくは [PRIVACY.md](../../PRIVACY.md) をご覧ください。

**新しいバージョンを知らせてくれますか？**
はい。新しくなった点を表示し、ご希望であれば新しいバージョンのインストールまで行います。この機能は **DOA Plugin › 全般オプション › 新しいバージョン** でオフにできます。

**プラグインを削除するには？**
TeamSpeak の **Tools › Options › Addons** で削除できます。データは、自分で消すまで上記のフォルダーに残ります。

---

## ソースからのビルド

Visual Studio 2022 またはその Build Tools（C++ と CMake を含む）、PowerShell 7、インストール済みの TeamSpeak 3 クライアント、そして TeamSpeak が使用しているバージョンの Qt 5.15.2 が必要です。[aqtinstall](https://github.com/miurahr/aqtinstall) を使うと、Qt を正しいフォルダーにダウンロードできます：

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

1つ目のビルドコマンドはテストを実行し、2つ目はインストーラーパッケージを `build\packages` に作成します。

| フォルダー | 内容 |
|---|---|
| `plugins/doa_plugin` | プラグイン本体と単体テスト |
| `plugins/doa_testkit` | エンドツーエンドテスト用に実際の TeamSpeak クライアントを操作（開発専用） |
| `plugins/hello_world` | 最小のプラグイン。新しいプラグインのひな形 |
| `scripts` | ビルド、インストール、テスト、翻訳 |
| `third_party` | TeamSpeak のプラグインSDKと、Qt の置き場所 |

---

## ライセンス

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

[GPL-3.0-only](../../LICENSE) ライセンスの自由ソフトウェアです。いかなる保証もありません。ライブラリのライセンス：[THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## 法的事項

### 1. TeamSpeak の製品ではありません

DOA Plugin for TeamSpeak 3 は、TeamSpeak Systems GmbH が制作、推奨、サポートするものではありません。TeamSpeak は TeamSpeak Systems GmbH の商標です。[商標](../../TRADEMARKS.md)

### 2. TeamSpeak のプログラムファイルは含まれません

このリポジトリに、TeamSpeak のクライアントやサーバーは含まれていません。TeamSpeak が公開しているプラグインSDKは含まれていますが、これは TeamSpeak に帰属し、DOA Plugin のライセンスの対象外です。

### 3. 制限の回避はしません

このプラグインは、サーバーの権限、BAN、パスワード、ライセンスの制限を回避しません。

### 4. 利用者の責任

利用するサーバーのルールを守ってください。キック、BAN、チャンネルの削除など、大勢を対象とする操作は、実在の人に影響します。このプログラムは無保証で提供されます。自己の責任で使用してください。[免責事項](../../DISCLAIMER.md)

### 5. プライバシー

詳しくは [PRIVACY.md](../../PRIVACY.md) をご覧ください。
