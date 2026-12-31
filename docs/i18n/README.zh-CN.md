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
  <p>TeamSpeak 3 一直缺少的工具，都在这一个开源插件里：对多人批量操作、保护你的频道、封禁和频道工具、聊天记录、主题等等。支持 29 种语言。</p>
</div>

<div align="center">
  <p><b>🌐 语言 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <b>简体中文</b> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="频道菜单中的 DOA Plugin 菜单项"> <img src="../images/settings.png" width="500" alt="使用 Dark 主题的设置窗口"></p>

---

<a id="get-started"></a>
## 快速开始

**系统要求：** Windows（64 位）和 TeamSpeak 3 客户端 3.6。

1. 从[发布页面](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest)下载最新的 `.ts3_plugin` 文件。
2. 双击该文件，点击 **Install**，然后对两个提问都选择“是”。安装任何插件之前，TeamSpeak 都会这样询问。
3. 启动 TeamSpeak。菜单栏中有 **DOA Plugin** 菜单，右键点击频道或用户时弹出的菜单里也有。
4. 打开 **DOA Plugin › 常规选项** 进行设置。语言、主题和其他所有选项都在那里。

> 你在服务器上能做什么，仍然取决于你在该服务器上的权限。你无权进行的踢出、封禁、移动或读取，插件也做不到。

---

<a id="features"></a>
## 功能（点击展开）

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>批量操作</b></summary>

**服务器上的所有人**

- **戳所有用户**
- **向所有用户发消息** — 较长的文字会拆分成多条消息
- **向所有用户发离线消息** — 即使对方那时已经离开，之后也能读到
- **向所有频道发消息** — 依次进入每个频道发送你的消息，然后带你回到原来的频道
- **将所有用户移到我的频道**
- **将服务器组移到我的频道** — 也可以移动所有不在该组中的人
- **将所有用户踢出各自频道**
- **从服务器踢出所有用户**
- **从服务器封禁所有用户**
- **删除所有频道** — 只有输入 `DELETE` 后才会执行

**单个频道（右键点击频道）**

- **向频道内所有用户发消息**
- **戳频道内所有用户**
- **将用户移到我的频道**
- **将我频道的用户移到此处**
- **将服务器所有用户移到此处**
- **将所选用户移到此处** — 先在服务器树中按住 Ctrl 或 Shift 选中多个用户，也可以把他们一起拖过去。他们会立即被移动，不会先显示列表
- **授予频道内用户发言权**
- **从频道踢出用户**
- **频道封禁用户** — 为其分配封禁用的频道组，并将其移出频道
- **从服务器踢出用户**
- **从服务器封禁用户**

**一切由你掌控**

- **先看清会影响谁** — 每项针对用户的操作都会先按频道列出相关的人，并支持搜索。不想包含谁，取消勾选即可。你自己永远不会出现在列表中
- **信任列表** — 列表中的用户和组不会受到任何批量操作的影响，除非你主动勾选
- **撤销上次批量封禁**
- **撤销删除所有频道**
- **取消正在运行的操作**
- **防刷屏保护** — 逐条发送命令，适合不允许一次发送大量命令的服务器

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>保护</b></summary>

- **防移动** — 有人移动你或把你踢出频道时，自动带你回来。谁可以移动你、可以移到哪些频道，由你决定
- **禁止逗留** — 不让别人待在你所在的频道：将其送回、踢出、仅在你这边静音，或只发出警告
- **防进入频道** — 以同样的方式保护你选择的任意频道，每个频道都有自己的规则。反复回来的人可以踢出服务器
- **垃圾拦截器** — 隐藏空白、过长、重复、过于频繁或含有屏蔽词的戳一戳和消息
- **显示已拦截的消息** — 最近被隐藏的 50 条消息仍然可以查看，更早的在“聊天记录”中
- **录音提醒** — 有人开始录音时通知你，还可以将你的麦克风静音，直到对方停止录音

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>通知</b></summary>

- **频道通知** — 有人进入或离开你选择的频道时，用一行聊天文字、声音或 Windows 通知提醒你，还可以向进入的人发送消息
- **好友通知** — 好友进入或离开你所在的服务器时，以同样的方式提醒你
- **好友** — 你的好友，附带备注和你上次见到他们的时间

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>频道</b></summary>

- **重建已删除的频道** — 所有频道都会在后台备份。被删除的频道可以连同设置、描述、权限和子频道一起恢复
- **立即备份此频道**
- **有空位时加入** — 频道已满时，一有空位就立即进入
- **返回上一个频道**
- **复制频道名称**
- **复制频道描述** — 连同其中的格式代码

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>用户</b></summary>

- **查找用户** — 在所有已连接的服务器上查找用户，用对方以前的名字也能找到。双击即可进入对方所在的频道
- **昵称历史** — 你见过某位用户用过的所有名字，附带日期和服务器
- **用户备注** — 你为用户写的备注和标签，只有你自己能看到
- **跟随 / 取消跟随** — 对方换到哪个频道，你就跟到哪个频道
- **发送离线消息**
- **按 UID 发送离线消息** — 适用于不在服务器上的人
- **按 ID 添加/移除服务器组**
- **复制唯一 ID**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>封禁列表管理器</b></summary>

- **搜索和排序** — 按 IP 地址、名称、唯一 ID、myTeamSpeak ID、原因或封禁者
- **添加、修改和删除封禁** — 可以一次删除多条或全部封禁
- **从历史记录封禁** — 封禁已经离开服务器的人
- **导出和导入** — 把封禁转移到另一台服务器，或保留一份副本

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>聊天记录</b></summary>

