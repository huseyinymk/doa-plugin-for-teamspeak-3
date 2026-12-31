<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Son buraxılış" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>TeamSpeak 3-ün sizə heç vaxt vermədiyi alətlər açıq mənbəli tək bir plaqində: eyni anda çoxlu istifadəçiyə tətbiq olunan əməliyyatlar, kanalınız üçün qoruma, ban və kanal alətləri, söhbət jurnalı, mövzular və daha çox şey. 29 dildə.</p>
</div>

<div align="center">
  <p><b>🌐 Dillər 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <b>Azərbaycanca</b> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Kanalın menyusundakı DOA Plugin bəndləri"> <img src="../images/settings.png" width="500" alt="Dark mövzusu ilə parametrlər pəncərəsi"></p>

---

<a id="get-started"></a>
## Başlanğıc

**Tələblər:** Windows (64 bit) və TeamSpeak 3 klientinin 3.6 versiyası.

1. [Buraxılışlar](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest) səhifəsindən ən yeni `.ts3_plugin` faylını yükləyin.
2. Fayla iki dəfə klikləyin, **Install** düyməsini basın və hər iki suala "bəli" cavabı verin. TeamSpeak bu sualları hər plaqindən əvvəl verir.
3. TeamSpeak-i işə salın. **DOA Plugin** menyusu həm menyu sətrində, həm də kanala və ya istifadəçiyə sağ klikləyəndə açılan menyudadır.
4. Onu tənzimləmək üçün **DOA Plugin › Ümumi parametrlər** pəncərəsini açın. Dil, mövzu və qalan hər şey oradadır.

> Serverdə nə edə biləcəyiniz yenə də oradakı icazələrinizdən asılıdır. İcazəniz yoxdursa, plaqin də heç kimi qova, banlaya və ya köçürə, heç nəyi oxuya bilməz.

---

<a id="features"></a>
## İmkanlar (klikləyin)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kütləvi əməliyyatlar</b></summary>

**Serverdəki hamı**

- **Hamını dürt**
- **Hamıya mesaj göndər** — Uzun mətnlər bir neçə mesaja bölünür
- **Hamıya oflayn mesaj göndər** — Bu arada serverdən çıxmış olsalar belə, mesajınızı oxuyacaqlar
- **Bütün kanallara mesaj göndər** — Hər kanala girir, mesajınızı oraya yazır və sizi geri gətirir
- **Hamını kanalıma köçür**
- **Server qrupunu kanalıma köçür** — Və ya həmin qrupda olmayan hər kəsi
- **Hamını olduğu kanaldan qov**
- **Hamını serverdən qov**
- **Hamını serverdən banla**
- **Bütün kanalları sil** — Yalnız siz `DELETE` yazandan sonra

**Bir kanal (üzərinə sağ klikləyin)**

- **Kanaldakı hamıya mesaj göndər**
- **Kanaldakı hamını dürt**
- **Kanaldakıları kanalıma köçür**
- **Kanalımdakıları buraya köçür**
- **Serverdəki hamını buraya köçür**
- **Seçilmiş istifadəçiləri buraya köçür** — Əvvəlcə server ağacında Ctrl və ya Shift ilə bir neçə istifadəçi seçin, ya da seçdiklərinizi birlikdə sürükləyin. Onlar siyahı göstərilmədən dərhal köçürülür
- **Kanaldakılara danışma gücü ver**
- **Kanaldakıları kanaldan qov**
- **Kanaldakıları kanaldan banla** — Onlara banlanmış istifadəçilərin kanal qrupunu verir və onları kanaldan çıxarır
- **Kanaldakıları serverdən qov**
- **Kanaldakıları serverdən banla**

**Nəzarət sizdədir**

