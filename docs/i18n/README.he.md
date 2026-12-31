<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="הגרסה האחרונה" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p dir="rtl">הכלים ש-TeamSpeak 3 אף פעם לא נתן לכם, בתוסף אחד בקוד פתוח: פעולות על הרבה אנשים בבת אחת, הגנה על הערוץ שלכם, כלים לבאנים ולערוצים, יומן צ'אט, ערכות נושא ועוד הרבה. ב-29 שפות.</p>
</div>

<div align="center">
  <p><b>🌐 שפות 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <b>עברית</b> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="הפריטים של DOA Plugin בתפריט של ערוץ"> <img src="../images/settings.png" width="500" alt="חלון ההגדרות עם ערכת הנושא Dark"></p>

---

<div dir="rtl">

<a id="get-started"></a>
## צעדים ראשונים

**דרישות:** מערכת Windows (64 סיביות) ותוכנת TeamSpeak 3 בגרסה 3.6.

1. הורידו את קובץ ה-<code dir="ltr">.ts3_plugin</code> החדש ביותר מדף [הגרסאות](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. לחצו עליו לחיצה כפולה, לחצו על **Install** וענו "כן" על שתי השאלות. TeamSpeak שואל אותן לפני כל תוסף.
3. הפעילו את TeamSpeak. התפריט **DOA Plugin** נמצא בשורת התפריטים, וגם בתפריט שנפתח בלחיצה ימנית על ערוץ או על אדם.
4. פתחו את **DOA Plugin › אפשרויות כלליות** כדי להגדיר את התוסף. השפה, ערכת הנושא וכל השאר נמצאים שם.

> מה שאפשר לעשות בשרת עדיין תלוי בהרשאות שלכם בו. בלי הרשאה מתאימה, גם התוסף לא יכול להעיף אנשים, לתת להם באן, להעביר אותם או לקרוא משהו.

---

<a id="features"></a>
## תכונות (לחצו לפתיחה)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>פעולות המוניות</b></summary>

**כל מי שבשרת**

- **פוק לכל המשתמשים**
- **הודעה לכל המשתמשים** — טקסטים ארוכים מתחלקים לכמה הודעות
- **הודעה לא מקוונת לכל המשתמשים** — הם יקראו אותה גם אם כבר עזבו
- **הודעה לכל הערוצים** — עוברת על כל הערוצים, כותבת בהם את ההודעה שלכם ומחזירה אתכם
- **העברת כל המשתמשים לערוץ שלי**
- **העברת קבוצת שרת לערוץ שלי** — או כל מי שלא נמצא בקבוצה
- **העפת כל המשתמשים מהערוצים שלהם**
- **העפת כל המשתמשים מהשרת**
- **באן לכל המשתמשים מהשרת**
- **מחיקת כל הערוצים** — רק אחרי שמקלידים <code dir="ltr">DELETE</code>

**ערוץ אחד (לחיצה ימנית עליו)**

- **הודעה לכל המשתמשים בערוץ**
- **פוק לכל המשתמשים בערוץ**
- **העברת משתמשים לערוץ שלי**
- **העברת משתמשי הערוץ שלי לכאן**
- **העברת כל המשתמשים מהשרת לכאן**
- **העברת המשתמשים שנבחרו לכאן** — בחרו קודם כמה אנשים בעץ השרת עם Ctrl או Shift, או גררו אותם יחד. הם מועברים מיד, בלי רשימה לבדיקה
- **מתן כוח דיבור למשתמשים בערוץ**
- **העפת משתמשים מהערוץ**
- **באן ערוץ למשתמשים** — נותן להם את קבוצת הערוץ של מי שקיבלו באן ומוציא אותם מהערוץ
- **העפת משתמשים מהשרת**
- **באן למשתמשים מהשרת**

**השליטה נשארת אצלכם**

- **רואים על מי זה ישפיע** — כל פעולה על אנשים מציגה קודם רשימה שלהם, לפי ערוץ ועם חיפוש. בטלו את הסימון של מי שתרצו להשאיר בחוץ. אתם עצמכם אף פעם לא ברשימה
- **רשימת המהימנים** — אנשים וקבוצות שנמצאים בה לא נכללים בשום פעולה המונית, אלא אם תסמנו אותם
- **ביטול הבאן ההמוני האחרון**
- **ביטול מחיקת כל הערוצים**
- **ביטול הפעולה הרצה**
- **הגנה מהצפה** — שולחת את הפקודות אחת אחת, לשרתים שבהם אסור לשלוח הרבה בבת אחת

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>הגנה</b></summary>

- **מניעת הזזה** — מחזירה אתכם כשמישהו מעביר אתכם או מעיף אתכם מערוץ. אתם בוחרים מי רשאי להעביר אתכם ולאילו ערוצים
- **שמירת מרחק** — מרחיקה אחרים מהערוץ שאתם נמצאים בו: מחזירה אותם, מעיפה אותם, משתיקה אותם אצלכם או רק מזהירה אותם
- **מניעת כניסה לערוץ** — אותו דבר לכל ערוץ שתבחרו, ולכל אחד כלל משלו. את מי שממשיך לחזור אפשר להעיף מהשרת
- **חוסם ספאם** — מסתיר פוקים והודעות שהם ריקים, ארוכים מדי, חוזרים על עצמם או תכופים מדי, או שיש בהם מילים שחסמתם
- **הצגת הודעות חסומות** — את 50 ההודעות האחרונות שהוסתרו עדיין אפשר לקרוא, ואת הישנות יותר ב-יומן צ'אט
- **התראת הקלטה** — מודיעה לכם כשמישהו מתחיל להקליט, ויכולה להשתיק את המיקרופון שלכם עד שההקלטה נפסקת

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>התראות</b></summary>

- **התראות ערוץ** — שורה בצ'אט, צליל או התראה של Windows כשמישהו נכנס לערוץ שבחרתם או יוצא ממנו. אפשר גם לשלוח הודעה לכל מי שנכנס
- **התראות על חברים** — אותו דבר כשחבר מגיע לאחד השרתים שלכם או עוזב אותו
- **חברים** — החברים שלכם, עם תווית והמועד שבו ראיתם אותם לאחרונה

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>ערוצים</b></summary>

- **יצירה מחדש של ערוצים שנמחקו** — כל ערוץ מגובה ברקע. ערוץ שנמחק חוזר עם ההגדרות, התיאור, ההרשאות ותתי-הערוצים שלו
- **גיבוי הערוץ הזה עכשיו**
- **הצטרפות כשמתפנה** — כניסה לערוץ מלא ברגע שמתפנה בו מקום
- **חזרה לערוץ האחרון**
- **העתקת שם הערוץ**
- **העתקת תיאור הערוץ** — עם קודי העיצוב שלו

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>אנשים</b></summary>

- **חיפוש משתמש** — מוצא אדם בכל השרתים המחוברים, גם לפי שמות שהשתמש בהם בעבר. לחיצה כפולה לוקחת אתכם לערוץ שלו
- **היסטוריית כינויים** — כל שם שראיתם אדם משתמש בו, עם התאריכים והשרת
- **הערות על משתמש** — הערות ותגיות משלכם על אדם. רק אתם רואים אותן
- **מעקב / הפסקת מעקב** — עובר עם אדם מערוץ לערוץ
- **שליחת הודעה לא מקוונת**
- **שליחת הודעה לא מקוונת לפי UID** — לאנשים שלא נמצאים בשרת
- **הוספה/הסרה של קבוצת שרת לפי מזהה**
- **העתקת המזהה הייחודי**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>ניהול רשימת הבאנים</b></summary>

- **חיפוש ומיון** — לפי כתובת IP, שם, מזהה ייחודי, מזהה myTeamSpeak, סיבה או מי שנתן את הבאן
- **הוספה, שינוי ומחיקה של באנים** — אפשר למחוק כמה מהם או את כולם בבת אחת
- **באן מההיסטוריה** — באן למי שכבר עזב את השרת
- **ייצוא וייבוא** — להעברת הבאנים לשרת אחר או לשמירת עותק שלהם

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>יומן צ'אט</b></summary>

- **שומר את ההודעות שלכם** — הודעות שרת, ערוץ ופרטיות ופוקים, במסד נתונים במחשב שלכם. אתם בוחרים אילו שרתים, כמה הודעות ולכמה זמן
- **חיפוש בטקסט המלא** — גם לפי אדם, שרת, סוג ותאריך. עובד גם בלי חיבור
- **שיחות** — כל ההודעות הפרטיות עם אדם אחד, לפי הסדר
- **ייצוא טקסט**, **ייצוא HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>אי-זמינות ומענה אוטומטי</b></summary>

- **עובר ל"לא זמין" מעצמו** — אחרי כמה דקות בלי מקלדת ועכבר, או כש-Windows ננעל. יכול להשתיק אתכם ולהעביר אתכם לערוץ ה-AFK, ומחזיר הכול לקדמותו כשאתם חוזרים
- **מעבר ל"לא זמין" / חזרה** — ידנית, מהתפריט או בקיצור מקשים
- **מענה אוטומטי** — עונה להודעות פרטיות ולפוקים בטקסט שלכם, רק כשאתם לא זמינים או תמיד

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>כלים</b></summary>

- **היסטוריית חיבורים** — כל שרת שהייתם בו, עם הכתובת שלו, הכינוי שלכם והתאריכים. לחיצה כפולה מחברת אתכם שוב
- **מידע נוסף** — שורות נוספות בלוח המידע של TeamSpeak על השרת, על ערוץ או על אדם. אתם בוחרים אילו
- **יומן אירועים** — כל מה ש-TeamSpeak מדווח לתוספים, בזמן אמת ועם סינון
- **מסוף Query** — שולח פקודות ServerQuery לשרת שאתם נמצאים בו
- **העפת החיבור הישן שלי** — כשאתם מתחברים, מסירה חיבור קודם שלכם (שהתנתק, או ממחשב אחר) ומחזירה לכם את הכינוי

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>ערכות נושא</b></summary>

- &rlm;**Dark**, **Black** — מובנות. הן משנות את כל החלון של TeamSpeak
- **ערכה משלכם** — שכפלו ערכת נושא ושנו את 25 הצבעים שלה. כל שינוי נראה מיד
- &rlm;**Normal** — המראה של TeamSpeak עצמו

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>כללי</b></summary>

- **שפה** — 29 שפות. התוסף פועל בשפה של Windows עד שתבחרו שפה אחרת
- **קיצורי מקשים** — לפעולות שאתם משתמשים בהן הכי הרבה, ב-TeamSpeak תחת **Tools › Options › Hotkeys**
- **פקודות צ'אט** — <code dir="ltr">/doa help</code>, <code dir="ltr">/doa version</code>, <code dir="ltr">/doa cancel</code>, <code dir="ltr">/doa theme &lt;name&gt;</code>
- **גיבוי הגדרות**, **שחזור הגדרות**
- **לחפש גרסה חדשה פעם ביום**

</details>

---

<a id="faq"></a>
## שאלות נפוצות

**פעולה מסוימת לא עובדת.**
כנראה אין לכם הרשאה אליה בשרת הזה. בצ'אט רואים מה השרת ענה.

**פריט בתפריט מודיע שהוא לא זמין.**
בחלק הזה קרתה שגיאה והוא כיבה את עצמו, כדי ש-TeamSpeak ימשיך לפעול. הפעילו מחדש את TeamSpeak כדי להשתמש בו שוב, ובבקשה [דווחו על התקלה](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**איך משנים את השפה?**
דרך **DOA Plugin › אפשרויות כלליות › שפה**. אין צורך בהפעלה מחדש. רק השמות ברשימת קיצורי המקשים של TeamSpeak משתנים אחרי הפעלה מחדש.

**משהו כתוב לא נכון בשפה שלי.**
בבקשה [דווחו על זה](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). הטקסטים נמצאים בתיקייה [<code dir="ltr">plugins/doa_plugin/resources/i18n</code>](../../plugins/doa_plugin/resources/i18n), קובץ אחד לכל שפה.

**האם ערוץ שנוצר מחדש מקבל בחזרה את הסיסמה שלו?**
לא. TeamSpeak לא מוסר לתוספים סיסמאות של ערוצים, ולכן תתבקשו להזין סיסמה חדשה.

**האם התוסף שולח את המידע שלי לאנשהו?**
לא. ההגדרות, יומן הצ'אט, האנשים שראיתם וגיבויי הערוצים הם קבצים במחשב שלכם, בתיקייה <code dir="ltr">%APPDATA%\TS3Client\doa-plugin</code>. למידע מפורט, ראו [PRIVACY.md](../../PRIVACY.md).

**האם הוא מודיע לי על גרסאות חדשות?**
כן. הוא מראה לכם מה חדש, ואם תרצו, מתקין בעצמו את הגרסה החדשה. אפשר לכבות זאת תחת **DOA Plugin › אפשרויות כלליות › גרסאות חדשות**.

**איך מסירים את התוסף?**
ב-TeamSpeak תחת **Tools › Options › Addons**. הנתונים שלכם נשארים בתיקייה שצוינה למעלה עד שתמחקו אותה.

---

## בנייה מקוד המקור

תצטרכו את Visual Studio 2022 או את Build Tools שלו (עם C++ & CMake), את PowerShell 7, תוכנת TeamSpeak 3 מותקנת ואת Qt 5.15.2, הגרסה ש-TeamSpeak משתמש בה. הכלי [aqtinstall](https://github.com/miurahr/aqtinstall) מוריד את Qt לתיקייה הנכונה:

<div dir="ltr">

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

</div>

פקודת הבנייה הראשונה מריצה את הבדיקות, והשנייה שמה את חבילת ההתקנה בתיקייה <code dir="ltr">build\packages</code>.

| תיקייה | מה יש בה |
|---|---|
| <code dir="ltr">plugins/doa_plugin</code> | התוסף ובדיקות היחידה שלו |
| <code dir="ltr">plugins/doa_testkit</code> | מפעיל תוכנת TeamSpeak אמיתית לבדיקות מקצה לקצה; לפיתוח בלבד |
| <code dir="ltr">plugins/hello_world</code> | התוסף הקטן ביותר, תבנית לתוספים חדשים |
| <code dir="ltr">scripts</code> | בנייה, התקנה, בדיקות ותרגומים |
| <code dir="ltr">third_party</code> | ערכת פיתוח התוספים (SDK) של TeamSpeak, והמקום של Qt |

---

## רישיון

&rlm;Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

תוכנה חופשית ברישיון [GPL-3.0-only](../../LICENSE), ללא כל אחריות. הרישיונות של הספריות: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## הודעות משפטיות

### 1. לא מוצר של TeamSpeak

התוסף DOA Plugin for TeamSpeak 3 לא נוצר על ידי TeamSpeak Systems GmbH, והחברה לא אישרה אותו ואינה תומכת בו. TeamSpeak הוא סימן מסחרי של TeamSpeak Systems GmbH. [סימנים מסחריים](../../TRADEMARKS.md)

### 2. בלי קובצי תוכנה של TeamSpeak

המאגר הזה לא מכיל את תוכנת הלקוח או השרת של TeamSpeak. הוא מכיל את ערכת פיתוח התוספים (SDK) הציבורית של TeamSpeak, ששייכת ל-TeamSpeak, והרישיון של DOA Plugin לא חל עליה.

### 3. בלי לעקוף הגבלות

התוסף לא עוקף הרשאות, באנים, סיסמאות או מגבלות רישיון של שרת.

### 4. האחריות שלכם

פעלו לפי הכללים של השרתים שאתם נמצאים בהם. פעולות על הרבה אנשים, כמו העפות, באנים ומחיקת ערוצים, משפיעות על אנשים אמיתיים. התוכנה ניתנת ללא כל אחריות, והשימוש בה הוא על אחריותכם בלבד. [כתב ויתור](../../DISCLAIMER.md)

### 5. פרטיות

למידע מפורט, ראו [PRIVACY.md](../../PRIVACY.md).

</div>
