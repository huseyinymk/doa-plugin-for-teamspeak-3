<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Senaste versionen" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Verktygen som TeamSpeak 3 aldrig gav dig, i ett enda plugin med öppen källkod: åtgärder för många klienter på en gång, skydd för din kanal, verktyg för bannlysningar och kanaler, en chattlogg, teman och mycket mer. På 29 språk.</p>
</div>

<div align="center">
  <p><b>🌐 Språk 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <b>Svenska</b> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Posterna från DOA Plugin i menyn för en kanal"> <img src="../images/settings.png" width="500" alt="Inställningsfönstret med temat Dark"></p>

---

<a id="get-started"></a>
## Kom igång

**Krav:** Windows (64-bitars) och TeamSpeak 3-klienten i version 3.6.

1. Ladda ner den senaste `.ts3_plugin`-filen från sidan [Releases](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Dubbelklicka på den, klicka på **Install** och svara ja på båda frågorna. TeamSpeak ställer dem inför varje plugin.
3. Starta TeamSpeak. Menyn **DOA Plugin** finns i menyraden och i menyn som visas när du högerklickar på en kanal eller en klient.
4. Öppna **DOA Plugin › Allmänna alternativ** för att göra dina inställningar. Där finns språket, temat och allt annat.

> Vad du kan göra på en server beror fortfarande på dina behörigheter där. Pluginet kan inte kicka, banna eller flytta någon, eller läsa något, om du inte får det.

---

<a id="features"></a>
## Funktioner (klicka)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Massåtgärder</b></summary>

**Alla på servern**

- **Poka alla klienter**
- **Meddela alla klienter** — Långa texter delas upp i flera meddelanden
- **Offlinemeddelande till alla klienter** — De läser det även om de har hunnit lämna servern
- **Meddela alla kanaler** — Besöker varje kanal, skriver ditt meddelande där och tar dig tillbaka
- **Flytta alla klienter till min kanal**
- **Flytta servergrupp till min kanal** — Eller alla som inte är med i gruppen
- **Kicka alla klienter från deras kanaler**
- **Kicka alla klienter från servern**
- **Banna alla klienter från servern**
- **Ta bort alla kanaler** — Först när du har skrivit `DELETE`

**En kanal (högerklicka på den)**

- **Meddela alla klienter i kanalen**
- **Poka alla klienter i kanalen**
- **Flytta klienter till min kanal**
- **Flytta klienterna i min kanal hit**
- **Flytta alla klienter på servern hit**
- **Flytta markerade klienter hit** — Markera först flera klienter i serverträdet med Ctrl eller Skift, eller dra dem tillsammans. De flyttas direkt, utan någon lista att kontrollera
- **Ge klienter i kanalen talkpower**
- **Kicka klienter från kanalen**
- **Kanalbanna klienter** — Ger dem kanalgruppen för bannade och tar bort dem från kanalen
- **Kicka klienter från servern**
- **Banna klienter från servern**

**Du har kontrollen**

- **Du ser vilka som berörs** — Varje åtgärd som gäller klienter visar först en lista över dem, kanal för kanal och med sökning. Kryssa ur dem du vill hoppa över. Du själv finns aldrig med i listan
- **Listan över betrodda** — Klienter och grupper på listan hoppas över i alla massåtgärder om du inte kryssar i dem
- **Ångra senaste massbann**
- **Ångra Ta bort alla kanaler**
- **Avbryt pågående åtgärd**
- **Floodskydd** — Skickar kommandona ett i taget, för servrar där du inte får skicka många på en gång

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Skydd</b></summary>

- **Anti Move** — Tar dig tillbaka när någon flyttar dig eller kickar dig från en kanal. Du väljer vem som får flytta dig, och till vilka kanaler
- **Stay Away** — Håller andra borta från kanalen du är i: skickar tillbaka dem, kickar dem, tystar dem bara för dig eller nöjer sig med att varna dem
- **Anti Channel Join** — Samma sak för vilka kanaler du vill, var och en med sin egen regel. Den som fortsätter komma tillbaka kan kickas från servern
- **Spam Blocker** — Döljer pokes och meddelanden som är tomma eller för långa, upprepas, kommer för tätt eller innehåller ord du blockerar
- **Visa blockerade meddelanden** — De senaste 50 dolda meddelandena går fortfarande att läsa, äldre finns i Chattlogg
- **Inspelningsvarning** — Meddelar dig när någon börjar spela in och kan stänga av din mikrofon tills inspelningen är slut

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Aviseringar</b></summary>

- **Kanalavisering** — En rad i chatten, ett ljud eller en Windows-avisering när någon går in i eller lämnar en kanal du har valt. Kan också skicka ett meddelande till den som går in
- **Vänavisering** — Samma sak när en vän kommer till en av dina servrar eller lämnar den
- **Vänner** — Dina vänner med en etikett och tiden då du senast såg dem

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kanaler</b></summary>

- **Återskapa borttagna kanaler** — Varje kanal säkerhetskopieras i bakgrunden. En borttagen kanal kommer tillbaka med inställningar, beskrivning, behörigheter och underkanaler
- **Säkerhetskopiera kanalen nu**
- **Gå in när det finns plats** — Går in i en full kanal så fort det finns plats
- **Tillbaka till senaste kanalen**
- **Kopiera kanalnamnet**
- **Kopiera kanalbeskrivningen** — Med formateringskoderna

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Klienter</b></summary>

- **Sök klient** — Hittar en klient på alla anslutna servrar, även under tidigare namn. Ett dubbelklick tar dig till klientens kanal
- **Smeknamnshistorik** — Alla namn du har sett en person använda, med datum och server
- **Klientanteckningar** — Dina egna anteckningar och taggar om en person. Bara du ser dem
- **Följ / Sluta följa** — Följer med en person från kanal till kanal
- **Skicka offlinemeddelande**
- **Skicka offlinemeddelande via UID** — För personer som inte är på servern
- **Lägg till/ta bort servergrupp med ID**
- **Kopiera unikt ID**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Hantera bannlistan</b></summary>

- **Sök och sortera** — Efter IP-adress, namn, unikt ID, myTeamSpeak-ID, orsak eller vem som bannade
- **Lägg till, ändra och ta bort bannlysningar** — Flera eller alla kan tas bort på en gång
- **Banna från historiken** — Bannar någon som redan har lämnat servern
- **Exportera och importera** — Tar med bannlysningarna till en annan server eller sparar en kopia av dem

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Chattlogg</b></summary>

- **Sparar dina meddelanden** — Server-, kanal- och privata meddelanden samt pokes, i en databas på din dator. Du väljer vilka servrar, hur många meddelanden och hur länge
- **Fulltextsökning** — Även efter person, server, typ och datum. Fungerar även utan anslutning
- **Konversationer** — Alla privata meddelanden med en person, i ordning
- **Exportera text**, **Exportera HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Frånvaro och autosvar</b></summary>

- **Gör dig frånvarande automatiskt** — Efter några minuter utan tangentbord och mus, eller när Windows låses. Kan stänga av ditt ljud och flytta dig till AFK-kanalen, och återställer allt när du kommer tillbaka
- **Sätt Frånvarande / Tillbaka** — Manuellt, från menyn eller med en snabbtangent
- **Autosvar** — Svarar på privata meddelanden och pokes med din text, antingen bara medan du är frånvarande eller alltid

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Verktyg</b></summary>

- **Anslutningshistorik** — Alla servrar du har varit på, med adress, ditt smeknamn och datum. Ett dubbelklick ansluter igen
- **Extra info** — Fler rader i TeamSpeaks infopanel om servern, en kanal eller en klient. Du väljer vilka
- **Händelselogg** — Allt som TeamSpeak rapporterar till plugin, live och med filter
- **Querykonsol** — Skickar ServerQuery-kommandon till servern du är på
- **Kicka gammal anslutning** — Tar bort din egen äldre anslutning (bruten eller från en annan dator) när du ansluter och ger dig ditt smeknamn tillbaka

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Teman</b></summary>

- **Dark**, **Black** — Inbyggda. De ändrar hela TeamSpeak-fönstret
- **Ditt eget** — Duplicera ett tema och ändra dess 25 färger. Du ser varje ändring direkt
- **Normal** — TeamSpeaks eget utseende

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Allmänt</b></summary>

- **Språk** — 29 språk. Följer språket i Windows tills du väljer ett annat
- **Snabbtangenter** — För åtgärderna du använder mest, i TeamSpeak under **Tools › Options › Hotkeys**
- **Chattkommandon** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Säkerhetskopiera inställningar**, **Återställ inställningar**
- **Leta efter en ny version en gång om dagen**

</details>

---

<a id="faq"></a>
## Vanliga frågor

**En åtgärd fungerar inte.**
Du saknar troligen behörighet för den på den servern. I chatten ser du vad servern svarade.

**I en menypost står det att den inte är tillgänglig.**
Ett fel uppstod i den delen, och den stängde av sig själv så att TeamSpeak kan fortsätta köra. Starta om TeamSpeak för att använda den igen, och [rapportera gärna felet](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Hur byter jag språk?**
Under **DOA Plugin › Allmänna alternativ › Språk**. Ingen omstart behövs. Bara namnen i TeamSpeaks lista över snabbtangenter ändras först efter en omstart.

**Något låter fel på mitt språk.**
[Rapportera det gärna](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Texterna finns i [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), en fil per språk.

**Får en återskapad kanal tillbaka sitt lösenord?**
Nej. TeamSpeak lämnar inte ut kanallösenord till plugin, så du ombeds ange ett nytt.

**Skickar pluginet mina data någonstans?**
Nej. Inställningar, chattloggen, personerna du har sett och säkerhetskopiorna av kanaler är filer på din dator, i `%APPDATA%\TS3Client\doa-plugin`. Utförlig information finns i [PRIVACY.md](../../PRIVACY.md).

**Säger det till när det finns en ny version?**
Ja. Det visar vad som är nytt och installerar själv den nya versionen om du vill. Du kan stänga av det under **DOA Plugin › Allmänna alternativ › Nya versioner**.

**Hur tar jag bort pluginet?**
I TeamSpeak under **Tools › Options › Addons**. Dina data ligger kvar i mappen ovan tills du tar bort dem.

---

## Bygga från källkod

Du behöver Visual Studio 2022 eller dess Build Tools (med C++ och CMake), PowerShell 7, en installerad TeamSpeak 3-klient och Qt 5.15.2, den version som TeamSpeak använder. [aqtinstall](https://github.com/miurahr/aqtinstall) laddar ner Qt till rätt mapp:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Det första byggkommandot kör testerna, det andra lägger installationspaketet i `build\packages`.

| Mapp | Innehåll |
|---|---|
| `plugins/doa_plugin` | Pluginet och dess enhetstester |
| `plugins/doa_testkit` | Styr en riktig TeamSpeak-klient för end-to-end-testerna; bara för utveckling |
| `plugins/hello_world` | Det minsta pluginet, en mall för nya |
| `scripts` | Bygge, installation, tester, översättningar |
| `third_party` | TeamSpeaks plugin-SDK och platsen för Qt |

---

## Licens

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Fri programvara under licensen [GPL-3.0-only](../../LICENSE), helt utan garanti. Bibliotekens licenser: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Juridisk information

### 1. Inte en produkt från TeamSpeak

DOA Plugin for TeamSpeak 3 varken tillverkas, godkänns eller stöds av TeamSpeak Systems GmbH. TeamSpeak är ett varumärke som tillhör TeamSpeak Systems GmbH. [Varumärken](../../TRADEMARKS.md)

### 2. Inga programfiler från TeamSpeak

Det här kodförrådet innehåller varken TeamSpeaks klient eller server. Det innehåller TeamSpeaks offentliga plugin-SDK, som tillhör TeamSpeak och inte omfattas av licensen för DOA Plugin.

### 3. Inget kringgående

Pluginet kringgår inte en servers behörigheter, bannlysningar, lösenord eller licensgränser.

### 4. Ditt ansvar

Följ reglerna på servrarna du är på. Åtgärder mot många personer, som kickar, bannlysningar och borttagna kanaler, drabbar riktiga människor. Programmet levereras utan någon garanti och du använder det på egen risk. [Ansvarsfriskrivning](../../DISCLAIMER.md)

### 5. Integritet

Utförlig information finns i [PRIVACY.md](../../PRIVACY.md).
