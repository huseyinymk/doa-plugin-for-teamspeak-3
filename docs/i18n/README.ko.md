<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="최신 릴리스" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>TeamSpeak 3에 없던 도구를 오픈 소스 플러그인 하나에 모았습니다. 여러 사람에게 한꺼번에 하는 작업, 내 채널 보호, 밴 및 채널 도구, 채팅 기록, 테마 등 다양한 기능이 있습니다. 29개 언어를 지원합니다.</p>
</div>

<div align="center">
  <p><b>🌐 언어 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <b>한국어</b> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="채널 메뉴에 표시된 DOA Plugin 항목"> <img src="../images/settings.png" width="500" alt="Dark 테마를 적용한 설정 창"></p>

---

<a id="get-started"></a>
## 시작하기

**요구 사항:** Windows(64비트)와 TeamSpeak 3 클라이언트 3.6

1. [릴리스 페이지](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest)에서 최신 `.ts3_plugin` 파일을 다운로드하세요.
2. 파일을 두 번 클릭하고 **Install**을 누른 다음, 두 질문에 모두 '예'로 답하세요. 어떤 플러그인을 설치하든 TeamSpeak가 먼저 묻는 질문입니다.
3. TeamSpeak를 실행하세요. **DOA Plugin** 메뉴는 메뉴 표시줄에 있으며, 채널이나 사람을 우클릭하면 나오는 메뉴에도 있습니다.
4. **DOA Plugin › 일반 옵션**에서 설정하세요. 언어와 테마를 비롯한 모든 설정이 여기에 있습니다.

> 서버에서 할 수 있는 일은 여전히 그 서버에서 내가 가진 권한에 따라 정해집니다. 허용되지 않은 추방, 밴, 이동, 읽기는 이 플러그인으로도 할 수 없습니다.

---

<a id="features"></a>
## 기능 (클릭해서 펼치기)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>일괄 작업</b></summary>

**서버의 모든 사람**

- **모든 클라이언트 찌르기**
- **모든 클라이언트에게 메시지 보내기** — 긴 글은 여러 메시지로 나누어 보냅니다
- **모든 클라이언트에게 오프라인 메시지** — 그사이 서버를 나간 사람도 나중에 읽을 수 있습니다
- **모든 채널에 메시지 보내기** — 모든 채널을 돌며 메시지를 남긴 뒤 원래 채널로 돌아옵니다
- **모든 클라이언트를 내 채널로 이동**
- **서버 그룹을 내 채널로 이동** — 그룹에 속하지 않은 사람을 모두 이동할 수도 있습니다
- **모든 클라이언트를 각 채널에서 추방**
- **서버의 모든 클라이언트 추방**
- **서버의 모든 클라이언트 밴**
- **모든 채널 삭제** — `DELETE`를 입력해야만 실행됩니다

**채널 하나 (채널을 우클릭)**

- **채널의 모든 클라이언트에게 메시지 보내기**
- **채널의 모든 클라이언트 찌르기**
- **클라이언트를 내 채널로 이동**
- **내 채널의 클라이언트를 여기로 이동**
- **서버의 모든 클라이언트를 여기로 이동**
- **선택한 클라이언트를 여기로 이동** — 먼저 서버 트리에서 Ctrl이나 Shift로 여러 사람을 선택하세요. 한꺼번에 끌어다 놓아도 됩니다. 확인용 목록 없이 바로 이동합니다
- **채널의 클라이언트에게 토크 파워 부여**
- **채널에서 클라이언트 추방**
- **클라이언트 채널 밴** — 밴당한 사람용 채널 그룹을 지정하고 채널에서 내보냅니다
- **서버에서 클라이언트 추방**
- **서버에서 클라이언트 밴**

**안심하고 쓰는 안전장치**

