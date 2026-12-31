<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="docs/images/banner-light.svg" />
    <img src="docs/images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Latest release" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>The tools TeamSpeak 3 never gave you, in one open source plugin: actions on many people at once, protection for your channel, ban and channel tools, a chat log, themes, and much more. In 29 languages.</p>
</div>

<div align="center">
  <p><b>🌐 Languages 🌐</b></p>
  <p><b>English</b> · <a href="docs/i18n/README.tr.md">Türkçe</a> · <a href="docs/i18n/README.ar.md">العربية</a> · <a href="docs/i18n/README.az.md">Azərbaycanca</a> · <a href="docs/i18n/README.bn.md">বাংলা</a> · <a href="docs/i18n/README.de.md">Deutsch</a> · <a href="docs/i18n/README.el.md">Ελληνικά</a> · <a href="docs/i18n/README.es.md">Español</a> · <a href="docs/i18n/README.fa.md">فارسی</a></p>
  <p><a href="docs/i18n/README.fr.md">Français</a> · <a href="docs/i18n/README.he.md">עברית</a> · <a href="docs/i18n/README.hi.md">हिन्दी</a> · <a href="docs/i18n/README.id.md">Bahasa Indonesia</a> · <a href="docs/i18n/README.it.md">Italiano</a> · <a href="docs/i18n/README.ja.md">日本語</a> · <a href="docs/i18n/README.ko.md">한국어</a> · <a href="docs/i18n/README.mr.md">मराठी</a> · <a href="docs/i18n/README.nl.md">Nederlands</a> · <a href="docs/i18n/README.pl.md">Polski</a></p>
  <p><a href="docs/i18n/README.pt-BR.md">Português (Brasil)</a> · <a href="docs/i18n/README.ru.md">Русский</a> · <a href="docs/i18n/README.sv.md">Svenska</a> · <a href="docs/i18n/README.ta.md">தமிழ்</a> · <a href="docs/i18n/README.te.md">తెలుగు</a> · <a href="docs/i18n/README.th.md">ไทย</a> · <a href="docs/i18n/README.ur.md">اردو</a> · <a href="docs/i18n/README.vi.md">Tiếng Việt</a> · <a href="docs/i18n/README.zh-CN.md">简体中文</a> · <a href="docs/i18n/README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="docs/images/menu.png" width="300" alt="The DOA Plugin entries in the menu of a channel"> <img src="docs/images/settings.png" width="500" alt="The settings window with the Dark theme"></p>

---

<a id="get-started"></a>
## Get Started

**Requirements:** Windows (64-bit) and the TeamSpeak 3 client 3.6.

