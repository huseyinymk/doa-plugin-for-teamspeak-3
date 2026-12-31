<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Nieuwste versie" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>De hulpmiddelen die TeamSpeak 3 je nooit heeft gegeven, in één opensource-plug-in: acties op veel clients tegelijk, beveiliging voor je kanaal, hulpmiddelen voor bans en kanalen, een chatlogboek, thema's en nog veel meer. In 29 talen.</p>
</div>

<div align="center">
  <p><b>🌐 Talen 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <b>Nederlands</b> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="De items van DOA Plugin in het menu van een kanaal"> <img src="../images/settings.png" width="500" alt="Het instellingenvenster met het thema Dark"></p>

---

<a id="get-started"></a>
## Aan de slag

**Vereisten:** Windows (64-bits) en versie 3.6 van de TeamSpeak 3-client.

1. Download het nieuwste `.ts3_plugin`-bestand van de pagina [Releases](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Dubbelklik erop, klik op **Install** en beantwoord beide vragen met ja. TeamSpeak stelt ze vóór elke plug-in.
3. Start TeamSpeak. Het menu **DOA Plugin** staat in de menubalk en in het menu dat verschijnt als je met de rechtermuisknop op een kanaal of client klikt.
4. Open **DOA Plugin › Algemene opties** om alles in te stellen. De taal, het thema en al het andere vind je daar.

> Wat je op een server kunt doen, hangt nog steeds af van je rechten daar. De plug-in kan niemand kicken, bannen of verplaatsen en niets lezen als jij dat niet mag.

---

<a id="features"></a>
## Functies (klik)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Massa-acties</b></summary>

**Iedereen op de server**

- **Alle clients poken**
- **Bericht naar alle clients** — Lange teksten worden over meerdere berichten verdeeld
- **Offlinebericht naar alle clients** — Ze lezen het ook als ze intussen zijn vertrokken
- **Bericht naar alle kanalen** — Bezoekt elk kanaal, schrijft daar je bericht en brengt je terug
- **Alle clients naar mijn kanaal verplaatsen**
- **Servergroep naar mijn kanaal verplaatsen** — Of iedereen die niet in de groep zit
- **Alle clients uit hun kanalen kicken**
- **Alle clients van server kicken**
- **Alle clients van server bannen**
- **Alle kanalen verwijderen** — Pas nadat je `DELETE` hebt getypt

**Eén kanaal (rechtsklik erop)**

- **Bericht naar alle clients in kanaal**
- **Alle clients in kanaal poken**
- **Clients naar mijn kanaal verplaatsen**
- **Clients uit mijn kanaal hierheen verplaatsen**
- **Alle clients van server hierheen verplaatsen**
- **Geselecteerde clients hierheen verplaatsen** — Selecteer eerst meerdere clients in de serverboom met Ctrl of Shift, of sleep ze samen. Ze worden meteen verplaatst, zonder lijst om te controleren
- **Clients in kanaal talkpower geven**
- **Clients uit kanaal kicken**
- **Clients kanaalbannen** — Geeft ze de kanaalgroep voor gebande clients en verwijdert ze uit het kanaal
- **Clients van server kicken**
- **Clients van server bannen**

**Jij houdt de controle**

- **Je ziet wie het treft** — Elke actie op clients toont eerst een lijst van ze, per kanaal en met een zoekfunctie. Vink iedereen uit die je wilt overslaan. Zelf sta je nooit in de lijst
- **Vertrouwenslijst** — Clients en groepen op deze lijst worden bij elke massa-actie overgeslagen, tenzij je ze aanvinkt
- **Laatste massaban ongedaan maken**
- **Alle kanalen verwijderen ongedaan maken**
- **Lopende actie annuleren**
- **Floodbeveiliging** — Verstuurt de opdrachten één voor één, voor servers waar je er niet veel tegelijk mag versturen

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Beveiliging</b></summary>

- **Anti Move** — Brengt je terug als iemand je verplaatst of uit een kanaal kickt. Jij kiest wie je mag verplaatsen, en naar welke kanalen
- **Stay Away** — Houdt anderen uit het kanaal waarin je zit: stuurt ze terug, kickt ze, dempt ze alleen voor jou of geeft ze enkel een waarschuwing
- **Anti Channel Join** — Hetzelfde voor elk kanaal dat je kiest, elk met een eigen regel. Wie blijft terugkomen, kan van de server worden gekickt
- **Spam Blocker** — Verbergt pokes en berichten die leeg of te lang zijn, zich herhalen, te vaak komen of woorden bevatten die je blokkeert
- **Geblokkeerde berichten tonen** — De laatste 50 verborgen berichten kun je nog steeds lezen, oudere staan in Chatlogboek
- **Opnamewaarschuwing** — Laat het je weten als iemand begint op te nemen en kan je microfoon dempen tot de opname stopt

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Meldingen</b></summary>

- **Kanaalmelding** — Een chatregel, een geluid of een Windows-melding als iemand een door jou gekozen kanaal binnenkomt of verlaat. Kan ook een bericht sturen naar wie binnenkomt
- **Vriendenmelder** — Hetzelfde als een vriend op een van je servers komt of die verlaat
- **Vrienden** — Je vrienden met een label en het tijdstip waarop je ze voor het laatst zag

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kanalen</b></summary>

- **Verwijderde kanalen opnieuw maken** — Van elk kanaal wordt op de achtergrond een back-up gemaakt. Een verwijderd kanaal komt terug met zijn instellingen, beschrijving, rechten en subkanalen
- **Nu back-up van dit kanaal maken**
- **Binnenkomen als er plek is** — Gaat een vol kanaal binnen zodra er plek is
- **Terug naar laatste kanaal**
- **Kanaalnaam kopiëren**
- **Kanaalbeschrijving kopiëren** — Met de opmaakcodes

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Clients</b></summary>

- **Client zoeken** — Vindt een client op alle verbonden servers, ook op eerder gebruikte namen. Dubbelklik om naar het kanaal van die client te gaan
- **Bijnaamgeschiedenis** — Elke naam die je iemand hebt zien gebruiken, met de datums en de server
- **Clientnotities** — Je eigen notities en tags over iemand. Alleen jij ziet ze
- **Volgen / Niet meer volgen** — Gaat met iemand mee van kanaal naar kanaal
- **Offlinebericht versturen**
- **Offlinebericht op UID versturen** — Voor mensen die niet op de server zijn
- **Servergroep op ID toevoegen/verwijderen**
- **Unieke ID kopiëren**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Banlijstbeheer</b></summary>

- **Zoeken en sorteren** — Op IP-adres, naam, unieke ID, myTeamSpeak-ID, reden of wie de ban heeft gegeven
- **Bans toevoegen, wijzigen en verwijderen** — Je kunt er meerdere of allemaal tegelijk verwijderen
- **Bannen uit geschiedenis** — Bant iemand die de server al heeft verlaten
- **Exporteren en importeren** — Neemt de bans mee naar een andere server of bewaart er een kopie van

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Chatlogboek</b></summary>

- **Bewaart je berichten** — Server-, kanaal- en privéberichten en pokes, in een database op je computer. Jij kiest welke servers, hoeveel berichten en hoelang
- **Zoeken in de volledige tekst** — Ook op persoon, server, soort en datum. Werkt ook zonder verbinding
- **Gesprekken** — Alle privéberichten met één persoon, op volgorde
- **Tekst exporteren**, **HTML exporteren**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Afwezigheid en automatisch antwoord</b></summary>

- **Zet je vanzelf op afwezig** — Na enkele minuten zonder toetsenbord en muis, of als Windows wordt vergrendeld. Kan je dempen en naar het AFK-kanaal verplaatsen, en maakt alles ongedaan als je terugkomt
- **Afwezig / Terug instellen** — Handmatig, via het menu of met een sneltoets
- **Automatisch antwoord** — Beantwoordt privéberichten en pokes met jouw tekst, alleen terwijl je afwezig bent of altijd

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Hulpmiddelen</b></summary>

- **Verbindingsgeschiedenis** — Elke server waarop je bent geweest, met het adres, je bijnaam en de datums. Dubbelklik om opnieuw te verbinden
- **Extra info** — Extra regels in het infovenster van TeamSpeak over de server, een kanaal of een client. Jij kiest welke
- **Gebeurtenissenlogboek** — Alles wat TeamSpeak aan plug-ins meldt, live en met een filter
- **Queryconsole** — Stuurt ServerQuery-opdrachten naar de server waarop je zit
- **Oude verbinding kicken** — Verwijdert je eigen oudere verbinding (weggevallen of vanaf een andere computer) als je verbindt, en geeft je je bijnaam terug

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Thema's</b></summary>

- **Dark**, **Black** — Ingebouwd. Ze veranderen het hele TeamSpeak-venster
- **Je eigen thema** — Dupliceer een thema en wijzig de 25 kleuren. Je ziet elke wijziging meteen
- **Normal** — Het eigen uiterlijk van TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Algemeen</b></summary>

- **Taal** — 29 talen. Volgt de taal van Windows tot je een andere kiest
- **Sneltoetsen** — Voor de acties die je het meest gebruikt, in TeamSpeak onder **Tools › Options › Hotkeys**
- **Chatopdrachten** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Back-up van instellingen**, **Instellingen herstellen**
- **Eén keer per dag naar een nieuwe versie zoeken**

</details>

---

<a id="faq"></a>
## Veelgestelde vragen

**Een actie werkt niet.**
Waarschijnlijk heb je er op die server geen rechten voor. In de chat staat wat de server heeft geantwoord.

**Bij een menu-item staat dat het niet beschikbaar is.**
In dat onderdeel is een fout opgetreden en het heeft zichzelf uitgeschakeld, zodat TeamSpeak blijft werken. Start TeamSpeak opnieuw om het weer te gebruiken, en [meld de fout](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues) alsjeblieft.

**Hoe wijzig ik de taal?**
Onder **DOA Plugin › Algemene opties › Taal**. Opnieuw starten is niet nodig. Alleen de namen in de lijst met sneltoetsen van TeamSpeak veranderen pas na een herstart.

**Er klopt iets niet in mijn taal.**
[Meld het](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues) alsjeblieft. De teksten staan in [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), één bestand per taal.

**Krijgt een opnieuw gemaakt kanaal zijn wachtwoord terug?**
Nee. TeamSpeak geeft kanaalwachtwoorden niet aan plug-ins, dus je wordt om een nieuw wachtwoord gevraagd.

**Stuurt de plug-in mijn gegevens ergens heen?**
Nee. Instellingen, het chatlogboek, de mensen die je hebt gezien en de back-ups van kanalen zijn bestanden op je computer, in `%APPDATA%\TS3Client\doa-plugin`. Zie [PRIVACY.md](../../PRIVACY.md) voor uitgebreide informatie.

**Laat de plug-in het me weten als er een nieuwe versie is?**
Ja. Hij laat zien wat er nieuw is en installeert de nieuwe versie zelf, als je dat wilt. Je kunt dit uitschakelen onder **DOA Plugin › Algemene opties › Nieuwe versies**.

**Hoe verwijder ik de plug-in?**
In TeamSpeak onder **Tools › Options › Addons**. Je gegevens blijven in de hierboven genoemde map staan tot je ze verwijdert.

---

## Bouwen vanuit de broncode

Je hebt Visual Studio 2022 of de bijbehorende Build Tools (met C++ en CMake), PowerShell 7, een geïnstalleerde TeamSpeak 3-client en Qt 5.15.2 nodig, de versie die TeamSpeak gebruikt. [aqtinstall](https://github.com/miurahr/aqtinstall) downloadt Qt naar de juiste map:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

De eerste buildopdracht voert de tests uit, de tweede zet het installatiepakket in `build\packages`.

| Map | Inhoud |
|---|---|
| `plugins/doa_plugin` | De plug-in en de unittests |
| `plugins/doa_testkit` | Bestuurt een echte TeamSpeak-client voor de end-to-endtests; alleen voor ontwikkeling |
| `plugins/hello_world` | De kleinste plug-in, een sjabloon voor nieuwe |
| `scripts` | Bouwen, installeren, testen, vertalingen |
| `third_party` | De plug-in-SDK van TeamSpeak en de plek voor Qt |

---

## Licentie

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Vrije software onder de licentie [GPL-3.0-only](../../LICENSE), zonder enige garantie. Licenties van de bibliotheken: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Juridische informatie

### 1. Geen product van TeamSpeak

DOA Plugin for TeamSpeak 3 wordt niet gemaakt, aanbevolen of ondersteund door TeamSpeak Systems GmbH. TeamSpeak is een handelsmerk van TeamSpeak Systems GmbH. [Handelsmerken](../../TRADEMARKS.md)

### 2. Geen programmabestanden van TeamSpeak

Deze repository bevat geen TeamSpeak-client of -server, maar wel de openbare plug-in-SDK van TeamSpeak. Die is eigendom van TeamSpeak en valt niet onder de licentie van DOA Plugin.

### 3. Geen omzeiling

De plug-in omzeilt geen rechten, bans, wachtwoorden of licentielimieten van een server.

### 4. Jouw verantwoordelijkheid

Houd je aan de regels van de servers waarop je zit. Acties op veel mensen tegelijk, zoals kicks, bans en verwijderde kanalen, raken echte mensen. Het programma wordt zonder enige garantie geleverd en je gebruikt het op eigen risico. [Disclaimer](../../DISCLAIMER.md)

### 5. Privacy

Zie [PRIVACY.md](../../PRIVACY.md) voor uitgebreide informatie.
