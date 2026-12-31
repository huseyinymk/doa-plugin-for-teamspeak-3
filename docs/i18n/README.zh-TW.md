<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="最新版本" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>TeamSpeak 3 一直缺少的工具，都在這一個開放原始碼外掛裡：一次對許多人執行操作、保護你的頻道、封鎖與頻道工具、聊天紀錄、佈景主題等等。支援 29 種語言。</p>
</div>

<div align="center">
  <p><b>🌐 語言 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <b>繁體中文</b></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="頻道選單中的 DOA Plugin 項目"> <img src="../images/settings.png" width="500" alt="使用 Dark 佈景主題的設定視窗"></p>

---

<a id="get-started"></a>
## 開始使用

**系統需求：** Windows（64 位元）和 TeamSpeak 3 用戶端 3.6。

1. 從[發行頁面](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest)下載最新的 `.ts3_plugin` 檔案。
2. 雙擊該檔案，點擊 **Install**，然後對兩個提問都回答「是」。安裝任何外掛之前，TeamSpeak 都會這樣詢問。
3. 啟動 TeamSpeak。選單列中有 **DOA Plugin** 選單，在頻道或使用者上按右鍵時出現的選單裡也有。
4. 開啟 **DOA Plugin › 一般選項** 進行設定。語言、佈景主題和其他所有選項都在那裡。

> 你在伺服器上能做什麼，仍然取決於你在該伺服器上的權限。你無權進行的踢出、封鎖、移動或讀取，外掛也做不到。

---

<a id="features"></a>
## 功能（點擊展開）

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>批次操作</b></summary>

**伺服器上的所有人**

- **戳所有使用者**
- **向所有使用者傳訊息** — 較長的文字會拆成多則訊息
- **向所有使用者傳離線訊息** — 即使對方那時已經離開，之後也能讀到
- **向所有頻道傳訊息** — 依序進入每個頻道傳送你的訊息，再帶你回到原本的頻道
- **將所有使用者移到我的頻道**
- **將伺服器群組移到我的頻道** — 也可以移動所有不在該群組中的人
- **將所有使用者踢出各自的頻道**
- **從伺服器踢出所有使用者**
- **從伺服器封鎖所有使用者**
- **刪除所有頻道** — 只有輸入 `DELETE` 後才會執行

**單一頻道（在頻道上按右鍵）**

- **向頻道內所有使用者傳訊息**
- **戳頻道內所有使用者**
- **將使用者移到我的頻道**
- **將我頻道的使用者移到這裡**
- **將伺服器所有使用者移到這裡**
- **將選取的使用者移到這裡** — 先在伺服器樹狀圖中按住 Ctrl 或 Shift 選取多位使用者，也可以把他們一起拖曳過去。他們會立即被移動，不會先顯示清單
- **授予頻道內使用者發言權**
- **從頻道踢出使用者**
- **頻道封鎖使用者** — 為對方指派封鎖用的頻道群組，並將其移出頻道
- **從伺服器踢出使用者**
- **從伺服器封鎖使用者**

**一切由你掌控**

- **先看清楚會影響誰** — 每項針對使用者的操作都會先依頻道列出相關的人，並可搜尋。不想包含誰，取消勾選即可。你自己永遠不會出現在清單中
- **信任清單** — 清單中的使用者和群組不會受到任何批次操作影響，除非你主動勾選
- **復原上次批次封鎖**
- **復原刪除所有頻道**
- **取消執行中的操作**
- **防洗頻保護** — 逐一傳送指令，適合不允許一次傳送大量指令的伺服器

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>保護</b></summary>

- **防移動** — 有人移動你或把你踢出頻道時，自動帶你回來。誰可以移動你、可以移到哪些頻道，由你決定
- **禁止逗留** — 不讓別人待在你所在的頻道：將對方送回、踢出、只在你這邊靜音，或僅發出警告
- **防進入頻道** — 以同樣的方式保護你選擇的任何頻道，每個頻道都有自己的規則。一再回來的人可以踢出伺服器
- **垃圾訊息攔截器** — 隱藏空白、過長、重複、過於頻繁或含有封鎖字詞的戳擊和訊息
- **顯示已攔截的訊息** — 最近被隱藏的 50 則訊息仍然可以查看，更早的在「聊天紀錄」中
- **錄音提醒** — 有人開始錄音時通知你，還可以將你的麥克風靜音，直到對方停止錄音

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>通知</b></summary>