- **Kimlərə təsir edəcəyini görürsünüz** — İstifadəçilərə aid hər əməliyyat əvvəlcə onları kanallar üzrə siyahıda göstərir; siyahıda axtarış da var. Kənarda saxlamaq istədiklərinizin işarəsini götürün. Siz özünüz bu siyahıda heç vaxt olmursunuz
- **Etibarlılar siyahısı** — Bu siyahıdakı istifadəçilər və qruplar, siz onları işarələməsəniz, heç bir kütləvi əməliyyata daxil edilmir
- **Son kütləvi banı geri al**
- **Bütün kanalların silinməsini geri al**
- **Cari əməliyyatı ləğv et**
- **Flood qoruması** — Əmrləri bir-bir göndərir; eyni anda çoxlu əmr göndərməyə icazə verməyən serverlər üçündür

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Qoruma</b></summary>

- **Köçürülmə qoruması** — Kimsə sizi köçürəndə və ya kanaldan qovanda sizi geri qaytarır. Sizi kimin və hansı kanallara köçürə biləcəyini siz seçirsiniz
- **Uzaq dur** — Başqalarını olduğunuz kanaldan uzaq saxlayır: onları geri göndərir, qovur, səslərini yalnız sizdə söndürür və ya sadəcə xəbərdarlıq edir
- **Kanala giriş qoruması** — Eynisini seçdiyiniz hər kanal üçün edir; hər kanalın öz qaydası olur. Təkrar-təkrar gələnlər serverdən qovula bilər
- **Spam bloklayıcı** — Boş, çox uzun, təkrarlanan, çox tez-tez gələn və ya içində blokladığınız sözlər olan dürtmələri və mesajları gizlədir
- **Bloklanmış mesajları göstər** — Gizlədilən son 50 mesajı yenə də oxuya bilərsiniz, daha köhnələri Söhbət jurnalı pəncərəsindədir
- **Səsyazma xəbərdarlığı** — Kimsə səs yazmağa başlayanda xəbər verir və səsyazma bitənə qədər mikrofonunuzu söndürə bilər

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Bildirişlər</b></summary>

- **Kanal bildirişləri** — Seçdiyiniz kanala kimsə girəndə və ya oradan çıxanda söhbətdə bir sətir, səs və ya Windows bildirişi. Girən istifadəçiyə mesaj da göndərə bilər
- **Dost bildirişləri** — Dostunuz serverlərinizdən birinə gələndə və ya oradan çıxanda eynisini edir
- **Dostlar** — Dostlarınız, etiketləri və onları son dəfə nə vaxt gördüyünüz

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kanallar</b></summary>

- **Silinmiş kanalları yenidən yarat** — Hər kanalın ehtiyat nüsxəsi arxa planda çıxarılır. Silinmiş kanal parametrləri, təsviri, icazələri və altkanalları ilə birlikdə geri qayıdır
- **Bu kanalın ehtiyat nüsxəsini indi çıxar**
- **Yer açılanda gir** — Dolu kanala yer açılan kimi girir
- **Əvvəlki kanala qayıt**
- **Kanalın adını kopyala**
- **Kanalın təsvirini kopyala** — Formatlama kodları ilə birlikdə

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>İstifadəçilər</b></summary>

- **İstifadəçi tap** — İstifadəçini qoşulduğunuz bütün serverlərdə axtarır, əvvəllər işlətdiyi adlarla da tapır. İki dəfə klikləsəniz, sizi onun kanalına aparır
- **Ləqəb tarixçəsi** — İstifadəçinin işlətdiyini gördüyünüz hər ad, tarixləri və serveri ilə birlikdə
- **İstifadəçi qeydləri** — İstifadəçi haqqında öz qeydləriniz və etiketləriniz. Onları yalnız siz görürsünüz
- **İzlə / İzləməni dayandır** — İstifadəçi ilə birlikdə kanaldan kanala keçir
- **Oflayn mesaj göndər**
- **UID ilə oflayn mesaj göndər** — Serverdə olmayan istifadəçilər üçün
- **ID ilə server qrupu əlavə et/çıxar**
- **Unikal ID-ni kopyala**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ban siyahısı meneceri</b></summary>

- **Axtarış və sıralama** — IP ünvanı, ad, unikal ID, myTeamSpeak ID, səbəb və ya banlayan şəxs üzrə
- **Banların əlavə edilməsi, dəyişdirilməsi və silinməsi** — Bir neçəsini və ya hamısını birdən silmək olar
- **Tarixçədən banla** — Serverdən artıq çıxmış istifadəçini banlayır
- **İxrac və idxal** — Banları başqa serverə köçürür və ya onların nüsxəsini saxlayır

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Söhbət jurnalı</b></summary>

