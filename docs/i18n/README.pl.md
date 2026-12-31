<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Najnowsza wersja" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Narzędzia, których TeamSpeak 3 nigdy ci nie dał, w jednym pluginie open source: akcje na wielu klientach naraz, ochrona twojego kanału, narzędzia do banów i kanałów, log czatu, motywy i wiele więcej. W 29 językach.</p>
</div>

<div align="center">
  <p><b>🌐 Języki 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <b>Polski</b></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Pozycje DOA Plugin w menu kanału"> <img src="../images/settings.png" width="500" alt="Okno ustawień z motywem Dark"></p>

---

<a id="get-started"></a>
## Pierwsze kroki

**Wymagania:** Windows (64-bitowy) i klient TeamSpeak 3 w wersji 3.6.

1. Pobierz najnowszy plik `.ts3_plugin` ze [strony wydań](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Kliknij go dwukrotnie, naciśnij **Install** i na oba pytania odpowiedz twierdząco. TeamSpeak zadaje je przed instalacją każdego pluginu.
3. Uruchom TeamSpeak. Menu **DOA Plugin** znajdziesz na pasku menu oraz w menu, które otwiera się po kliknięciu kanału lub klienta prawym przyciskiem myszy.
4. Otwórz **DOA Plugin › Opcje ogólne**, aby wszystko ustawić. Znajdziesz tam język, motyw i całą resztę.

> To, co możesz zrobić na serwerze, nadal zależy od twoich uprawnień. Jeśli ich nie masz, plugin też nikogo nie wyrzuci, nie zbanuje ani nie przeniesie i niczego nie odczyta.

---

<a id="features"></a>
## Funkcje (kliknij)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Akcje masowe</b></summary>

**Wszyscy na serwerze**

- **Szturchnij wszystkich klientów**
- **Wiadomość do wszystkich klientów** — Długie teksty są dzielone na kilka wiadomości
- **Wiadomość offline do wszystkich klientów** — Przeczytają ją, nawet jeśli w międzyczasie wyszli z serwera
- **Wiadomość na wszystkie kanały** — Odwiedza każdy kanał, pisze tam twoją wiadomość i wraca z tobą na miejsce
- **Przenieś wszystkich klientów na mój kanał**
- **Przenieś grupę serwerową na mój kanał** — Albo wszystkich, którzy nie należą do tej grupy
- **Wyrzuć wszystkich klientów z ich kanałów**
- **Wyrzuć wszystkich klientów z serwera**
- **Zbanuj wszystkich klientów na serwerze**
- **Usuń wszystkie kanały** — Dopiero gdy wpiszesz `DELETE`

**Jeden kanał (kliknij go prawym przyciskiem)**

- **Wiadomość do wszystkich klientów na kanale**
- **Szturchnij wszystkich klientów na kanale**
- **Przenieś klientów na mój kanał**
- **Przenieś tutaj klientów z mojego kanału**
- **Przenieś tutaj wszystkich klientów z serwera**
- **Przenieś tutaj zaznaczonych klientów** — Najpierw zaznacz kilku klientów w drzewie serwera, trzymając Ctrl lub Shift, albo przeciągnij ich razem. Zostaną przeniesieni od razu, bez listy do sprawdzenia
- **Daj moc mówienia klientom na kanale**
- **Wyrzuć klientów z kanału**
- **Ban kanałowy dla klientów** — Nadaje im grupę kanałową dla zbanowanych i usuwa ich z kanału
- **Wyrzuć klientów z serwera**
- **Zbanuj klientów na serwerze**

**Masz nad tym kontrolę**

- **Widzisz, kogo to dotyczy** — Każda akcja dotycząca klientów najpierw pokazuje ich listę z podziałem na kanały i z wyszukiwarką. Odznacz tych, których chcesz pominąć. Ciebie nigdy na tej liście nie ma
- **Lista zaufanych** — Osoby i grupy z tej listy są pomijane w każdej akcji masowej, chyba że je zaznaczysz
- **Cofnij ostatni masowy ban**
- **Cofnij usunięcie wszystkich kanałów**
- **Anuluj trwającą akcję**
- **Ochrona przed floodem** — Wysyła komendy jedna po drugiej, z myślą o serwerach, na których nie wolno wysyłać wielu naraz

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ochrona</b></summary>

- **Blokada przenoszenia** — Sprowadza cię z powrotem, gdy ktoś cię przeniesie lub wyrzuci z kanału. Wybierasz, kto może cię przenosić i na które kanały
- **Strażnik kanału** — Nie wpuszcza innych na kanał, na którym jesteś: odsyła ich, wyrzuca, wycisza tylko u ciebie albo jedynie ostrzega
- **Blokada wchodzenia na kanał** — To samo dla dowolnych kanałów, dla każdego z osobną regułą. Kto ciągle wraca, może zostać wyrzucony z serwera
- **Blokada spamu** — Ukrywa szturchnięcia i wiadomości, które są puste, za długie, powtarzają się, przychodzą za często lub zawierają zablokowane przez ciebie słowa
- **Pokaż zablokowane wiadomości** — Ostatnie 50 ukrytych wiadomości nadal można przeczytać, starsze są w oknie Log czatu
- **Alarm nagrywania** — Informuje, gdy ktoś zacznie nagrywać, i może wyciszyć twój mikrofon do końca nagrywania

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Powiadomienia</b></summary>

- **Powiadomienia z kanałów** — Linia na czacie, dźwięk lub powiadomienie Windows, gdy ktoś wchodzi na wybrany kanał lub z niego wychodzi. Osoba, która wchodzi, może też dostać wiadomość
- **Powiadomienia o znajomych** — To samo, gdy znajomy wchodzi na jeden z twoich serwerów lub z niego wychodzi
- **Znajomi** — Twoi znajomi z etykietą i informacją, kiedy ostatnio byli widziani

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kanały</b></summary>

- **Odtwórz usunięte kanały** — Kopia każdego kanału powstaje w tle. Usunięty kanał wraca z ustawieniami, opisem, uprawnieniami i podkanałami
- **Utwórz teraz kopię tego kanału**
- **Wejdź, gdy będzie miejsce** — Wchodzi na pełny kanał, gdy tylko zwolni się miejsce
- **Wróć na ostatni kanał**
- **Kopiuj nazwę kanału**
- **Kopiuj opis kanału** — Razem z kodami formatowania

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Klienci</b></summary>

- **Znajdź klienta** — Znajduje klienta na wszystkich połączonych serwerach, także po dawnych pseudonimach. Dwukrotne kliknięcie przenosi cię na jego kanał
- **Historia pseudonimów** — Wszystkie widziane przez ciebie pseudonimy danej osoby, z datami i serwerem
- **Notatki o kliencie** — Twoje własne notatki i tagi dotyczące danej osoby. Widzisz je tylko ty
- **Śledź / przestań śledzić** — Przechodzi za daną osobą z kanału na kanał
- **Wyślij wiadomość offline**
- **Wyślij wiadomość offline po UID** — Dla osób, których nie ma na serwerze
- **Dodaj/usuń grupę serwerową po ID**
- **Kopiuj unikalne ID**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Menedżer banów</b></summary>

- **Wyszukiwanie i sortowanie** — Po adresie IP, nazwie, unikalnym ID, ID myTeamSpeak, powodzie lub osobie, która zbanowała
- **Dodawanie, zmienianie i usuwanie banów** — Można usunąć kilka lub wszystkie naraz
- **Zbanuj z historii** — Banuje kogoś, kto już wyszedł z serwera
- **Eksport i import** — Przenosi bany na inny serwer lub zachowuje ich kopię

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Log czatu</b></summary>

- **Przechowuje twoje wiadomości** — Wiadomości serwera, kanałów i prywatne oraz szturchnięcia, w bazie danych na twoim komputerze. Wybierasz, które serwery, ile wiadomości i jak długo
- **Wyszukiwanie pełnotekstowe** — Także według osoby, serwera, rodzaju i daty. Działa bez połączenia
- **Rozmowy** — Wszystkie prywatne wiadomości z jedną osobą, po kolei
- **Eksportuj tekst**, **Eksportuj HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Nieobecność i automatyczna odpowiedź</b></summary>

- **Automatyczna nieobecność** — Po kilku minutach bez klawiatury i myszy albo po zablokowaniu Windows. Może cię wyciszyć i przenieść na kanał AFK, a po twoim powrocie wszystko cofa
- **Ustaw nieobecność / wróć** — Ręcznie, z menu lub skrótem klawiszowym
- **Automatyczna odpowiedź** — Odpowiada twoim tekstem na prywatne wiadomości i szturchnięcia, tylko podczas twojej nieobecności lub zawsze

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Narzędzia</b></summary>

- **Historia połączeń** — Każdy odwiedzony serwer z adresem, twoim pseudonimem i datami. Dwukrotne kliknięcie łączy ponownie
- **Dodatkowe informacje** — Dodatkowe linie w panelu informacji TeamSpeak o serwerze, kanale lub kliencie. Wybierasz, które
- **Log zdarzeń** — Wszystko, co TeamSpeak zgłasza pluginom, na żywo i z filtrem
- **Konsola Query** — Wysyła komendy ServerQuery do serwera, na którym jesteś
- **Wyrzucanie starego połączenia** — Gdy się łączysz, usuwa z serwera twoje własne starsze połączenie (zerwane lub z innego komputera) i oddaje ci pseudonim

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Motywy</b></summary>

- **Dark**, **Black** — Wbudowane. Zmieniają całe okno TeamSpeak
- **Własny** — Powiel motyw i zmień jego 25 kolorów. Każdą zmianę widać od razu
- **Normal** — Oryginalny wygląd TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ogólne</b></summary>

- **Język** — 29 języków. Używany jest język systemu Windows, dopóki nie wybierzesz innego
- **Skróty klawiszowe** — Do najczęściej używanych akcji, w TeamSpeak w menu **Tools › Options › Hotkeys**
- **Komendy czatu** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Zapisz kopię ustawień**, **Przywróć ustawienia**
- **Raz dziennie sprawdzaj, czy jest nowa wersja**

</details>

---

<a id="faq"></a>
## FAQ

**Akcja nie działa.**
Prawdopodobnie nie masz do niej uprawnień na tym serwerze. Na czacie widać, co odpowiedział serwer.

**Przy pozycji menu jest napisane, że jest niedostępna.**
W tej części wystąpił błąd i wyłączyła się sama, aby TeamSpeak mógł działać dalej. Aby znów jej używać, uruchom TeamSpeak ponownie. Prosimy też o [zgłoszenie błędu](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Jak zmienić język?**
W menu **DOA Plugin › Opcje ogólne › Język**. Ponowne uruchomienie nie jest potrzebne. Tylko nazwy na liście skrótów klawiszowych TeamSpeak zmieniają się dopiero po ponownym uruchomieniu.

**Coś w moim języku brzmi źle.**
Prosimy o [zgłoszenie](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Teksty są w [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), po jednym pliku na język.

**Czy odtworzony kanał odzyskuje hasło?**
Nie. TeamSpeak nie udostępnia pluginom haseł kanałów, dlatego trzeba podać nowe.

**Czy plugin wysyła gdzieś moje dane?**
Nie. Ustawienia, log czatu, widziane przez ciebie osoby i kopie kanałów to pliki na twoim komputerze, w `%APPDATA%\TS3Client\doa-plugin`. Szczegółowe informacje znajdziesz w pliku [PRIVACY.md](../../PRIVACY.md).

**Czy powiadamia mnie o nowych wersjach?**
Tak. Pokazuje, co nowego, a jeśli chcesz, sama instaluje nową wersję. Możesz to wyłączyć w **DOA Plugin › Opcje ogólne › Nowe wersje**.

**Jak usunąć plugin?**
W TeamSpeak w menu **Tools › Options › Addons**. Twoje dane zostają w podanym wyżej folderze, dopóki ich nie usuniesz.

---

## Budowanie ze źródeł

Potrzebujesz Visual Studio 2022 lub jego Build Tools (z C++ i CMake), PowerShell 7, zainstalowanego klienta TeamSpeak 3 oraz Qt 5.15.2, czyli wersji, której używa TeamSpeak. [aqtinstall](https://github.com/miurahr/aqtinstall) pobiera Qt do właściwego folderu:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Pierwsze polecenie budowania uruchamia testy, drugie umieszcza pakiet instalacyjny w `build\packages`.

| Folder | Zawartość |
|---|---|
| `plugins/doa_plugin` | Plugin i jego testy jednostkowe |
| `plugins/doa_testkit` | Steruje prawdziwym klientem TeamSpeak w testach end-to-end; tylko do prac nad pluginem |
| `plugins/hello_world` | Najmniejszy plugin, szablon dla nowych |
| `scripts` | Budowanie, instalacja, testy, tłumaczenia |
| `third_party` | SDK pluginów TeamSpeak i miejsce na Qt |

---

## Licencja

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Wolne oprogramowanie na licencji [GPL-3.0-only](../../LICENSE), bez żadnej gwarancji. Licencje bibliotek: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Informacje prawne

### 1. To nie jest produkt TeamSpeak

DOA Plugin for TeamSpeak 3 nie jest tworzony, polecany ani wspierany przez TeamSpeak Systems GmbH. TeamSpeak jest znakiem towarowym TeamSpeak Systems GmbH. [Znaki towarowe](../../TRADEMARKS.md)

### 2. Brak plików programu TeamSpeak

To repozytorium nie zawiera klienta ani serwera TeamSpeak. Zawiera publiczne SDK pluginów TeamSpeak, które należy do TeamSpeak i nie jest objęte licencją DOA Plugin.

### 3. Bez obchodzenia ograniczeń

Plugin nie obchodzi uprawnień, banów, haseł ani limitów licencyjnych serwera.

### 4. Twoja odpowiedzialność

Przestrzegaj zasad serwerów, na których jesteś. Akcje na wielu osobach, takie jak wyrzucanie, banowanie i usuwanie kanałów, dotykają prawdziwych ludzi. Program jest udostępniany bez żadnej gwarancji i używasz go na własne ryzyko. [Zastrzeżenia](../../DISCLAIMER.md)

### 5. Prywatność

Szczegółowe informacje znajdziesz w pliku [PRIVACY.md](../../PRIVACY.md).