- **頻道通知** — 有人進入或離開你選擇的頻道時，用一行聊天文字、音效或 Windows 通知提醒你，還可以傳訊息給進入的人
- **好友通知** — 好友進入或離開你所在的伺服器時，以同樣的方式提醒你
- **好友** — 你的好友，附上備註和你上次見到他們的時間

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>頻道</b></summary>

- **重建已刪除的頻道** — 所有頻道都會在背景備份。被刪除的頻道可以連同設定、說明、權限和子頻道一起復原
- **立即備份此頻道**
- **有空位時加入** — 頻道已滿時，一有空位就立即進入
- **返回上一個頻道**
- **複製頻道名稱**
- **複製頻道說明** — 連同其中的格式代碼

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>使用者</b></summary>

- **尋找使用者** — 在所有已連線的伺服器上尋找使用者，用對方以前的名字也找得到。雙擊即可進入對方所在的頻道
- **暱稱紀錄** — 你看過某位使用者用過的所有名字，附上日期和伺服器
- **使用者備註** — 你為使用者寫的備註和標籤，只有你自己看得到
- **跟隨 / 取消跟隨** — 對方換到哪個頻道，你就跟到哪個頻道
- **傳送離線訊息**
- **依 UID 傳送離線訊息** — 適用於不在伺服器上的人
- **依 ID 新增/移除伺服器群組**
- **複製唯一 ID**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>封鎖清單管理員</b></summary>

- **搜尋與排序** — 依 IP 位址、名稱、唯一 ID、myTeamSpeak ID、原因或封鎖者
- **新增、修改和刪除封鎖** — 可以一次刪除多筆或全部封鎖
- **從歷史紀錄封鎖** — 封鎖已經離開伺服器的人
- **匯出與匯入** — 把封鎖轉移到另一台伺服器，或保留一份副本

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>聊天紀錄</b></summary>

- **保存你的訊息** — 把伺服器訊息、頻道訊息、私訊和戳擊儲存到你電腦上的資料庫中。記錄哪些伺服器、保留多少則訊息、保留多久，都由你決定
- **全文搜尋** — 還可以依使用者、伺服器、類型和日期搜尋，沒有連線也能使用
- **對話** — 依序顯示你與某人的所有私訊
- **匯出文字**、**匯出 HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>離開與自動回覆</b></summary>

- **自動設為離開** — 幾分鐘沒有使用鍵盤和滑鼠，或 Windows 鎖定時自動觸發。可以將你靜音並移到 AFK 頻道，等你回來後再全部恢復原狀
- **設定離開 / 返回** — 從選單或用快速鍵手動切換
- **自動回覆** — 用你設定的文字回覆私訊和戳擊，可以只在離開時回覆，也可以一律回覆

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>工具</b></summary>

- **連線紀錄** — 你連線過的所有伺服器，附上位址、你的暱稱和日期。雙擊即可重新連線
- **額外資訊** — 在 TeamSpeak 的資訊面板中顯示更多關於伺服器、頻道或使用者的資訊，顯示哪些由你選擇
- **事件記錄** — 即時顯示 TeamSpeak 向外掛回報的一切，並可篩選
- **Query 主控台** — 向你目前所在的伺服器傳送 ServerQuery 指令
- **踢掉舊連線** — 連線時移除你自己的舊連線（已逾時的，或來自另一台電腦的），並讓你用回原本的暱稱

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>佈景主題</b></summary>

- **Dark**、**Black** — 內建佈景主題，會改變整個 TeamSpeak 視窗的外觀
- **你自己的佈景主題** — 複製一個佈景主題並修改它的 25 種色彩，每次變更都能立即看到效果
- **Normal** — TeamSpeak 自身的外觀

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>一般</b></summary>