- **대상을 미리 확인** — 사람에 대한 작업은 모두 먼저 대상자 목록을 채널별로 보여 주며, 검색도 할 수 있습니다. 제외할 사람은 선택을 해제하세요. 나 자신은 목록에 절대 나오지 않습니다
- **신뢰 목록** — 이 목록에 있는 사람과 그룹은 직접 선택하지 않는 한 모든 일괄 작업에서 제외됩니다
- **마지막 일괄 밴 되돌리기**
- **모든 채널 삭제 되돌리기**
- **실행 중인 작업 취소**
- **도배 보호** — 명령을 하나씩 보냅니다. 한꺼번에 많은 명령을 보낼 수 없는 서버를 위한 기능입니다

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>보호</b></summary>

- **이동 방지** — 누군가 나를 이동시키거나 채널에서 추방하면 원래 채널로 되돌립니다. 누가 나를 어느 채널로 이동시켜도 되는지 직접 고릅니다
- **접근 금지** — 내가 있는 채널에 다른 사람이 머물지 못하게 합니다. 돌려보내기, 추방, 내 쪽에서 음소거, 경고만 하기 중에서 고를 수 있습니다
- **채널 입장 방지** — 원하는 채널을 같은 방식으로 지키며, 규칙은 채널마다 따로 정합니다. 계속 돌아오는 사람은 서버에서 추방할 수 있습니다
- **스팸 차단기** — 비어 있거나, 너무 길거나, 반복되거나, 너무 잦거나, 차단한 단어가 들어 있는 찌르기와 메시지를 숨깁니다
- **차단된 메시지 보기** — 숨긴 메시지는 최근 50개까지 다시 볼 수 있고, 더 오래된 것은 채팅 기록에 있습니다
- **녹음 알림** — 누군가 녹음을 시작하면 알려 줍니다. 녹음이 끝날 때까지 내 마이크를 음소거할 수도 있습니다

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>알림</b></summary>

- **채널 알리미** — 선택한 채널에 누군가 들어오거나 나가면 채팅창 문구, 소리, Windows 알림으로 알려 줍니다. 들어온 사람에게 메시지를 보낼 수도 있습니다
- **친구 알리미** — 내가 있는 서버에 친구가 들어오거나 나갈 때도 똑같이 알려 줍니다
- **친구** — 친구 목록을 라벨, 마지막으로 본 시간과 함께 보여 줍니다

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>채널</b></summary>

- **삭제된 채널 다시 만들기** — 모든 채널을 백그라운드에서 백업합니다. 삭제된 채널은 설정, 설명, 권한, 하위 채널까지 함께 되살아납니다
- **지금 이 채널 백업**
- **자리 나면 입장** — 가득 찬 채널에 자리가 나는 대로 바로 들어갑니다
- **마지막 채널로 돌아가기**
- **채널 이름 복사**
- **채널 설명 복사** — 서식 코드까지 함께 복사합니다

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>사람</b></summary>

- **클라이언트 찾기** — 연결된 모든 서버에서 사람을 찾습니다. 예전에 쓰던 이름으로도 찾을 수 있습니다. 두 번 클릭하면 그 사람의 채널로 이동합니다
- **닉네임 기록** — 지금까지 본 그 사람의 이름을 날짜, 서버와 함께 모두 보여 줍니다
- **클라이언트 메모** — 그 사람에 대해 직접 남기는 메모와 태그입니다. 나에게만 보입니다
- **따라가기 / 그만 따라가기** — 상대가 채널을 옮길 때마다 함께 이동합니다
- **오프라인 메시지 보내기**
- **UID로 오프라인 메시지 보내기** — 서버에 없는 사람에게 보낼 때 씁니다
- **ID로 서버 그룹 추가/제거**
- **고유 ID 복사**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>밴 목록 관리자</b></summary>

- **검색 및 정렬** — IP 주소, 이름, 고유 ID, myTeamSpeak ID, 이유, 밴한 사람을 기준으로 합니다
- **밴 추가, 변경, 삭제** — 여러 개 또는 전부를 한 번에 삭제할 수 있습니다
- **기록에서 밴** — 이미 서버를 나간 사람을 밴합니다
- **내보내기 및 가져오기** — 밴을 다른 서버로 옮기거나 사본으로 보관합니다

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>채팅 기록</b></summary>

