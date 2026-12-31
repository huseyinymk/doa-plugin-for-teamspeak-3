<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Dernière version" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Les outils que TeamSpeak 3 ne vous a jamais donnés, réunis dans un seul plugin open source : actions sur de nombreuses personnes à la fois, protection de votre salon, outils pour les bannissements et les salons, journal de discussion, thèmes et bien plus encore. En 29 langues.</p>
</div>

<div align="center">
  <p><b>🌐 Langues 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><b>Français</b> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Les entrées de DOA Plugin dans le menu d'un salon"> <img src="../images/settings.png" width="500" alt="La fenêtre des réglages avec le thème Dark"></p>

---

<a id="get-started"></a>
## Premiers pas

**Configuration requise :** Windows (64 bits) et le client TeamSpeak 3, version 3.6.

1. Téléchargez le fichier `.ts3_plugin` le plus récent depuis la [page des versions](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Double-cliquez dessus, cliquez sur **Install** et répondez « Oui » aux deux questions. TeamSpeak les pose avant l'installation de chaque plugin.
3. Lancez TeamSpeak. Le menu **DOA Plugin** se trouve dans la barre de menus, ainsi que dans le menu qui s'ouvre quand vous faites un clic droit sur un salon ou une personne.
4. Ouvrez **DOA Plugin › Options générales** pour le configurer. La langue, le thème et tout le reste s'y trouvent.

> Ce que vous pouvez faire sur un serveur dépend toujours des permissions que vous y avez. Le plugin ne peut ni expulser, ni bannir, ni déplacer qui que ce soit, ni lire quoi que ce soit, si vous n'en avez pas le droit.

---

<a id="features"></a>
## Fonctionnalités (cliquez)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Actions groupées</b></summary>

**Tout le monde sur le serveur**

- **Poke à tous les clients**
- **Message à tous les clients** — Les textes longs sont répartis en plusieurs messages
- **Message hors ligne à tous les clients** — Ils le liront même s'ils sont partis entre-temps
- **Message à tous les salons** — Passe par chaque salon, y écrit votre message et vous ramène
- **Déplacer tous les clients dans mon salon**
- **Déplacer un groupe de serveur dans mon salon** — Ou tous ceux qui ne sont pas dans le groupe
- **Expulser tous les clients de leurs salons**
- **Expulser tous les clients du serveur**
- **Bannir tous les clients du serveur**
- **Supprimer tous les salons** — Seulement une fois que vous avez tapé `DELETE`

**Un salon (clic droit dessus)**

- **Message à tous les clients du salon**
- **Poke à tous les clients du salon**
- **Déplacer des clients dans mon salon**
- **Déplacer ici les clients de mon salon**
- **Déplacer ici tous les clients du serveur**
- **Déplacer ici les clients sélectionnés** — Sélectionnez d'abord plusieurs personnes dans l'arbre du serveur avec Ctrl ou Maj, ou faites-les glisser ensemble. Elles sont déplacées aussitôt, sans liste à vérifier
- **Donner la puissance de parole aux clients du salon**
- **Expulser des clients du salon**
- **Bannir des clients du salon** — Leur attribue le groupe de salon des personnes bannies et les retire du salon
- **Expulser des clients du serveur**
- **Bannir des clients du serveur**

**Vous gardez le contrôle**

- **Vous voyez qui est concerné** — Chaque action sur des personnes affiche d'abord leur liste, par salon et avec une recherche. Décochez celles que vous voulez laisser de côté. Vous n'êtes jamais vous-même dans la liste
- **Liste de confiance** — Les personnes et les groupes qui y figurent sont exclus de toutes les actions groupées, sauf si vous les cochez
- **Annuler le dernier bannissement groupé**
- **Annuler la suppression de tous les salons**
- **Annuler l'action en cours**
- **Protection anti-flood** — Envoie les commandes une par une, pour les serveurs où vous ne pouvez pas en envoyer beaucoup à la fois

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Protection</b></summary>

- **Anti-déplacement** — Vous ramène quand quelqu'un vous déplace ou vous expulse d'un salon. Vous choisissez qui peut vous déplacer, et vers quels salons
- **Tenir à l'écart** — Tient les autres à l'écart du salon où vous êtes : les renvoie d'où ils viennent, les expulse, les rend muets pour vous ou se contente de les avertir
- **Anti-entrée dans le salon** — La même chose pour n'importe quel salon de votre choix, chacun avec sa propre règle. Ceux qui reviennent sans cesse peuvent être expulsés du serveur
- **Bloqueur de spam** — Masque les pokes et les messages vides, trop longs, répétés, trop fréquents ou contenant des mots que vous bloquez
- **Afficher les messages bloqués** — Les 50 derniers messages masqués restent lisibles, les plus anciens se trouvent dans Journal de discussion
- **Alerte d'enregistrement** — Vous avertit quand quelqu'un commence à enregistrer, et peut couper votre micro jusqu'à la fin de l'enregistrement

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notifications</b></summary>

- **Notifications de salon** — Une ligne dans la discussion, un son ou une notification Windows quand quelqu'un rejoint ou quitte un salon de votre choix. Peut aussi envoyer un message à la personne qui arrive
- **Alertes amis** — La même chose quand un ami arrive sur l'un de vos serveurs ou le quitte
- **Amis** — Vos amis, avec un libellé et la dernière fois que vous les avez vus

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Salons</b></summary>

- **Recréer les salons supprimés** — Chaque salon est sauvegardé en arrière-plan. Un salon supprimé revient avec ses réglages, sa description, ses permissions et ses sous-salons
- **Sauvegarder ce salon maintenant**
- **Rejoindre dès que libre** — Vous fait entrer dans un salon plein dès qu'une place se libère
- **Retour au dernier salon**
- **Copier le nom du salon**
- **Copier la description du salon** — Avec ses codes de mise en forme

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Personnes</b></summary>

- **Rechercher un client** — Retrouve une personne sur tous les serveurs connectés, même par ses anciens pseudos. Un double-clic vous emmène dans son salon
- **Historique des pseudos** — Tous les pseudos sous lesquels vous avez vu une personne, avec les dates et le serveur
- **Notes sur le client** — Vos propres notes et étiquettes sur une personne. Vous seul les voyez
- **Suivre / ne plus suivre** — Vous fait suivre une personne de salon en salon
- **Envoyer un message hors ligne**
- **Envoyer un message hors ligne par UID** — Pour les personnes qui ne sont pas sur le serveur
- **Ajouter/retirer un groupe de serveur par ID**
- **Copier l'ID unique**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Gestionnaire des bannissements</b></summary>

- **Recherche et tri** — Par adresse IP, nom, ID unique, ID myTeamSpeak, motif ou auteur du bannissement
- **Ajout, modification et suppression de bannissements** — Vous pouvez en supprimer plusieurs, ou tous, d'un coup
- **Bannir depuis l'historique** — Bannit quelqu'un qui a déjà quitté le serveur
- **Export et import** — Pour transférer les bannissements vers un autre serveur ou en garder une copie

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Journal de discussion</b></summary>

- **Conserve vos messages** — Messages de serveur, de salon et privés, ainsi que les pokes, dans une base de données sur votre ordinateur. Vous choisissez les serveurs, le nombre de messages et la durée de conservation
- **Recherche en texte intégral** — Également par personne, serveur, type et date. Fonctionne sans connexion
- **Conversations** — Tous les messages privés échangés avec une personne, dans l'ordre
- **Exporter en texte**, **Exporter en HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Absence et réponse automatique</b></summary>

- **Absence automatique** — Après quelques minutes sans clavier ni souris, ou quand Windows est verrouillé. Peut vous rendre muet et vous déplacer dans le salon AFK, puis annule tout à votre retour
- **Absent / de retour** — À la main, depuis le menu ou avec un raccourci clavier
- **Réponse automatique** — Répond aux messages privés et aux pokes avec votre texte, seulement pendant votre absence ou en permanence

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Outils</b></summary>

- **Historique des connexions** — Tous les serveurs que vous avez visités, avec leur adresse, votre pseudo et les dates. Un double-clic vous y reconnecte
- **Infos supplémentaires** — Des lignes en plus dans le panneau d'informations de TeamSpeak sur le serveur, un salon ou une personne. Vous choisissez lesquelles
- **Journal des événements** — Tout ce que TeamSpeak signale aux plugins, en direct, avec un filtre
- **Console ServerQuery** — Envoie des commandes ServerQuery au serveur sur lequel vous êtes
- **Expulsion de mon ancienne connexion** — Quand vous vous connectez, retire votre propre connexion plus ancienne (expirée ou ouverte sur un autre ordinateur) et vous rend votre pseudo

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Thèmes</b></summary>

- **Dark**, **Black** — Intégrés. Ils changent toute la fenêtre de TeamSpeak
- **Les vôtres** — Dupliquez un thème et changez ses 25 couleurs. Chaque changement est visible immédiatement
- **Normal** — L'apparence d'origine de TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Général</b></summary>

- **Langue** — 29 langues. Suit la langue de Windows tant que vous n'en choisissez pas une autre
- **Raccourcis clavier** — Pour les actions que vous utilisez le plus, dans TeamSpeak, sous **Tools › Options › Hotkeys**
- **Commandes de discussion** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Sauvegarder les réglages**, **Restaurer les réglages**
- **Chercher une nouvelle version une fois par jour**

</details>

---

<a id="faq"></a>
## FAQ

**Une action ne fonctionne pas.**
Il vous manque probablement la permission nécessaire sur ce serveur. La discussion affiche la réponse du serveur.

**Une entrée du menu indique qu'elle n'est pas disponible.**
Cette partie a rencontré une erreur et s'est désactivée d'elle-même pour que TeamSpeak continue de fonctionner. Redémarrez TeamSpeak pour l'utiliser à nouveau et, s'il vous plaît, [signalez le problème](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Comment changer la langue ?**
Sous **DOA Plugin › Options générales › Langue**. Aucun redémarrage n'est nécessaire. Seuls les noms dans la liste des raccourcis de TeamSpeak changent après un redémarrage.

**Un texte sonne faux dans ma langue.**
[Signalez-le](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues), s'il vous plaît. Les textes se trouvent dans [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), un fichier par langue.

**Un salon recréé retrouve-t-il son mot de passe ?**
Non. TeamSpeak ne communique pas les mots de passe des salons aux plugins ; un nouveau vous est donc demandé.

**Le plugin envoie-t-il mes données quelque part ?**
Non. Les réglages, le journal de discussion, les personnes que vous avez vues et les sauvegardes de salons sont des fichiers sur votre ordinateur, dans `%APPDATA%\TS3Client\doa-plugin`. Pour des informations détaillées, consultez [PRIVACY.md](../../PRIVACY.md).

**Me prévient-il des nouvelles versions ?**
Oui. Il vous montre les nouveautés et, si vous le voulez, installe lui-même la nouvelle version. Vous pouvez désactiver cette recherche sous **DOA Plugin › Options générales › Nouvelles versions**.

**Comment le désinstaller ?**
Dans TeamSpeak, sous **Tools › Options › Addons**. Vos données restent dans le dossier indiqué plus haut tant que vous ne le supprimez pas.

---

## Compiler depuis les sources

Il vous faut Visual Studio 2022 ou ses Build Tools (avec C++ et CMake), PowerShell 7, un client TeamSpeak 3 installé et Qt 5.15.2, la version qu'utilise TeamSpeak. [aqtinstall](https://github.com/miurahr/aqtinstall) télécharge Qt dans le bon dossier :

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

La première commande de compilation lance les tests, la seconde place le paquet d'installation dans `build\packages`.

| Dossier | Contenu |
|---|---|
| `plugins/doa_plugin` | Le plugin et ses tests unitaires |
| `plugins/doa_testkit` | Pilote un vrai client TeamSpeak pour les tests de bout en bout ; uniquement pour le développement |
| `plugins/hello_world` | Le plus petit plugin, un modèle pour en créer d'autres |
| `scripts` | Compilation, installation, tests, traductions |
| `third_party` | Le SDK de plugins de TeamSpeak, et l'emplacement pour Qt |

---

## Licence

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Logiciel libre sous licence [GPL-3.0-only](../../LICENSE), sans aucune garantie. Licences des bibliothèques&nbsp;: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Informations légales

### 1. Pas un produit TeamSpeak

DOA Plugin for TeamSpeak 3 n'est ni conçu, ni approuvé, ni pris en charge par TeamSpeak Systems GmbH. TeamSpeak est une marque de TeamSpeak Systems GmbH. [Marques](../../TRADEMARKS.md)

### 2. Aucun fichier du programme TeamSpeak

Ce dépôt ne contient ni le client ni le serveur TeamSpeak. Il contient le SDK de plugins public de TeamSpeak, qui appartient à TeamSpeak et n'est pas couvert par la licence de DOA Plugin.

### 3. Aucun contournement

Le plugin ne contourne pas les permissions, les bannissements, les mots de passe ni les limites de licence d'un serveur.

### 4. Votre responsabilité

Respectez les règles des serveurs où vous êtes. Les actions sur de nombreuses personnes, comme les expulsions, les bannissements et les suppressions de salons, touchent de vraies personnes. Le programme est fourni sans aucune garantie, et vous l'utilisez à vos risques et périls. [Avis de non-responsabilité](../../DISCLAIMER.md)

### 5. Confidentialité

Pour des informations détaillées, consultez [PRIVACY.md](../../PRIVACY.md).