- **保存你的消息** — 把服务器消息、频道消息、私信和戳一戳保存到你电脑上的数据库中。记录哪些服务器、保留多少条消息、保留多久，都由你决定
- **全文搜索** — 还可以按用户、服务器、类型和日期搜索，不连接服务器也能用
- **对话** — 按顺序显示你与某人的所有私信
- **导出文本**、**导出 HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>离开与自动回复</b></summary>

- **自动设为离开** — 几分钟没有使用键盘和鼠标，或 Windows 锁定时自动触发。可以将你静音并移到 AFK 频道，等你回来后再全部恢复原样
- **设置离开 / 返回** — 通过菜单或热键手动切换
- **自动回复** — 用你设定的文字回复私信和戳一戳，可以仅在离开时回复，也可以始终回复

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>工具</b></summary>

- **连接历史** — 你连接过的所有服务器，附带地址、你的昵称和日期。双击即可重新连接
- **额外信息** — 在 TeamSpeak 的信息面板中显示更多关于服务器、频道或用户的信息，显示哪些由你选择
- **事件日志** — 实时显示 TeamSpeak 向插件报告的一切，并支持筛选
- **Query 控制台** — 向你当前所在的服务器发送 ServerQuery 命令
- **踢掉旧连接** — 连接时移除你自己的旧连接（已超时的，或来自另一台电脑的），并让你用回原来的昵称

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>主题</b></summary>

- **Dark**、**Black** — 内置主题，会改变整个 TeamSpeak 窗口的外观
- **你自己的主题** — 复制一个主题并修改它的 25 种颜色，每次改动都能立即看到效果
- **Normal** — TeamSpeak 自带外观

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>常规</b></summary>

- **语言** — 支持 29 种语言。在你选择其他语言之前，跟随 Windows 的语言
- **热键** — 用于你最常用的操作，在 TeamSpeak 的 **Tools › Options › Hotkeys** 中设置
- **聊天命令** — `/doa help`、`/doa version`、`/doa cancel`、`/doa theme <name>`
- **备份设置**、**还原设置**
- **每天检查一次新版本**

</details>

---

<a id="faq"></a>
## 常见问题

**某个操作不起作用。**
很可能是你在该服务器上没有相应的权限。聊天窗口会显示服务器的答复。

**某个菜单项显示不可用。**
该部分出现了错误并自行停用，以保证 TeamSpeak 继续运行。重启 TeamSpeak 即可再次使用，同时请[反馈此问题](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)。

**如何更改语言？**
在 **DOA Plugin › 常规选项 › 语言** 中更改，无需重启。只有 TeamSpeak 热键列表中的名称要在重启后才会改变。

**中文翻译有不对的地方。**
请[反馈给我们](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues)。文本都在 [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n) 中，每种语言一个文件。

**重建的频道会恢复原来的密码吗？**
不会。TeamSpeak 不会把频道密码提供给插件，因此会要求你输入一个新密码。

**插件会把我的数据发送到别处吗？**
不会。设置、聊天记录、你见过的用户和频道备份都是你电脑上的文件，位于 `%APPDATA%\TS3Client\doa-plugin`。详细信息请参阅 [PRIVACY.md](../../PRIVACY.md)。

**有新版本时它会告诉我吗？**
会。它会显示新内容，如果你愿意，还会自动安装新版本。你可以在 **DOA Plugin › 常规选项 › 新版本** 中关闭此功能。

**如何卸载？**
在 TeamSpeak 的 **Tools › Options › Addons** 中卸载。你的数据会一直保留在上述文件夹中，直到你将其删除。

---

## 从源代码构建

你需要 Visual Studio 2022 或其 Build Tools（含 C++ 和 CMake）、PowerShell 7、已安装的 TeamSpeak 3 客户端，以及 TeamSpeak 所用的 Qt 5.15.2。[aqtinstall](https://github.com/miurahr/aqtinstall) 可将 Qt 下载到正确的文件夹：

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

第一条构建命令运行测试，第二条将安装包生成到 `build\packages`。

| 文件夹 | 内容 |
|---|---|
| `plugins/doa_plugin` | 插件及其单元测试 |
| `plugins/doa_testkit` | 操控真实的 TeamSpeak 客户端进行端到端测试，仅供开发使用 |
| `plugins/hello_world` | 最小的插件，可作为新插件的模板 |
| `scripts` | 构建、安装、测试、翻译 |
| `third_party` | TeamSpeak 的插件 SDK，以及存放 Qt 的位置 |

---

## 许可证

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

基于 [GPL-3.0-only](../../LICENSE) 许可证的自由软件，不提供任何担保。所用库的许可证：[THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## 法律声明

### 1. 非 TeamSpeak 产品

DOA Plugin for TeamSpeak 3 并非由 TeamSpeak Systems GmbH 开发、认可或提供支持。TeamSpeak 是 TeamSpeak Systems GmbH 的商标。[商标](../../TRADEMARKS.md)

### 2. 不含 TeamSpeak 程序文件

本仓库不包含 TeamSpeak 客户端或服务器。其中包含 TeamSpeak 公开的插件 SDK，该 SDK 归 TeamSpeak 所有，不在 DOA Plugin 许可证的适用范围内。

### 3. 不绕过任何限制

本插件不会绕过服务器的权限、封禁、密码或许可证限制。

### 4. 你的责任

请遵守你所在服务器的规则。踢出、封禁和删除频道等针对多人的操作，影响的是真实的人。本程序不提供任何担保，使用风险由你自行承担。[免责声明](../../DISCLAIMER.md)

### 5. 隐私

详细信息请参阅 [PRIVACY.md](../../PRIVACY.md)。