- **語言** — 支援 29 種語言。在你選擇其他語言之前，會跟隨 Windows 的語言
- **快速鍵** — 用於你最常用的操作，在 TeamSpeak 的 **Tools › Options › Hotkeys** 中設定
- **聊天指令** — `/doa help`、`/doa version`、`/doa cancel`、`/doa theme <name>`
- **備份設定**、**還原設定**
- **每天檢查一次新版本**

</details>

---

<a id="faq"></a>
## 常見問題

**某個操作沒有作用。**
很可能是你在該伺服器上沒有相應的權限。聊天視窗會顯示伺服器的回應。

**某個選單項目顯示無法使用。**
該部分發生錯誤並自行停用，讓 TeamSpeak 能繼續執行。重新啟動 TeamSpeak 即可再次使用，同時也請[回報問題](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)。

**如何變更語言？**
在 **DOA Plugin › 一般選項 › 語言** 中變更，不需要重新啟動。只有 TeamSpeak 快速鍵清單中的名稱要在重新啟動後才會改變。

**中文翻譯有不對的地方。**
請[回報給我們](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)。文字都在 [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n) 中，每種語言一個檔案。

**重建的頻道會恢復原本的密碼嗎？**
不會。TeamSpeak 不會把頻道密碼提供給外掛，因此會請你輸入一組新密碼。

**外掛會把我的資料傳送到別處嗎？**
不會。設定、聊天紀錄、你見過的使用者和頻道備份都是你電腦上的檔案，位於 `%APPDATA%\TS3Client\doa-plugin`。詳細資訊請參閱 [PRIVACY.md](../../PRIVACY.md)。

**有新版本時它會告訴我嗎？**
會。它會顯示新內容，如果你願意，還會自動安裝新版本。你可以在 **DOA Plugin › 一般選項 › 新版本** 中關閉此功能。

**如何移除？**
在 TeamSpeak 的 **Tools › Options › Addons** 中移除。你的資料會一直保留在上述資料夾中，直到你將其刪除。

---

## 從原始碼建置

你需要 Visual Studio 2022 或其 Build Tools（含 C++ 和 CMake）、PowerShell 7、已安裝的 TeamSpeak 3 用戶端，以及 TeamSpeak 所使用的 Qt 5.15.2。[aqtinstall](https://github.com/miurahr/aqtinstall) 可將 Qt 下載到正確的資料夾：

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

第一個建置指令會執行測試，第二個會將安裝套件產生到 `build\packages`。

| 資料夾 | 內容 |
|---|---|
| `plugins/doa_plugin` | 外掛及其單元測試 |
| `plugins/doa_testkit` | 操控真實的 TeamSpeak 用戶端進行端對端測試，僅供開發使用 |
| `plugins/hello_world` | 最小的外掛，可作為新外掛的範本 |
| `scripts` | 建置、安裝、測試、翻譯 |
| `third_party` | TeamSpeak 的外掛 SDK，以及放置 Qt 的位置 |

---

## 授權條款

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

採用 [GPL-3.0-only](../../LICENSE) 授權的自由軟體，不提供任何擔保。所用程式庫的授權：[THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## 法律聲明

### 1. 非 TeamSpeak 產品

DOA Plugin for TeamSpeak 3 並非由 TeamSpeak Systems GmbH 開發、認可或提供支援。TeamSpeak 是 TeamSpeak Systems GmbH 的商標。[商標](../../TRADEMARKS.md)

### 2. 不含 TeamSpeak 程式檔案

本儲存庫不包含 TeamSpeak 用戶端或伺服器。其中包含 TeamSpeak 公開的外掛 SDK，該 SDK 歸 TeamSpeak 所有，不在 DOA Plugin 授權條款的適用範圍內。

### 3. 不繞過任何限制

本外掛不會繞過伺服器的權限、封鎖、密碼或授權限制。

### 4. 你的責任

請遵守你所在伺服器的規則。踢出、封鎖和刪除頻道等針對許多人的操作，影響的是真實的人。本程式不提供任何擔保，使用風險由你自行承擔。[免責聲明](../../DISCLAIMER.md)

### 5. 隱私權

詳細資訊請參閱 [PRIVACY.md](../../PRIVACY.md)。