1. Download the newest `.ts3_plugin` file from [Releases](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Double-click it, press **Install** and answer both questions with yes. TeamSpeak asks them before every plugin.
3. Start TeamSpeak. The **DOA Plugin** menu is in the menu bar, and in the menu you get when you right-click a channel or a person.
4. Open **DOA Plugin › General Options** to set it up. The language, the theme and everything else is there.

> What you can do on a server still depends on your permissions there. The plugin cannot kick, ban, move or read anything you are not allowed to.

---

<a id="features"></a>
## Features (Click)

<details>
<summary><img src="docs/images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Mass Actions</b></summary>

**Everyone on the server**

- **Poke All Clients**
- **Message All Clients** — Long texts are split into several messages
- **Offline Message All Clients** — They read it even if they have left by then
- **Message All Channels** — Visits every channel, writes your message there and brings you back
- **Move All Clients to My Channel**
- **Move Server Group to My Channel** — Or everybody who is not in the group
- **Kick All Clients from Their Channels**
- **Kick All Clients from Server**
- **Ban All Clients from Server**
- **Delete All Channels** — Only after you type `DELETE`

**One channel (right-click it)**

- **Message All Clients in Channel**
- **Poke All Clients in Channel**
- **Move Clients to My Channel**
- **Move My Channel's Clients Here**
- **Move All Clients from Server Here**
- **Move Selected Clients Here** — Select several people in the server tree with Ctrl or Shift first, or drag them together. They move at once, without a list to check
- **Give Talk Power to Clients in Channel**
- **Kick Clients from Channel**
- **Channel Ban Clients** — Gives them the channel group for banned people and removes them from the channel
- **Kick Clients from Server**
- **Ban Clients from Server**

**You stay in control**

- **You see who it hits** — Every action on people first shows a list of them, by channel and with a search. Untick anybody you want to leave out. You are never in the list yourself
- **Trusted List** — People and groups on it are left out of every mass action unless you tick them
- **Undo Last Mass Ban**
- **Undo Delete All Channels**
- **Cancel Running Action**
- **Flood Protection** — Sends the commands one by one, for servers where you may not send many at once

</details>

<details>
<summary><img src="docs/images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Protection</b></summary>

- **Anti Move** — Brings you back when somebody moves you, or kicks you from a channel. You choose who may move you, and to which channels
- **Stay Away** — Keeps others out of the channel you are in: sends them back, kicks them, mutes them for you or only warns them
- **Anti Channel Join** — The same for any channel you choose, each with its own rule. Anybody who keeps coming back can be kicked from the server
- **Spam Blocker** — Hides pokes and messages that are empty, too long, repeated, too frequent or contain words you block
- **Show Blocked Messages** — The last 50 messages it hid can still be read, older ones in the Chat Log
- **Recording Alert** — Tells you when somebody starts recording, and can mute your microphone until they stop

</details>

<details>
<summary><img src="docs/images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notifications</b></summary>

- **Channel Notifier** — A chat line, a sound or a Windows notification when somebody joins or leaves a channel you choose. It can also send a message to whoever joins
- **Friend Notifier** — The same when a friend comes to a server you are on, or leaves it
- **Friends** — Your friends with a label and the time you last saw them

</details>

<details>
<summary><img src="docs/images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Channels</b></summary>

- **Recreate Deleted Channels** — Every channel is backed up in the background. A deleted one comes back with its settings, description, permissions and sub-channels
- **Backup This Channel Now**
- **Join When Free** — Enters a full channel as soon as there is room
- **Return to Last Channel**
- **Copy Channel Name**
- **Copy Channel Description** — With its formatting codes

</details>

<details>
<summary><img src="docs/images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>People</b></summary>

- **Find Client** — Finds a person on all connected servers, also by names they used before. A double-click takes you to their channel
- **Nickname History** — Every name you have seen a person use, with the dates and the server
- **Client Notes** — Your own notes and tags about a person. Only you see them
- **Follow / Unfollow** — Goes with a person from channel to channel
- **Send Offline Message**
- **Send Offline Message by UID** — For people who are not on the server
- **Add/Remove Server Group by ID**
- **Copy Unique ID**

</details>

<details>
<summary><img src="docs/images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ban List Manager</b></summary>

- **Search and sort** — By IP address, name, unique ID, myTeamSpeak ID, reason or who banned them
- **Add, change and delete bans** — Several or all of them can be deleted at once
- **Ban from History** — Bans somebody who has already left the server
- **Export and import** — Takes the bans to another server or keeps a copy of them

</details>

<details>
<summary><img src="docs/images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Chat Log</b></summary>

- **Keeps your messages** — Server, channel and private messages and pokes, in a database on your computer. You choose the servers, how many messages and for how long
- **Full-text search** — By person, server, kind and date as well. It works without a connection
- **Conversations** — All private messages with one person, in order
- **Export Text**, **Export HTML**

</details>

<details>
<summary><img src="docs/images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Away and Auto Reply</b></summary>

- **Goes away by itself** — After some minutes without keyboard and mouse, or when Windows is locked. It can mute you and move you to the AFK channel, and undoes it all when you come back
- **Set Away / Back** — By hand, from the menu or with a hotkey
- **Auto Reply** — Answers private messages and pokes with your text, only while you are away or always

</details>

<details>
<summary><img src="docs/images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Tools</b></summary>

- **Connection History** — Every server you were on, with its address, your nickname and the dates. A double-click connects again
- **Extra Info** — More lines in TeamSpeak's info panel about the server, a channel or a person. You choose which
- **Event Log** — Everything TeamSpeak reports to plugins, live, with a filter
- **Query Console** — Sends ServerQuery commands to the server you are on
- **Kick Old Self** — Removes your own older connection (timed out, or from another computer) when you connect, and gives you your nickname back

</details>

<details>
<summary><img src="docs/images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Themes</b></summary>

- **Dark**, **Black** — Built in. They change the whole TeamSpeak window
- **Your own** — Duplicate a theme and change its 25 colors. You see every change at once
- **Normal** — TeamSpeak's own look

</details>

<details>
<summary><img src="docs/images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>General</b></summary>

- **Language** — 29 languages. It follows the language of Windows until you choose another one
- **Hotkeys** — For the actions you use most, in TeamSpeak under **Tools › Options › Hotkeys**
- **Chat commands** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Backup Settings**, **Restore Settings**
- **Look for a new version once a day**

</details>

---

<a id="faq"></a>
## FAQ

**An action does not work.**
You probably lack the permission for it on that server. The chat shows what the server answered.

**A menu entry says that it is unavailable.**
That part had an error and switched itself off, so that TeamSpeak keeps running. Restart TeamSpeak to use it again, and please [report it](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**How do I change the language?**
Under **DOA Plugin › General Options › Language**. No restart is needed. Only the names in TeamSpeak's list of hotkeys change after a restart.

**Something reads wrong in my language.**
Please [report it](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). The texts are in [`plugins/doa_plugin/resources/i18n`](plugins/doa_plugin/resources/i18n), one file per language.

**Does a recreated channel get its password back?**
No. TeamSpeak does not give channel passwords to plugins, so you are asked for a new one.

**Does the plugin send my data anywhere?**
No. Settings, the chat log, the people you have seen and the channel backups are files on your computer, in `%APPDATA%\TS3Client\doa-plugin`. For detailed information, see [PRIVACY.md](PRIVACY.md).

**Does it tell me about new versions?**
Yes. It shows you what is new and installs the new version itself if you want. You can switch this off under **DOA Plugin › General Options › New versions**.

**How do I remove it?**
In TeamSpeak under **Tools › Options › Addons**. Your data stays in the folder above until you delete it.

---

## Building from source

You need Visual Studio 2022 or its Build Tools (with C++ and CMake), PowerShell 7, an installed TeamSpeak 3 client, and Qt 5.15.2, the version TeamSpeak uses. [aqtinstall](https://github.com/miurahr/aqtinstall) downloads Qt to the right folder:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

The first build command runs the tests, the second puts the installer package into `build\packages`.

| Folder | What is in it |
|---|---|
| `plugins/doa_plugin` | The plugin and its unit tests |
| `plugins/doa_testkit` | Drives a real TeamSpeak client for the end-to-end tests; for development only |
| `plugins/hello_world` | The smallest plugin, a template for new ones |
| `scripts` | Building, installing, testing, translations |
| `third_party` | TeamSpeak's plugin SDK, and the place for Qt |

---

## License

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Free software under the [GPL-3.0-only](LICENSE) license, without any warranty. Licenses of the libraries: [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Legal notices

### 1. Not a TeamSpeak product

DOA Plugin for TeamSpeak 3 is not made, endorsed or supported by TeamSpeak Systems GmbH. TeamSpeak is a trademark of TeamSpeak Systems GmbH. [Trademarks](TRADEMARKS.md)

### 2. No TeamSpeak program files

This repository does not contain the TeamSpeak client or server. It contains TeamSpeak's public plugin SDK, which belongs to TeamSpeak and is not covered by the license of DOA Plugin.

### 3. No bypassing

The plugin does not bypass permissions, bans, passwords or license limits of a server.

### 4. Your responsibility

Follow the rules of the servers you are on. Actions on many people, such as kicks, bans and deleted channels, hit real people. The program comes without any warranty, and you use it at your own risk. [Disclaimer](DISCLAIMER.md)

### 5. Privacy

For detailed information, see [PRIVACY.md](PRIVACY.md).
