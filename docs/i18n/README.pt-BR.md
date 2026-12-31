<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Última versão" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>As ferramentas que o TeamSpeak 3 nunca deu a você, em um único plugin de código aberto: ações em muitas pessoas de uma vez, proteção para o seu canal, ferramentas de ban e de canal, um log de chat, temas e muito mais. Em 29 idiomas.</p>
</div>

<div align="center">
  <p><b>🌐 Idiomas 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><b>Português (Brasil)</b> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Os itens do DOA Plugin no menu de um canal"> <img src="../images/settings.png" width="500" alt="A janela de configurações com o tema Dark"></p>

---

<a id="get-started"></a>
## Primeiros passos

**Requisitos:** Windows (64 bits) e o cliente TeamSpeak 3, versão 3.6.

1. Baixe o arquivo `.ts3_plugin` mais recente na [página de versões](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Clique duas vezes nele, clique em **Install** e responda sim às duas perguntas. O TeamSpeak faz essas perguntas antes de instalar qualquer plugin.
3. Abra o TeamSpeak. O menu **DOA Plugin** fica na barra de menus e no menu que aparece quando você clica com o botão direito em um canal ou em uma pessoa.
4. Abra **DOA Plugin › Opções gerais** para configurá-lo. O idioma, o tema e todo o resto estão lá.

> O que você pode fazer em um servidor continua dependendo das suas permissões nele. O plugin não consegue expulsar, banir ou mover ninguém, nem ler nada, se você não tiver permissão para isso.

---

<a id="features"></a>
## Recursos (clique)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ações em massa</b></summary>

**Todos no servidor**

- **Cutucar todos os clientes**
- **Mensagem para todos os clientes** — Textos longos são divididos em várias mensagens
- **Mensagem offline para todos os clientes** — Eles leem a mensagem mesmo que já tenham saído
- **Mensagem para todos os canais** — Visita cada canal, escreve sua mensagem nele e traz você de volta
- **Mover todos os clientes para meu canal**
- **Mover grupo de servidor para meu canal** — Ou todos os que não estão no grupo
- **Expulsar todos os clientes dos canais**
- **Expulsar todos os clientes do servidor**
- **Banir todos os clientes do servidor**
- **Excluir todos os canais** — Só depois que você digitar `DELETE`

**Um canal (clique com o botão direito nele)**

- **Mensagem para todos os clientes do canal**
- **Cutucar todos os clientes do canal**
- **Mover clientes para meu canal**
- **Mover os clientes do meu canal para cá**
- **Mover todos os clientes do servidor para cá**
- **Mover clientes selecionados para cá** — Primeiro selecione várias pessoas na árvore do servidor com Ctrl ou Shift, ou arraste todas juntas. Elas são movidas na hora, sem uma lista para conferir
- **Conceder talk power aos clientes do canal**
- **Expulsar clientes do canal**
- **Banir clientes do canal** — Dá a eles o grupo de canal para banidos e os remove do canal
- **Expulsar clientes do servidor**
- **Banir clientes do servidor**

**Você continua no controle**

- **Você vê quem será afetado** — Toda ação sobre pessoas mostra primeiro uma lista delas, por canal e com busca. Desmarque quem você quiser deixar de fora. Você nunca aparece na lista
- **Lista de confiança** — As pessoas e os grupos que estão nela ficam de fora de todas as ações em massa, a menos que você os marque
- **Desfazer último ban em massa**
- **Desfazer exclusão de todos os canais**
- **Cancelar ação em execução**
- **Proteção contra flood** — Envia os comandos um a um, para servidores em que não é permitido enviar muitos de uma vez

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Proteção</b></summary>

- **Anti-movimentação** — Traz você de volta quando alguém move ou expulsa você de um canal. Você escolhe quem pode mover você e para quais canais
- **Guarda-canal** — Mantém os outros fora do canal em que você está: manda de volta, expulsa, silencia para você ou só avisa
- **Anti-entrada no canal** — O mesmo para qualquer canal que você escolher, cada um com sua própria regra. Quem continuar voltando pode ser expulso do servidor
- **Bloqueador de spam** — Oculta cutucadas e mensagens vazias, longas demais, repetidas, frequentes demais ou com palavras que você bloqueou
- **Mostrar mensagens bloqueadas** — As últimas 50 mensagens ocultadas ainda podem ser lidas; as mais antigas estão em Log de chat
- **Alerta de gravação** — Avisa quando alguém começa a gravar e pode silenciar seu microfone até a gravação parar

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notificações</b></summary>

- **Notificador de canal** — Uma linha no chat, um som ou uma notificação do Windows quando alguém entra em um canal que você escolher ou sai dele. Também pode enviar uma mensagem para quem entrar
- **Notificador de amigos** — O mesmo quando um amigo entra em um dos seus servidores ou sai dele
- **Amigos** — Seus amigos, com um rótulo e a última vez que você os viu

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Canais</b></summary>

- **Recriar canais excluídos** — O backup de todos os canais é feito em segundo plano. Um canal excluído volta com suas configurações, descrição, permissões e subcanais
- **Fazer backup deste canal agora**
- **Entrar quando houver vaga** — Entra em um canal cheio assim que surge um lugar
- **Voltar ao último canal**
- **Copiar nome do canal**
- **Copiar descrição do canal** — Com os códigos de formatação

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Pessoas</b></summary>

- **Localizar cliente** — Encontra uma pessoa em todos os servidores conectados, também por nomes que ela já usou. Um clique duplo leva você ao canal dela
- **Histórico de apelidos** — Todos os nomes que você já viu uma pessoa usar, com as datas e o servidor
- **Notas do cliente** — Suas próprias notas e etiquetas sobre uma pessoa. Só você as vê
- **Seguir / deixar de seguir** — Acompanha uma pessoa de canal em canal
- **Enviar mensagem offline**
- **Enviar mensagem offline por ID único** — Para quem não está no servidor
- **Adicionar/remover grupo de servidor por ID**
- **Copiar ID único**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Gerenciador de bans</b></summary>

- **Buscar e ordenar** — Por endereço IP, nome, ID único, ID myTeamSpeak, motivo ou quem baniu
- **Adicionar, alterar e excluir bans** — Vários ou todos podem ser excluídos de uma vez
- **Banir a partir do histórico** — Bane alguém que já saiu do servidor
- **Exportar e importar** — Leva os bans para outro servidor ou guarda uma cópia deles

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Log de chat</b></summary>

- **Guarda suas mensagens** — Mensagens de servidor, de canal e privadas, além das cutucadas, em um banco de dados no seu computador. Você escolhe os servidores, quantas mensagens e por quanto tempo
- **Busca no texto completo** — Também por pessoa, servidor, tipo e data. Funciona sem conexão
- **Conversas** — Todas as mensagens privadas com uma pessoa, em ordem
- **Exportar texto**, **Exportar HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ausência e resposta automática</b></summary>

- **Ausência automática** — Depois de alguns minutos sem teclado e mouse, ou quando o Windows é bloqueado. Pode silenciar você e mover você para o canal AFK, e desfaz tudo quando você volta
- **Marcar ausente / voltar** — Manualmente, pelo menu ou com uma tecla de atalho
- **Resposta automática** — Responde a mensagens privadas e cutucadas com o seu texto, só enquanto você está ausente ou sempre

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ferramentas</b></summary>

- **Histórico de conexões** — Todos os servidores em que você esteve, com o endereço, seu apelido e as datas. Um clique duplo conecta de novo
- **Informações extras** — Mais linhas no painel de informações do TeamSpeak sobre o servidor, um canal ou uma pessoa. Você escolhe quais
- **Log de eventos** — Tudo o que o TeamSpeak informa aos plugins, ao vivo, com um filtro
- **Console Query** — Envia comandos ServerQuery para o servidor em que você está
- **Expulsar conexão antiga** — Quando você se conecta, remove sua própria conexão mais antiga (que caiu ou foi aberta em outro computador) e devolve seu apelido

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Temas</b></summary>

- **Dark**, **Black** — Integrados. Mudam toda a janela do TeamSpeak
- **Os seus** — Duplique um tema e mude as 25 cores dele. Você vê cada mudança na hora
- **Normal** — A aparência original do TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Geral</b></summary>

- **Idioma** — 29 idiomas. Segue o idioma do Windows até você escolher outro
- **Teclas de atalho** — Para as ações que você mais usa, no TeamSpeak, em **Tools › Options › Hotkeys**
- **Comandos de chat** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Fazer backup das configurações**, **Restaurar configurações**
- **Procurar uma nova versão uma vez por dia**

</details>

---

<a id="faq"></a>
## Perguntas frequentes

**Uma ação não funciona.**
Provavelmente você não tem a permissão necessária nesse servidor. O chat mostra o que o servidor respondeu.

**Um item do menu diz que está indisponível.**
Essa parte teve um erro e se desativou sozinha, para que o TeamSpeak continue funcionando. Reinicie o TeamSpeak para usá-la de novo e, por favor, [informe o problema](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Como mudo o idioma?**
Em **DOA Plugin › Opções gerais › Idioma**. Não é preciso reiniciar. Só os nomes na lista de teclas de atalho do TeamSpeak mudam depois de reiniciar.

**Algo soa errado no meu idioma.**
Por favor, [avise aqui](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Os textos estão em [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), um arquivo por idioma.

**Um canal recriado recebe a senha de volta?**
Não. O TeamSpeak não fornece as senhas dos canais aos plugins, então você precisa informar uma nova.

**O plugin envia meus dados para algum lugar?**
Não. As configurações, o log de chat, as pessoas que você viu e os backups dos canais são arquivos no seu computador, em `%APPDATA%\TS3Client\doa-plugin`. Para informações detalhadas, consulte [PRIVACY.md](../../PRIVACY.md).

**Ele me avisa sobre novas versões?**
Sim. Ele mostra as novidades e, se você quiser, instala sozinho a nova versão. Você pode desativar isso em **DOA Plugin › Opções gerais › Novas versões**.

**Como faço para remover o plugin?**
No TeamSpeak, em **Tools › Options › Addons**. Seus dados continuam na pasta indicada acima até você excluí-la.

---

## Compilar a partir do código-fonte

Você precisa do Visual Studio 2022 ou das Build Tools dele (com C++ e CMake), do PowerShell 7, de um cliente TeamSpeak 3 instalado e do Qt 5.15.2, a versão que o TeamSpeak usa. O [aqtinstall](https://github.com/miurahr/aqtinstall) baixa o Qt para a pasta certa:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

O primeiro comando de compilação executa os testes, o segundo coloca o pacote de instalação em `build\packages`.

| Pasta | Conteúdo |
|---|---|
| `plugins/doa_plugin` | O plugin e seus testes unitários |
| `plugins/doa_testkit` | Controla um cliente TeamSpeak real para os testes de ponta a ponta; apenas para desenvolvimento |
| `plugins/hello_world` | O menor plugin, um modelo para criar outros |
| `scripts` | Compilação, instalação, testes, traduções |
| `third_party` | O SDK de plugins do TeamSpeak e o lugar do Qt |

---

## Licença

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Software livre sob a licença [GPL-3.0-only](../../LICENSE), sem nenhuma garantia. Licenças das bibliotecas: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Avisos legais

### 1. Não é um produto da TeamSpeak

O DOA Plugin for TeamSpeak 3 não é desenvolvido nem endossado pela TeamSpeak Systems GmbH, nem recebe suporte dela. TeamSpeak é uma marca da TeamSpeak Systems GmbH. [Marcas registradas](../../TRADEMARKS.md)

### 2. Sem arquivos do programa TeamSpeak

Este repositório não contém o cliente nem o servidor do TeamSpeak. Ele contém o SDK público de plugins do TeamSpeak, que pertence à TeamSpeak e não é coberto pela licença do DOA Plugin.

### 3. Sem burlar restrições

O plugin não burla permissões, bans, senhas nem limites de licença de um servidor.

### 4. Sua responsabilidade

Siga as regras dos servidores em que você está. Ações em muitas pessoas, como expulsões, bans e canais excluídos, atingem pessoas reais. O programa vem sem nenhuma garantia, e você o usa por sua conta e risco. [Isenção de responsabilidade](../../DISCLAIMER.md)

### 5. Privacidade

Para informações detalhadas, consulte [PRIVACY.md](../../PRIVACY.md).