- **메시지 보관** — 서버, 채널, 개인 메시지와 찌르기를 내 컴퓨터의 데이터베이스에 저장합니다. 대상 서버와 보관할 메시지 수, 보관 기간을 고를 수 있습니다
- **전체 텍스트 검색** — 사람, 서버, 종류, 날짜로도 찾을 수 있습니다. 서버에 연결하지 않아도 됩니다
- **대화** — 한 사람과 주고받은 개인 메시지를 모두 순서대로 보여 줍니다
- **텍스트로 내보내기**, **HTML로 내보내기**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>자리 비움 및 자동 답장</b></summary>

- **자동 자리 비움** — 몇 분 동안 키보드와 마우스를 쓰지 않거나 Windows가 잠기면 자리 비움으로 바뀝니다. 음소거하고 AFK 채널로 이동하게 할 수도 있으며, 돌아오면 모두 원래대로 되돌립니다
- **자리 비움 / 복귀** — 메뉴나 단축키로 직접 바꿉니다
- **자동 답장** — 개인 메시지와 찌르기에 내가 정한 글로 답합니다. 자리 비움일 때만 답할지, 항상 답할지 고를 수 있습니다

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>도구</b></summary>

- **연결 기록** — 접속했던 모든 서버를 주소, 내 닉네임, 날짜와 함께 보여 줍니다. 두 번 클릭하면 다시 연결합니다
- **추가 정보** — TeamSpeak 정보 패널에 서버, 채널, 사람에 대한 정보를 더 보여 줍니다. 표시할 항목은 직접 고릅니다
- **이벤트 로그** — TeamSpeak가 플러그인에 알리는 모든 것을 실시간으로 보여 주며, 필터도 있습니다
- **Query 콘솔** — 접속 중인 서버에 ServerQuery 명령을 보냅니다
- **이전 연결 추방** — 접속할 때 남아 있는 내 이전 연결(시간이 초과되었거나 다른 컴퓨터에서 접속한 연결)을 없애고 닉네임을 되찾아 줍니다

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>테마</b></summary>

- **Dark**, **Black** — 기본 제공 테마입니다. TeamSpeak 창 전체의 모습을 바꿉니다
- **나만의 테마** — 테마를 복제해 25가지 색을 바꿀 수 있습니다. 바꿀 때마다 결과가 바로 보입니다
- **Normal** — TeamSpeak 원래 모습

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>일반</b></summary>

- **언어** — 29개 언어를 지원합니다. 다른 언어를 고르기 전까지는 Windows 언어를 따릅니다
- **단축키** — 자주 쓰는 작업에 지정할 수 있습니다. TeamSpeak의 **Tools › Options › Hotkeys**에서 설정하세요
- **채팅 명령어** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **설정 백업**, **설정 복원**
- **하루에 한 번 새 버전 확인**

</details>

---

<a id="faq"></a>
## 자주 묻는 질문

**작업이 실행되지 않습니다.**
그 서버에서 필요한 권한이 없기 때문일 가능성이 큽니다. 서버의 응답은 채팅창에 표시됩니다.

