<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Ultima versione" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Gli strumenti che TeamSpeak 3 non ti ha mai dato, in un unico plugin open source: azioni su tante persone insieme, protezione per il tuo canale, strumenti per ban e canali, un registro chat, temi e molto altro. In 29 lingue.</p>
</div>

<div align="center">
  <p><b>🌐 Lingue 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <b>Italiano</b> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Le voci di DOA Plugin nel menu di un canale"> <img src="../images/settings.png" width="500" alt="La finestra delle impostazioni con il tema Dark"></p>

---

<a id="get-started"></a>
## Per iniziare

**Requisiti:** Windows (64 bit) e il client TeamSpeak 3, versione 3.6.

1. Scarica il file `.ts3_plugin` più recente dalla [pagina delle release](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Fai doppio clic sul file, premi **Install** e rispondi sì a entrambe le domande. TeamSpeak le pone prima di installare qualsiasi plugin.
3. Avvia TeamSpeak. Il menu **DOA Plugin** si trova nella barra dei menu e nel menu che si apre facendo clic destro su un canale o una persona.
4. Apri **DOA Plugin › Opzioni generali** per configurarlo. Lì trovi la lingua, il tema e tutto il resto.

> Quello che puoi fare su un server dipende sempre dai permessi che hai lì. Il plugin non può espellere, bannare o spostare nessuno, né leggere nulla, se tu non hai il permesso di farlo.

---

<a id="features"></a>
## Funzioni (clicca)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Azioni di massa</b></summary>

**Tutti sul server**

- **Poke a tutti i client**
- **Messaggio a tutti i client** — I testi lunghi vengono divisi in più messaggi
- **Messaggio offline a tutti i client** — Lo leggono anche se nel frattempo se ne sono andati
- **Messaggio a tutti i canali** — Visita ogni canale, ci scrive il tuo messaggio e ti riporta indietro
- **Sposta tutti i client nel mio canale**
- **Sposta gruppo server nel mio canale** — Oppure tutti quelli che non sono nel gruppo
- **Espelli tutti i client dai loro canali**
- **Espelli tutti i client dal server**
- **Banna tutti i client dal server**
- **Elimina tutti i canali** — Solo dopo che hai scritto `DELETE`

**Un canale (clic destro sul canale)**

- **Messaggio a tutti i client del canale**
- **Poke a tutti i client del canale**
- **Sposta client nel mio canale**
- **Sposta qui i client del mio canale**
- **Sposta qui tutti i client del server**
- **Sposta qui i client selezionati** — Prima seleziona più persone nell'albero del server con Ctrl o Maiusc, oppure trascinale insieme. Vengono spostate subito, senza un elenco da controllare
- **Dai potere di parola ai client del canale**
- **Espelli client dal canale**
- **Banna client dal canale** — Assegna loro il gruppo canale per i bannati e li rimuove dal canale
- **Espelli client dal server**
- **Banna client dal server**

**Il controllo resta a te**

- **Vedi chi viene colpito** — Ogni azione sulle persone mostra prima un loro elenco, per canale e con una ricerca. Togli la spunta a chi vuoi lasciare fuori. Tu non sei mai nell'elenco
- **Lista di fiducia** — Le persone e i gruppi in questa lista restano fuori da ogni azione di massa, a meno che non sia tu a selezionarli
- **Annulla l'ultimo ban di massa**
- **Annulla "Elimina tutti i canali"**
- **Annulla l'azione in corso**
- **Protezione anti-flood** — Invia i comandi uno alla volta, per i server su cui non puoi inviarne molti insieme

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Protezione</b></summary>

- **Anti-spostamento** — Ti riporta indietro quando qualcuno ti sposta o ti espelle da un canale. Scegli tu chi può spostarti e in quali canali
- **Tieni alla larga** — Tiene gli altri fuori dal canale in cui ti trovi: li rimanda indietro, li espelle, li silenzia per te o li avvisa soltanto
- **Anti-ingresso nel canale** — Lo stesso per qualsiasi canale tu scelga, ognuno con la propria regola. Chi continua a tornare può essere espulso dal server
- **Blocco spam** — Nasconde poke e messaggi vuoti, troppo lunghi, ripetuti, troppo frequenti o con parole che hai bloccato
- **Mostra messaggi bloccati** — Gli ultimi 50 messaggi nascosti si possono comunque leggere, quelli più vecchi sono in Registro chat
- **Avviso registrazione** — Ti avvisa quando qualcuno inizia a registrare e può disattivare il tuo microfono finché non smette

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notifiche</b></summary>

- **Notifiche canale** — Una riga in chat, un suono o una notifica di Windows quando qualcuno entra in un canale a tua scelta o ne esce. Può anche inviare un messaggio a chi entra
- **Avvisi amici** — Lo stesso quando un amico arriva su uno dei tuoi server o se ne va
- **Amici** — I tuoi amici, con un'etichetta e l'ultima volta che li hai visti

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Canali</b></summary>

- **Ricrea canali eliminati** — Il backup di ogni canale viene fatto in background. Un canale eliminato torna con le sue impostazioni, la descrizione, i permessi e i sottocanali
- **Fai subito il backup di questo canale**
- **Entra quando libero** — Entra in un canale pieno appena si libera un posto
- **Torna all'ultimo canale**
- **Copia nome del canale**
- **Copia descrizione del canale** — Con i suoi codici di formattazione

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Persone</b></summary>

- **Trova client** — Trova una persona su tutti i server connessi, anche con i nomi che usava prima. Un doppio clic ti porta nel suo canale
- **Cronologia nickname** — Tutti i nomi che hai visto usare a una persona, con le date e il server
- **Note sul client** — Le tue note e i tuoi tag su una persona. Li vedi solo tu
- **Segui / Smetti di seguire** — Ti sposta insieme a una persona, di canale in canale
- **Invia messaggio offline**
- **Invia messaggio offline per UID** — Per chi non è sul server
- **Aggiungi/Rimuovi gruppo server per ID**
- **Copia ID univoco**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Gestione elenco ban</b></summary>

- **Ricerca e ordinamento** — Per indirizzo IP, nome, ID univoco, ID myTeamSpeak, motivo o autore del ban
- **Aggiunta, modifica ed eliminazione dei ban** — Puoi eliminarne diversi, o tutti, in una volta sola
- **Banna dalla cronologia** — Banna qualcuno che ha già lasciato il server
- **Esportazione e importazione** — Porta i ban su un altro server o ne conserva una copia

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Registro chat</b></summary>

- **Conserva i tuoi messaggi** — Messaggi del server, dei canali e privati, più i poke, in un database sul tuo computer. Scegli tu i server, quanti messaggi e per quanto tempo
- **Ricerca full-text** — Anche per persona, server, tipo e data. Funziona senza connessione
- **Conversazioni** — Tutti i messaggi privati con una persona, in ordine
- **Esporta testo**, **Esporta HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Assenza e risposta automatica</b></summary>

- **Assenza automatica** — Dopo qualche minuto senza tastiera e mouse, o quando Windows è bloccato. Può silenziarti e spostarti nel canale AFK, e annulla tutto quando torni
- **Assente / Tornato** — A mano, dal menu o con una scorciatoia da tastiera
- **Risposta automatica** — Risponde a messaggi privati e poke con il tuo testo, solo mentre sei assente oppure sempre

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Strumenti</b></summary>

- **Cronologia connessioni** — Tutti i server che hai visitato, con l'indirizzo, il tuo nickname e le date. Con un doppio clic ti riconnetti
- **Info extra** — Altre righe nel pannello informazioni di TeamSpeak sul server, su un canale o su una persona. Scegli tu quali
- **Registro eventi** — Tutto ciò che TeamSpeak segnala ai plugin, in diretta, con un filtro
- **Console ServerQuery** — Invia comandi ServerQuery al server su cui sei
- **Espelli la mia vecchia connessione** — Quando ti connetti, rimuove la tua connessione precedente (scaduta o aperta da un altro computer) e ti ridà il tuo nickname

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Temi</b></summary>

- **Dark**, **Black** — Integrati. Cambiano l'intera finestra di TeamSpeak
- **I tuoi** — Duplica un tema e cambia i suoi 25 colori. Vedi subito ogni modifica
- **Normal** — L'aspetto originale di TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Generali</b></summary>

- **Lingua** — 29 lingue. Segue la lingua di Windows finché non ne scegli un'altra
- **Scorciatoie da tastiera** — Per le azioni che usi di più, in TeamSpeak sotto **Tools › Options › Hotkeys**
- **Comandi chat** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Backup impostazioni**, **Ripristina impostazioni**
- **Cerca una nuova versione una volta al giorno**

</details>

---

<a id="faq"></a>
## FAQ

**Un'azione non funziona.**
Probabilmente su quel server ti manca il permesso necessario. La chat mostra la risposta del server.

**Una voce del menu dice che non è disponibile.**
Quella parte ha avuto un errore e si è disattivata da sola, così TeamSpeak continua a funzionare. Riavvia TeamSpeak per usarla di nuovo e, per favore, [segnala il problema](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Come cambio la lingua?**
In **DOA Plugin › Opzioni generali › Lingua**. Non serve riavviare. Solo i nomi nell'elenco delle scorciatoie di TeamSpeak cambiano dopo un riavvio.

**Qualcosa suona male nella mia lingua.**
Per favore, [segnalalo](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). I testi sono in [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), un file per lingua.

**Un canale ricreato recupera la sua password?**
No. TeamSpeak non comunica le password dei canali ai plugin, quindi te ne viene chiesta una nuova.

**Il plugin invia i miei dati da qualche parte?**
No. Le impostazioni, il registro chat, le persone che hai visto e i backup dei canali sono file sul tuo computer, in `%APPDATA%\TS3Client\doa-plugin`. Per informazioni dettagliate, consulta [PRIVACY.md](../../PRIVACY.md).

**Mi avvisa delle nuove versioni?**
Sì. Ti mostra le novità e, se vuoi, installa da solo la nuova versione. Puoi disattivarlo in **DOA Plugin › Opzioni generali › Nuove versioni**.

**Come lo disinstallo?**
In TeamSpeak, sotto **Tools › Options › Addons**. I tuoi dati restano nella cartella indicata sopra finché non la elimini.

---

## Compilare dai sorgenti

Ti servono Visual Studio 2022 o i suoi Build Tools (con C++ e CMake), PowerShell 7, un client TeamSpeak 3 installato e Qt 5.15.2, la versione usata da TeamSpeak. [aqtinstall](https://github.com/miurahr/aqtinstall) scarica Qt nella cartella giusta:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Il primo comando di build esegue i test, il secondo mette il pacchetto di installazione in `build\packages`.

| Cartella | Contenuto |
|---|---|
| `plugins/doa_plugin` | Il plugin e i suoi test unitari |
| `plugins/doa_testkit` | Pilota un vero client TeamSpeak per i test end-to-end; solo per lo sviluppo |
| `plugins/hello_world` | Il plugin più piccolo, un modello per crearne di nuovi |
| `scripts` | Compilazione, installazione, test, traduzioni |
| `third_party` | L'SDK per plugin di TeamSpeak e il posto per Qt |

---

## Licenza

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Software libero con licenza [GPL-3.0-only](../../LICENSE), senza alcuna garanzia. Licenze delle librerie: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Note legali

### 1. Non è un prodotto TeamSpeak

DOA Plugin for TeamSpeak 3 non è realizzato, approvato né supportato da TeamSpeak Systems GmbH. TeamSpeak è un marchio di TeamSpeak Systems GmbH. [Marchi](../../TRADEMARKS.md)

### 2. Nessun file del programma TeamSpeak

Questo repository non contiene il client né il server TeamSpeak. Contiene l'SDK pubblico per plugin di TeamSpeak, che appartiene a TeamSpeak e non è coperto dalla licenza di DOA Plugin.

### 3. Non aggira restrizioni

Il plugin non aggira permessi, ban, password o limiti di licenza di un server.

### 4. La tua responsabilità

Rispetta le regole dei server su cui sei. Le azioni su tante persone, come espulsioni, ban e canali eliminati, colpiscono persone reali. Il programma è fornito senza alcuna garanzia e lo usi a tuo rischio. [Esclusione di responsabilità](../../DISCLAIMER.md)

### 5. Privacy

Per informazioni dettagliate, consulta [PRIVACY.md](../../PRIVACY.md).