- **Mesajlarınızı saxlayır** — Server, kanal və şəxsi mesajlar, eləcə də dürtmələr kompüterinizdəki verilənlər bazasında saxlanılır. Hansı serverlərin, neçə mesajın və nə qədər müddətə saxlanılacağını siz seçirsiniz
- **Tam mətn axtarışı** — İstifadəçi, server, növ və tarix üzrə də axtarır. Qoşulma olmadan da işləyir
- **Yazışmalar** — Bir istifadəçi ilə bütün şəxsi mesajlarınız, ardıcıllıqla
- **Mətn kimi ixrac et**, **HTML kimi ixrac et**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Uzaqda və avtomatik cavab</b></summary>

- **Sizi avtomatik uzaqda göstərir** — Bir neçə dəqiqə klaviatura və siçandan istifadə etməyəndə və ya Windows kilidlənəndə. Səsinizi söndürə və sizi AFK kanalına köçürə bilər; qayıdanda hamısını geri alır
- **Uzaqda / Qayıtdım** — Əl ilə, menyudan və ya qısayol düyməsi ilə
- **Avtomatik cavab** — Şəxsi mesajlara və dürtmələrə sizin mətninizlə cavab verir: yalnız siz uzaqda olanda və ya həmişə

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Alətlər</b></summary>

- **Qoşulma tarixçəsi** — Girdiyiniz hər server: ünvanı, ləqəbiniz və tarixləri ilə birlikdə. İki dəfə klikləyəndə yenidən qoşulur
- **Əlavə məlumat** — TeamSpeak-in məlumat panelində server, kanal və ya istifadəçi haqqında əlavə sətirlər. Hansıların görünəcəyini siz seçirsiniz
- **Hadisə jurnalı** — TeamSpeak-in plaqinlərə bildirdiyi hər şey, canlı və filtrlə
- **Sorğu konsolu** — Olduğunuz serverə ServerQuery əmrləri göndərir
- **Köhnə qoşulmamı qov** — Qoşulanda öz köhnə qoşulmanızı (vaxtı bitmiş və ya başqa kompüterdən açılmış) serverdən çıxarır və ləqəbinizi sizə qaytarır

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Mövzular</b></summary>

- **Dark**, **Black** — Daxili mövzular. TeamSpeak pəncərəsini bütövlükdə dəyişirlər
- **Öz mövzunuz** — Mövzunun surətini yaradın və onun 25 rəngini dəyişin. Hər dəyişikliyi dərhal görürsünüz
- **Normal** — TeamSpeak-in öz görünüşü

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ümumi</b></summary>

- **Dil** — 29 dil. Siz başqasını seçənə qədər Windows-un dilindən istifadə edir
- **Qısayol düymələri** — Ən çox istifadə etdiyiniz əməliyyatlar üçün, TeamSpeak-də **Tools › Options › Hotkeys** bölməsində
- **Söhbət əmrləri** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Parametrlərin ehtiyat nüsxəsi**, **Parametrləri bərpa et**
- **Gündə bir dəfə yeni versiyanı yoxla**

</details>

---

<a id="faq"></a>
## Tez-tez verilən suallar

**Əməliyyat işləmir.**
Çox güman ki, həmin serverdə buna icazəniz yoxdur. Serverin verdiyi cavabı söhbətdə görə bilərsiniz.

