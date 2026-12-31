<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Última versión" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Las herramientas que TeamSpeak 3 nunca te dio, en un solo plugin de código abierto: acciones sobre muchas personas a la vez, protección para tu canal, herramientas para baneos y canales, un registro de chat, temas y mucho más. En 29 idiomas.</p>
</div>

<div align="center">
  <p><b>🌐 Idiomas 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <b>Español</b> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Las entradas de DOA Plugin en el menú de un canal"> <img src="../images/settings.png" width="500" alt="La ventana de ajustes con el tema Dark"></p>

---

<a id="get-started"></a>
## Primeros pasos

**Requisitos:** Windows (64 bits) y el cliente TeamSpeak 3, versión 3.6.

1. Descarga el archivo `.ts3_plugin` más reciente desde la [página de versiones](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Haz doble clic en él, pulsa **Install** y responde que sí a las dos preguntas. TeamSpeak las hace antes de instalar cualquier plugin.
3. Inicia TeamSpeak. El menú **DOA Plugin** está en la barra de menús y en el menú que se abre al hacer clic derecho en un canal o una persona.
4. Abre **DOA Plugin › Opciones generales** para configurarlo. Ahí están el idioma, el tema y todo lo demás.

> Lo que puedes hacer en un servidor sigue dependiendo de los permisos que tengas en él. El plugin no puede expulsar, banear ni mover a nadie, ni leer nada, si tú no tienes permiso para hacerlo.

---

<a id="features"></a>
## Funciones (haz clic)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Acciones masivas</b></summary>

**Todos en el servidor**

- **Poke a todos los clientes**
- **Mensaje a todos los clientes** — Los textos largos se reparten en varios mensajes
- **Mensaje sin conexión a todos los clientes** — Lo leerán aunque para entonces ya se hayan ido
- **Mensaje a todos los canales** — Pasa por todos los canales, escribe tu mensaje en cada uno y te trae de vuelta
- **Mover a todos los clientes a mi canal**
- **Mover grupo de servidor a mi canal** — O a todos los que no están en el grupo
- **Expulsar a todos los clientes de sus canales**
- **Expulsar a todos los clientes del servidor**
- **Banear a todos los clientes del servidor**
- **Eliminar todos los canales** — Solo después de que escribas `DELETE`

**Un canal (clic derecho en él)**

- **Mensaje a todos los clientes del canal**
- **Poke a todos los clientes del canal**
- **Mover clientes a mi canal**
- **Mover aquí a los clientes de mi canal**
- **Mover aquí a todos los clientes del servidor**
- **Mover aquí a los clientes seleccionados** — Primero selecciona a varias personas en el árbol del servidor con Ctrl o Mayús, o arrástralas todas juntas. Se mueven al instante, sin una lista que revisar
- **Dar poder de habla a los clientes del canal**
- **Expulsar clientes del canal**
- **Banear clientes del canal** — Les asigna el grupo de canal para baneados y los saca del canal
- **Expulsar clientes del servidor**
- **Banear clientes del servidor**

**Tú tienes el control**

- **Ves a quién afecta** — Cada acción sobre personas muestra primero una lista de ellas, por canal y con buscador. Desmarca a quien quieras dejar fuera. Tú nunca apareces en la lista
- **Lista de confianza** — Las personas y los grupos que están en ella quedan fuera de todas las acciones masivas, salvo que los marques
- **Deshacer el último baneo masivo**
- **Deshacer "Eliminar todos los canales"**
- **Cancelar la acción en curso**
- **Protección antiflood** — Envía los comandos uno a uno, para servidores donde no puedes enviar muchos a la vez

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Protección</b></summary>

- **Antimovimiento** — Te devuelve a tu canal cuando alguien te mueve o te expulsa de él. Tú eliges quién puede moverte y a qué canales
- **Mantener alejados** — Mantiene a los demás fuera del canal en el que estás: los devuelve a donde estaban, los expulsa, los silencia para ti o solo les avisa
- **Antientrada al canal** — Lo mismo para cualquier canal que elijas, cada uno con su propia regla. A quien vuelva una y otra vez se le puede expulsar del servidor
- **Bloqueador de spam** — Oculta los pokes y mensajes vacíos, demasiado largos, repetidos, demasiado frecuentes o con palabras que bloqueas
- **Mostrar mensajes bloqueados** — Los últimos 50 mensajes ocultados se pueden seguir leyendo; los más antiguos están en Registro de chat
- **Aviso de grabación** — Te avisa cuando alguien empieza a grabar y puede silenciar tu micrófono hasta que pare

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Notificaciones</b></summary>

- **Avisos de canal** — Una línea en el chat, un sonido o una notificación de Windows cuando alguien entra en un canal que elijas o sale de él. También puede enviar un mensaje a quien entre
- **Avisos de amigos** — Lo mismo cuando un amigo entra en uno de tus servidores o sale de él
- **Amigos** — Tus amigos, con una etiqueta y la última vez que los viste

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Canales</b></summary>

- **Recrear canales eliminados** — Se guarda una copia de cada canal en segundo plano. Un canal eliminado vuelve con sus ajustes, descripción, permisos y subcanales
- **Guardar copia de este canal ahora**
- **Entrar cuando haya sitio** — Entra en un canal lleno en cuanto queda un hueco
- **Volver al último canal**
- **Copiar nombre del canal**
- **Copiar descripción del canal** — Con sus códigos de formato

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Personas</b></summary>

- **Buscar cliente** — Encuentra a una persona en todos los servidores conectados, también por nombres que usó antes. Un doble clic te lleva a su canal
- **Historial de apodos** — Todos los nombres que has visto usar a una persona, con las fechas y el servidor
- **Notas del cliente** — Tus propias notas y etiquetas sobre una persona. Solo las ves tú
- **Seguir / dejar de seguir** — Te lleva detrás de una persona de canal en canal
- **Enviar mensaje sin conexión**
- **Enviar mensaje sin conexión por UID** — Para personas que no están en el servidor
- **Añadir/quitar grupo de servidor por ID**
- **Copiar ID único**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Gestor de baneos</b></summary>

- **Buscar y ordenar** — Por dirección IP, nombre, ID único, ID de myTeamSpeak, motivo o autor del baneo
- **Añadir, cambiar y eliminar baneos** — Se pueden eliminar varios o todos a la vez
- **Banear desde el historial** — Banea a alguien que ya ha salido del servidor
- **Exportar e importar** — Lleva los baneos a otro servidor o guarda una copia de ellos

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Registro de chat</b></summary>

- **Guarda tus mensajes** — Mensajes de servidor, de canal y privados, y también los pokes, en una base de datos en tu equipo. Tú eliges los servidores, cuántos mensajes y durante cuánto tiempo
- **Búsqueda de texto completo** — También por persona, servidor, tipo y fecha. Funciona sin conexión
- **Conversaciones** — Todos los mensajes privados con una persona, en orden
- **Exportar texto**, **Exportar HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ausencia y respuesta automática</b></summary>

- **Ausencia automática** — Tras unos minutos sin usar el teclado ni el ratón, o cuando se bloquea Windows. Puede silenciarte y moverte al canal AFK, y lo deshace todo cuando vuelves
- **Ausente / de vuelta** — A mano, desde el menú o con un atajo de teclado
- **Respuesta automática** — Responde a los mensajes privados y a los pokes con tu texto, solo mientras estás ausente o siempre

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Herramientas</b></summary>

- **Historial de conexiones** — Todos los servidores en los que has estado, con su dirección, tu apodo y las fechas. Haz doble clic para volver a conectarte
- **Información extra** — Más líneas en el panel de información de TeamSpeak sobre el servidor, un canal o una persona. Tú eliges cuáles
- **Registro de eventos** — Todo lo que TeamSpeak comunica a los plugins, en directo y con un filtro
- **Consola ServerQuery** — Envía comandos de ServerQuery al servidor en el que estás
- **Expulsar mi conexión anterior** — Cuando te conectas, quita tu propia conexión anterior (caída o abierta en otro equipo) y te devuelve tu apodo

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Temas</b></summary>

- **Dark**, **Black** — Integrados. Cambian toda la ventana de TeamSpeak
- **Los tuyos** — Duplica un tema y cambia sus 25 colores. Ves cada cambio al momento
- **Normal** — El aspecto propio de TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>General</b></summary>

- **Idioma** — 29 idiomas. Usa el idioma de Windows hasta que elijas otro
- **Atajos de teclado** — Para las acciones que más usas, en TeamSpeak, dentro de **Tools › Options › Hotkeys**
- **Comandos de chat** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Guardar copia de ajustes**, **Restaurar ajustes**
- **Buscar una nueva versión una vez al día**

</details>

---

<a id="faq"></a>
## Preguntas frecuentes

**Una acción no funciona.**
Probablemente no tienes el permiso necesario en ese servidor. El chat muestra lo que respondió el servidor.

**Una entrada del menú dice que no está disponible.**
Esa parte tuvo un error y se desactivó sola para que TeamSpeak siga funcionando. Reinicia TeamSpeak para volver a usarla y, por favor, [informa del error](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**¿Cómo cambio el idioma?**
En **DOA Plugin › Opciones generales › Idioma**. No hace falta reiniciar. Solo los nombres de la lista de atajos de teclado de TeamSpeak cambian después de un reinicio.

**Algo suena mal en mi idioma.**
Por favor, [avisa aquí](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Los textos están en [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), un archivo por idioma.

**¿Un canal recreado recupera su contraseña?**
No. TeamSpeak no da las contraseñas de los canales a los plugins, así que se te pide una nueva.

**¿El plugin envía mis datos a algún sitio?**
No. Los ajustes, el registro de chat, las personas que has visto y las copias de seguridad de los canales son archivos en tu equipo, en `%APPDATA%\TS3Client\doa-plugin`. Para información detallada, consulta [PRIVACY.md](../../PRIVACY.md).

**¿Me avisa de las nuevas versiones?**
Sí. Te muestra las novedades y, si quieres, instala él mismo la nueva versión. Puedes desactivarlo en **DOA Plugin › Opciones generales › Nuevas versiones**.

**¿Cómo lo desinstalo?**
En TeamSpeak, en **Tools › Options › Addons**. Tus datos se quedan en la carpeta indicada arriba hasta que la elimines.

---

## Compilar desde el código fuente

Necesitas Visual Studio 2022 o sus Build Tools (con C++ y CMake), PowerShell 7, un cliente TeamSpeak 3 instalado y Qt 5.15.2, la versión que usa TeamSpeak. [aqtinstall](https://github.com/miurahr/aqtinstall) descarga Qt en la carpeta correcta:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

El primer comando de compilación ejecuta las pruebas; el segundo deja el paquete de instalación en `build\packages`.

| Carpeta | Contenido |
|---|---|
| `plugins/doa_plugin` | El plugin y sus pruebas unitarias |
| `plugins/doa_testkit` | Controla un cliente TeamSpeak real para las pruebas de extremo a extremo; solo para desarrollo |
| `plugins/hello_world` | El plugin más pequeño, una plantilla para crear otros |
| `scripts` | Compilación, instalación, pruebas, traducciones |
| `third_party` | El SDK de plugins de TeamSpeak y el lugar para Qt |

---

## Licencia

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Software libre con licencia [GPL-3.0-only](../../LICENSE), sin ninguna garantía. Licencias de las bibliotecas: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Avisos legales

### 1. No es un producto de TeamSpeak

TeamSpeak Systems GmbH no ha creado DOA Plugin for TeamSpeak 3, no lo avala ni le da soporte. TeamSpeak es una marca de TeamSpeak Systems GmbH. [Marcas registradas](../../TRADEMARKS.md)

### 2. Sin archivos del programa TeamSpeak

Este repositorio no contiene el cliente ni el servidor de TeamSpeak. Contiene el SDK público de plugins de TeamSpeak, que pertenece a TeamSpeak y no está cubierto por la licencia de DOA Plugin.

### 3. No elude restricciones

El plugin no elude los permisos, baneos, contraseñas ni límites de licencia de un servidor.

### 4. Tu responsabilidad

Respeta las normas de los servidores en los que estés. Las acciones sobre muchas personas, como expulsiones, baneos y canales eliminados, afectan a personas reales. El programa se ofrece sin ninguna garantía y lo usas por tu cuenta y riesgo. [Descargo de responsabilidad](../../DISCLAIMER.md)

### 5. Privacidad

Para información detallada, consulta [PRIVACY.md](../../PRIVACY.md).
