<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Neueste Version" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Die Werkzeuge, die TeamSpeak 3 dir nie gegeben hat, in einem Open-Source-Plugin: Aktionen für viele Clients auf einmal, Schutz für deinen Channel, Werkzeuge für Banns und Channels, ein Chatprotokoll, Designs und vieles mehr. In 29 Sprachen.</p>
</div>

<div align="center">
  <p><b>🌐 Sprachen 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <b>Deutsch</b> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Die Einträge von DOA Plugin im Menü eines Channels"> <img src="../images/settings.png" width="500" alt="Das Einstellungsfenster mit dem Design „Dark“"></p>

---

<a id="get-started"></a>
## Erste Schritte

**Voraussetzungen:** Windows (64 Bit) und der TeamSpeak-3-Client in Version 3.6.

1. Lade die neueste `.ts3_plugin`-Datei von der Seite [Releases](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest) herunter.
2. Doppelklicke darauf, klicke auf **Install** und beantworte beide Fragen mit Ja. TeamSpeak stellt sie vor jedem Plugin.
3. Starte TeamSpeak. Das Menü **DOA Plugin** findest du in der Menüleiste und im Menü, das sich beim Rechtsklick auf einen Channel oder Client öffnet.
4. Öffne **DOA Plugin › Allgemeine Optionen**, um es einzurichten. Dort findest du die Sprache, das Design und alles andere.

> Was du auf einem Server tun kannst, hängt weiterhin von deinen Rechten dort ab. Das Plugin kann niemanden kicken, bannen oder verschieben und nichts lesen, wenn du das nicht darfst.

---

<a id="features"></a>
## Funktionen (anklicken)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Massenaktionen</b></summary>

**Alle auf dem Server**

- **Alle Clients anstupsen**
- **Nachricht an alle Clients** — Lange Texte werden auf mehrere Nachrichten aufgeteilt
- **Offline-Nachricht an alle Clients** — Auch wer den Server inzwischen verlassen hat, kann sie noch lesen
- **Nachricht an alle Channels** — Besucht jeden Channel, schreibt dort deine Nachricht und bringt dich zurück
- **Alle Clients in meinen Channel verschieben**
- **Servergruppe in meinen Channel verschieben** — Oder alle, die nicht in der Gruppe sind
- **Alle Clients aus ihren Channels kicken**
- **Alle Clients vom Server kicken**
- **Alle Clients vom Server bannen**
- **Alle Channels löschen** — Erst nachdem du `DELETE` eingegeben hast

**Ein einzelner Channel (Rechtsklick darauf)**

- **Nachricht an alle Clients im Channel**
- **Alle Clients im Channel anstupsen**
- **Clients in meinen Channel verschieben**
- **Clients aus meinem Channel hierher verschieben**
- **Alle Clients vom Server hierher verschieben**
- **Ausgewählte Clients hierher verschieben** — Wähle zuerst mit Strg oder Umschalt mehrere Clients im Serverbaum aus oder ziehe sie gemeinsam. Sie werden sofort verschoben, ohne Liste zum Prüfen
- **Clients im Channel Talkpower geben**
- **Clients aus dem Channel kicken**
- **Channelbann für Clients** — Gibt ihnen die Channelgruppe für Gebannte und entfernt sie aus dem Channel
- **Clients vom Server kicken**
- **Clients vom Server bannen**

**Du behältst die Kontrolle**

- **Du siehst, wen es trifft** — Jede Aktion, die Clients betrifft, zeigt zuerst eine Liste von ihnen, nach Channels geordnet und mit Suche. Entferne den Haken bei allen, die du auslassen möchtest. Du selbst stehst nie auf der Liste
- **Vertrauensliste** — Clients und Gruppen auf dieser Liste werden bei jeder Massenaktion ausgelassen, es sei denn, du hakst sie an
- **Letzten Massenbann rückgängig machen**
- **Löschen aller Channels rückgängig machen**
- **Laufende Aktion abbrechen**
- **Flood-Schutz** — Sendet die Befehle einzeln nacheinander, für Server, auf denen du nicht viele auf einmal senden darfst

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Schutz</b></summary>

- **Anti Move** — Bringt dich zurück, wenn dich jemand verschiebt oder aus einem Channel kickt. Du legst fest, wer dich verschieben darf und in welche Channels
- **Stay Away** — Hält andere aus dem Channel fern, in dem du bist: schickt sie zurück, kickt sie, schaltet sie nur für dich stumm oder warnt sie bloß
- **Anti Channel Join** — Dasselbe für beliebige Channels, jeder mit eigener Regel. Wer immer wiederkommt, kann vom Server gekickt werden
- **Spam-Blocker** — Blendet Anstupser und Nachrichten aus, die leer oder zu lang sind, sich wiederholen, zu häufig kommen oder Wörter enthalten, die du blockierst
- **Blockierte Nachrichten anzeigen** — Die letzten 50 ausgeblendeten Nachrichten kannst du trotzdem lesen, ältere unter Chatprotokoll
- **Aufnahmewarnung** — Sagt dir Bescheid, wenn jemand eine Aufnahme startet, und kann dein Mikrofon stummschalten, bis sie endet

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Benachrichtigungen</b></summary>