**Menyu bəndində onun əlçatan olmadığı yazılıb.**
Həmin hissədə xəta baş verib və TeamSpeak işləməyə davam etsin deyə o özünü söndürüb. Ondan yenidən istifadə etmək üçün TeamSpeak-i yenidən başladın və zəhmət olmasa, [xətanı bildirin](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Dili necə dəyişim?**
**DOA Plugin › Ümumi parametrlər › Dil** bölməsində. Yenidən başlatmaq lazım deyil. Yalnız TeamSpeak-in qısayol düymələri siyahısındakı adlar yenidən başladandan sonra dəyişir.

**Mənim dilimdəki bir mətn səhvdir.**
Zəhmət olmasa, [bildirin](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Mətnlər [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n) qovluğundadır, hər dil üçün bir fayl var.

**Yenidən yaradılmış kanalın parolu da geri qayıdır?**
Xeyr. TeamSpeak kanal parollarını plaqinlərə vermir, ona görə də sizdən yeni parol soruşulur.

**Plaqin məlumatlarımı harasa göndərir?**
Xeyr. Parametrlər, söhbət jurnalı, gördüyünüz istifadəçilər və kanalların ehtiyat nüsxələri kompüterinizdə, `%APPDATA%\TS3Client\doa-plugin` qovluğundakı fayllardır. Ətraflı məlumat üçün [PRIVACY.md](../../PRIVACY.md) faylına baxın.

**Yeni versiyalar haqqında xəbər verir?**
Bəli. Yeni versiyada nəyin dəyişdiyini göstərir və istəsəniz, onu özü quraşdırır. Bunu **DOA Plugin › Ümumi parametrlər › Yeni versiyalar** bölməsində söndürə bilərsiniz.

**Plaqini necə silim?**
TeamSpeak-də **Tools › Options › Addons** bölməsində. Məlumatlarınız, siz silənə qədər, yuxarıda göstərilən qovluqda qalır.

---

## Mənbə kodundan yığma

Sizə Visual Studio 2022 və ya onun Build Tools paketi (C++ və CMake ilə), PowerShell 7, quraşdırılmış TeamSpeak 3 klienti və TeamSpeak-in istifadə etdiyi versiya olan Qt 5.15.2 lazımdır. [aqtinstall](https://github.com/miurahr/aqtinstall) Qt-ni lazımi qovluğa yükləyir:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Birinci yığma əmri testləri işə salır, ikincisi quraşdırma paketini `build\packages` qovluğuna qoyur.

| Qovluq | İçindəkilər |
|---|---|
| `plugins/doa_plugin` | Plaqin və onun vahid testləri |
| `plugins/doa_testkit` | Başdan-başa testlər üçün əsl TeamSpeak klientini idarə edir; yalnız tərtibat üçündür |
| `plugins/hello_world` | Ən kiçik plaqin, yeniləri üçün şablon |
| `scripts` | Yığma, quraşdırma, test, tərcümələr |
| `third_party` | TeamSpeak-in plaqin SDK-sı və Qt-nin yeri |

---

## Lisenziya

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

[GPL-3.0-only](../../LICENSE) lisenziyası ilə yayılan azad proqramdır, heç bir zəmanət verilmir. Kitabxanaların lisenziyaları: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Hüquqi məlumat

### 1. TeamSpeak məhsulu deyil

DOA Plugin for TeamSpeak 3 TeamSpeak Systems GmbH tərəfindən hazırlanmayıb, təsdiqlənmir və dəstəklənmir. TeamSpeak adı TeamSpeak Systems GmbH şirkətinin əmtəə nişanıdır. [Ticarət nişanları](../../TRADEMARKS.md)

### 2. TeamSpeak-in proqram faylları yoxdur

Bu repozitoriyada TeamSpeak klienti və ya serveri yoxdur. Burada TeamSpeak-in hamıya açıq plaqin SDK-sı var; o, TeamSpeak-ə məxsusdur və DOA Plugin lisenziyası ona şamil olunmur.

### 3. Məhdudiyyətlərdən yan keçmir

Plaqin serverin icazələrindən, banlarından, parollarından və ya lisenziya məhdudiyyətlərindən yan keçmir.

### 4. Məsuliyyət sizdədir

Olduğunuz serverlərin qaydalarına əməl edin. Qovma, ban və kanalların silinməsi kimi çoxlu istifadəçiyə tətbiq olunan əməliyyatlar real insanlara təsir edir. Proqram heç bir zəmanət olmadan təqdim olunur və ondan istifadənin riski sizə aiddir. [Məsuliyyətdən imtina](../../DISCLAIMER.md)

### 5. Məxfilik

Ətraflı məlumat üçün [PRIVACY.md](../../PRIVACY.md) faylına baxın.