**메뉴 항목에 사용할 수 없다고 나옵니다.**
그 기능에 오류가 생겨서, TeamSpeak가 계속 실행되도록 스스로 꺼진 것입니다. 다시 사용하려면 TeamSpeak를 다시 시작하세요. 그리고 [오류를 제보해 주세요](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**언어는 어떻게 바꾸나요?**
**DOA Plugin › 일반 옵션 › 언어**에서 바꿀 수 있습니다. 다시 시작할 필요는 없습니다. TeamSpeak 단축키 목록에 나오는 이름만 다시 시작한 뒤에 바뀝니다.

**한국어 문구가 이상합니다.**
[제보해 주세요](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). 문구는 [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n)에 언어별로 파일 하나씩 들어 있습니다.

**다시 만든 채널의 비밀번호도 복원되나요?**
아니요. TeamSpeak는 플러그인에 채널 비밀번호를 알려 주지 않으므로 새 비밀번호를 묻습니다.

**플러그인이 내 데이터를 어딘가로 전송하나요?**
아니요. 설정, 채팅 기록, 지금까지 본 사람들, 채널 백업은 내 컴퓨터의 `%APPDATA%\TS3Client\doa-plugin`에 파일로 저장됩니다. 자세한 내용은 [PRIVACY.md](../../PRIVACY.md)를 참고하세요.

**새 버전이 나오면 알려 주나요?**
네. 새로운 점을 보여 주고, 원하면 새 버전을 직접 설치해 줍니다. 이 기능은 **DOA Plugin › 일반 옵션 › 새 버전**에서 끌 수 있습니다.

**어떻게 제거하나요?**
TeamSpeak의 **Tools › Options › Addons**에서 제거하세요. 데이터는 직접 삭제할 때까지 위 폴더에 남아 있습니다.

---

## 소스에서 빌드하기

Visual Studio 2022 또는 그 Build Tools(C++ 및 CMake 포함), PowerShell 7, 설치된 TeamSpeak 3 클라이언트, 그리고 TeamSpeak가 사용하는 버전인 Qt 5.15.2가 필요합니다. [aqtinstall](https://github.com/miurahr/aqtinstall)을 쓰면 Qt를 올바른 폴더에 다운로드할 수 있습니다.

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

첫 번째 빌드 명령은 테스트를 실행하고, 두 번째 명령은 설치 패키지를 `build\packages`에 만듭니다.

| 폴더 | 내용 |
|---|---|
| `plugins/doa_plugin` | 플러그인과 단위 테스트 |
| `plugins/doa_testkit` | 종단 간 테스트를 위해 실제 TeamSpeak 클라이언트를 조작, 개발 전용 |
| `plugins/hello_world` | 가장 작은 플러그인, 새 플러그인의 템플릿 |
| `scripts` | 빌드, 설치, 테스트, 번역 |
| `third_party` | TeamSpeak 플러그인 SDK와 Qt를 넣는 자리 |

---

## 라이선스

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

[GPL-3.0-only](../../LICENSE) 라이선스를 따르는 자유 소프트웨어이며, 어떤 보증도 없습니다. 라이브러리 라이선스: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## 법적 고지

### 1. TeamSpeak 제품이 아닙니다

DOA Plugin for TeamSpeak 3은 TeamSpeak Systems GmbH가 제작하거나 공인하거나 지원하는 제품이 아닙니다. TeamSpeak는 TeamSpeak Systems GmbH의 상표입니다. [상표](../../TRADEMARKS.md)

### 2. TeamSpeak 프로그램 파일은 없습니다

이 저장소에는 TeamSpeak 클라이언트나 서버가 들어 있지 않습니다. TeamSpeak의 공개 플러그인 SDK는 들어 있지만, 이 SDK는 TeamSpeak의 소유이며 DOA Plugin 라이선스가 적용되지 않습니다.

### 3. 제한을 우회하지 않습니다

이 플러그인은 서버의 권한, 밴, 비밀번호, 라이선스 제한을 우회하지 않습니다.

### 4. 사용자의 책임

접속한 서버의 규칙을 지키세요. 추방, 밴, 채널 삭제처럼 여러 사람을 대상으로 하는 작업은 실제 사람들에게 영향을 줍니다. 이 프로그램은 어떠한 보증도 없이 제공되며, 사용에 따른 책임은 사용자 본인에게 있습니다. [면책 조항](../../DISCLAIMER.md)

### 5. 개인정보 보호

자세한 내용은 [PRIVACY.md](../../PRIVACY.md)를 참고하세요.