- **Channel-Benachrichtigung** — Eine Chatzeile, ein Ton oder eine Windows-Benachrichtigung, wenn jemand einen ausgewählten Channel betritt oder verlässt. Wer ihn betritt, kann auch eine Nachricht bekommen
- **Freunde-Benachrichtigung** — Dasselbe, wenn ein Freund auf einen deiner Server kommt oder ihn verlässt
- **Freunde** — Deine Freunde mit einer Bezeichnung und dem Zeitpunkt, zu dem du sie zuletzt gesehen hast

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Channels</b></summary>

- **Gelöschte Channels wiederherstellen** — Jeder Channel wird im Hintergrund gesichert. Ein gelöschter Channel kommt mit Einstellungen, Beschreibung, Berechtigungen und Unterchannels zurück
- **Diesen Channel jetzt sichern**
- **Beitreten, sobald frei** — Betritt einen vollen Channel, sobald ein Platz frei wird
- **Zum letzten Channel zurückkehren**
- **Channelnamen kopieren**
- **Channelbeschreibung kopieren** — Mit den Formatierungscodes

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Clients</b></summary>

- **Client suchen** — Findet einen Client auf allen verbundenen Servern, auch unter früheren Namen. Ein Doppelklick bringt dich in seinen Channel
- **Nickname-Verlauf** — Jeder Name, unter dem du eine Person gesehen hast, mit Datum und Server
- **Client-Notizen** — Deine eigenen Notizen und Tags zu einer Person. Nur du siehst sie
- **Folgen / Nicht mehr folgen** — Begleitet eine Person von Channel zu Channel
- **Offline-Nachricht senden**
- **Offline-Nachricht per UID senden** — Für Personen, die nicht auf dem Server sind
- **Servergruppe per ID hinzufügen/entfernen**
- **Eindeutige ID kopieren**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Bannlisten-Verwaltung</b></summary>

- **Suchen und sortieren** — Nach IP-Adresse, Name, eindeutiger ID, myTeamSpeak-ID, Grund oder danach, wer gebannt hat
- **Banns hinzufügen, ändern und löschen** — Mehrere oder alle lassen sich auf einmal löschen
- **Aus dem Verlauf bannen** — Bannt jemanden, der den Server schon verlassen hat
- **Exportieren und importieren** — Überträgt die Banns auf einen anderen Server oder bewahrt eine Kopie davon auf

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Chatprotokoll</b></summary>

- **Bewahrt deine Nachrichten auf** — Server-, Channel- und private Nachrichten sowie Anstupser, in einer Datenbank auf deinem Computer. Du bestimmst, für welche Server, wie viele Nachrichten und wie lange
- **Volltextsuche** — Auch nach Person, Server, Art und Datum. Funktioniert auch ohne Verbindung
- **Unterhaltungen** — Alle privaten Nachrichten mit einer Person, der Reihe nach
- **Als Text exportieren**, **Als HTML exportieren**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Abwesenheit und automatische Antwort</b></summary>

- **Automatisch abwesend** — Nach einigen Minuten ohne Tastatur und Maus oder wenn Windows gesperrt wird. Kann dich stummschalten und in den AFK-Channel verschieben und macht alles rückgängig, wenn du zurückkommst
- **Abwesend / Zurück** — Von Hand, über das Menü oder per Hotkey
- **Automatische Antwort** — Beantwortet private Nachrichten und Anstupser mit deinem Text, entweder nur während deiner Abwesenheit oder immer

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Werkzeuge</b></summary>

- **Verbindungsverlauf** — Jeder Server, auf dem du warst, mit Adresse, deinem Nickname und Datum. Ein Doppelklick verbindet dich wieder
- **Zusatzinfos** — Mehr Zeilen im Infofenster von TeamSpeak über den Server, einen Channel oder einen Client. Du wählst aus, welche
- **Ereignisprotokoll** — Alles, was TeamSpeak an Plugins meldet, live und mit Filter
- **Query-Konsole** — Sendet ServerQuery-Befehle an den Server, auf dem du bist
- **Alte Verbindung kicken** — Entfernt beim Verbinden deine eigene ältere Verbindung (abgebrochen oder von einem anderen Computer) und gibt dir deinen Nickname zurück

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Designs</b></summary>

- **Dark**, **Black** — Integriert. Sie verändern das gesamte TeamSpeak-Fenster
- **Dein eigenes** — Dupliziere ein Design und ändere seine 25 Farben. Jede Änderung siehst du sofort
- **Normal** — Das Aussehen von TeamSpeak selbst

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Allgemein</b></summary>

- **Sprache** — 29 Sprachen. Richtet sich nach der Sprache von Windows, bis du eine andere wählst
- **Hotkeys** — Für die Aktionen, die du am häufigsten nutzt, in TeamSpeak unter **Tools › Options › Hotkeys**
- **Chatbefehle** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Einstellungen sichern**, **Einstellungen wiederherstellen**
- **Einmal am Tag nach einer neuen Version suchen**

</details>

---

<a id="faq"></a>
## FAQ

**Eine Aktion funktioniert nicht.**
Wahrscheinlich fehlt dir auf diesem Server die Berechtigung dafür. Im Chat steht, was der Server geantwortet hat.

**Bei einem Menüeintrag steht, dass er nicht verfügbar ist.**
In diesem Teil ist ein Fehler aufgetreten, und er hat sich selbst abgeschaltet, damit TeamSpeak weiterläuft. Starte TeamSpeak neu, um ihn wieder zu benutzen, und [melde bitte den Fehler](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Wie ändere ich die Sprache?**
Unter **DOA Plugin › Allgemeine Optionen › Sprache**. Ein Neustart ist nicht nötig. Nur die Namen in der Hotkey-Liste von TeamSpeak ändern sich erst nach einem Neustart.

**In meiner Sprache klingt etwas falsch.**
Bitte [melde es](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Die Texte liegen in [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), eine Datei pro Sprache.

**Bekommt ein wiederhergestellter Channel sein Passwort zurück?**
Nein. TeamSpeak gibt Channelpasswörter nicht an Plugins weiter, deshalb wirst du nach einem neuen gefragt.

**Sendet das Plugin meine Daten irgendwohin?**
Nein. Einstellungen, das Chatprotokoll, die Personen, die du gesehen hast, und die Channelsicherungen sind Dateien auf deinem Computer, in `%APPDATA%\TS3Client\doa-plugin`. Ausführliche Informationen findest du in [PRIVACY.md](../../PRIVACY.md).

**Sagt es mir, wenn es eine neue Version gibt?**
Ja. Es zeigt dir, was neu ist, und installiert die neue Version selbst, wenn du willst. Du kannst das unter **DOA Plugin › Allgemeine Optionen › Neue Versionen** ausschalten.

**Wie entferne ich das Plugin?**
In TeamSpeak unter **Tools › Options › Addons**. Deine Daten bleiben im oben genannten Ordner, bis du sie löschst.

---

## Aus dem Quellcode bauen

Du brauchst Visual Studio 2022 oder dessen Build Tools (mit C++ und CMake), PowerShell 7, einen installierten TeamSpeak-3-Client und Qt 5.15.2, die Version, die TeamSpeak verwendet. [aqtinstall](https://github.com/miurahr/aqtinstall) lädt Qt in den richtigen Ordner herunter:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Der erste Build-Befehl führt die Tests aus, der zweite legt das Installationspaket in `build\packages` ab.

| Ordner | Inhalt |
|---|---|
| `plugins/doa_plugin` | Das Plugin und seine Unit-Tests |
| `plugins/doa_testkit` | Steuert einen echten TeamSpeak-Client für die End-to-End-Tests; nur für die Entwicklung |
| `plugins/hello_world` | Das kleinste Plugin, eine Vorlage für neue |
| `scripts` | Bauen, Installieren, Testen, Übersetzungen |
| `third_party` | Das Plugin-SDK von TeamSpeak und der Platz für Qt |

---

## Lizenz

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Freie Software unter der Lizenz [GPL-3.0-only](../../LICENSE), ohne jede Gewährleistung. Lizenzen der Bibliotheken: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Rechtliche Hinweise

### 1. Kein Produkt von TeamSpeak

DOA Plugin for TeamSpeak 3 wird von der TeamSpeak Systems GmbH weder hergestellt noch empfohlen oder unterstützt. TeamSpeak ist eine Marke der TeamSpeak Systems GmbH. [Marken](../../TRADEMARKS.md)

### 2. Keine Programmdateien von TeamSpeak

Dieses Repository enthält weder den TeamSpeak-Client noch den TeamSpeak-Server. Es enthält das öffentliche Plugin-SDK von TeamSpeak, das TeamSpeak gehört und nicht unter die Lizenz von DOA Plugin fällt.

### 3. Keine Umgehung

Das Plugin umgeht keine Berechtigungen, Banns, Passwörter oder Lizenzgrenzen eines Servers.

### 4. Deine Verantwortung

Halte dich an die Regeln der Server, auf denen du bist. Aktionen, die viele betreffen, etwa Kicks, Banns und gelöschte Channels, treffen echte Menschen. Das Programm kommt ohne jede Gewährleistung, und du benutzt es auf eigene Gefahr. [Haftungsausschluss](../../DISCLAIMER.md)

### 5. Datenschutz

Ausführliche Informationen findest du in [PRIVACY.md](../../PRIVACY.md).
