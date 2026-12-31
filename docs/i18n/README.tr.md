<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Son sürüm" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>TeamSpeak 3'ün size hiç sunmadığı araçlar, açık kaynaklı tek bir eklentide: aynı anda çok sayıda kişiye uygulanan işlemler, kanalınız için koruma, ban ve kanal araçları, sohbet günlüğü, temalar ve çok daha fazlası. 29 dilde.</p>
</div>

<div align="center">
  <p><b>🌐 Diller 🌐</b></p>
  <p><a href="../../README.md">English</a> · <b>Türkçe</b> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <a href="README.vi.md">Tiếng Việt</a> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Bir kanalın menüsündeki DOA Plugin öğeleri"> <img src="../images/settings.png" width="500" alt="Dark temasıyla ayarlar penceresi"></p>

---

<a id="get-started"></a>
## Başlarken

**Gereksinimler:** Windows (64 bit) ve TeamSpeak 3 istemcisinin 3.6 sürümü.

1. [Sürümler](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest) sayfasından en yeni `.ts3_plugin` dosyasını indirin.
2. Dosyaya çift tıklayın, **Install** düğmesine basın ve her iki soruya da evet yanıtı verin. TeamSpeak bu soruları her eklentiden önce sorar.
3. TeamSpeak'i başlatın. **DOA Plugin** menüsü hem menü çubuğunda hem de bir kanala veya kişiye sağ tıkladığınızda açılan menüde yer alır.
4. Ayarları yapmak için **DOA Plugin › Genel Ayarlar** penceresini açın. Dil, tema ve diğer her şey oradadır.

> Bir sunucuda neler yapabileceğiniz yine oradaki izinlerinize bağlıdır. İzniniz yoksa eklenti de kimseyi atamaz, banlayamaz, taşıyamaz ve hiçbir şeyi okuyamaz.

---

<a id="features"></a>
## Özellikler (tıklayın)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Toplu İşlemler</b></summary>

**Sunucudaki herkes**

- **Herkesi Dürt**
- **Herkese Mesaj Gönder** — Uzun metinler birkaç mesaja bölünür
- **Herkese Çevrimdışı Mesaj Gönder** — Bu arada sunucudan ayrılmış olsalar bile mesajınızı okurlar
- **Tüm Kanallara Mesaj Gönder** — Her kanalı dolaşır, mesajınızı oraya yazar ve sizi geri getirir
- **Herkesi Kanalıma Taşı**
- **Sunucu Grubunu Kanalıma Taşı** — Veya o grupta olmayan herkesi
- **Herkesi Bulunduğu Kanaldan At**
- **Herkesi Sunucudan At**
- **Herkesi Sunucudan Banla**
- **Tüm Kanalları Sil** — Yalnızca siz `DELETE` yazdıktan sonra

**Tek bir kanal (kanala sağ tıklayın)**

- **Kanaldaki Herkese Mesaj Gönder**
- **Kanaldaki Herkesi Dürt**
- **Kanaldakileri Kanalıma Taşı**
- **Kanalımdakileri Buraya Taşı**
- **Sunucudaki Herkesi Buraya Taşı**
- **Seçilen Kişileri Buraya Taşı** — Önce sunucu ağacında Ctrl veya Shift ile birkaç kişi seçin ya da seçtiğiniz kişileri birlikte sürükleyin. Kişiler liste gösterilmeden hemen taşınır
- **Kanaldakilere Konuşma Gücü Ver**
- **Kanaldakileri Kanaldan At**
- **Kanaldakileri Kanaldan Banla** — Onlara banlı kişilerin kanal grubunu verir ve onları kanaldan çıkarır
- **Kanaldakileri Sunucudan At**
- **Kanaldakileri Sunucudan Banla**

**Kontrol sizde**

- **Kimleri etkileyeceğini görürsünüz** — Kişilere yönelik her işlem önce onları kanallara göre listeler; listede arama da yapabilirsiniz. Dışarıda bırakmak istediğiniz kişilerin işaretini kaldırın. Siz bu listede hiçbir zaman yer almazsınız
- **Güvenilenler Listesi** — Bu listedeki kişiler ve gruplar, siz işaretlemedikçe hiçbir toplu işleme dahil edilmez
- **Son Toplu Banı Geri Al**
- **Tüm Kanalları Silmeyi Geri Al**
- **Çalışan İşlemi İptal Et**
- **Flood Koruması** — Komutları tek tek gönderir; aynı anda çok sayıda komut göndermenize izin vermeyen sunucular içindir

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Koruma</b></summary>

- **Taşıma Koruması** — Biri sizi taşıdığında veya bir kanaldan attığında sizi geri getirir. Sizi kimlerin, hangi kanallara taşıyabileceğini siz seçersiniz
- **Uzak Dur** — Başkalarını bulunduğunuz kanaldan uzak tutar: onları geri gönderir, atar, yalnızca sizde susturur veya sadece uyarır
- **Kanala Giriş Koruması** — Aynısını seçtiğiniz her kanal için yapar; her kanalın kendi kuralı olur. Tekrar tekrar gelenler sunucudan atılabilir
- **Spam Engelleyici** — Boş, çok uzun, tekrarlanan, çok sık gelen veya engellediğiniz kelimeleri içeren dürtmeleri ve mesajları gizler
- **Engellenen Mesajları Göster** — Gizlenen son 50 mesajı yine de okuyabilirsiniz, daha eskileri Sohbet Günlüğü penceresindedir
- **Ses Kaydı Uyarısı** — Biri ses kaydına başladığında haber verir ve kayıt bitene kadar mikrofonunuzu kapatabilir

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Bildirimler</b></summary>

- **Kanal Bildirimleri** — Seçtiğiniz bir kanala biri girdiğinde veya kanaldan çıktığında sohbette bir satır, bir ses veya bir Windows bildirimi. Giren kişiye mesaj da gönderebilir
- **Arkadaş Bildirimleri** — Bir arkadaşınız sunucularınızdan birine geldiğinde veya oradan ayrıldığında aynısını yapar
- **Arkadaşlar** — Arkadaşlarınız, etiketleri ve onları en son ne zaman gördüğünüz

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kanallar</b></summary>

- **Silinen Kanalları Yeniden Oluştur** — Her kanal arka planda yedeklenir. Silinen bir kanal ayarları, açıklaması, izinleri ve alt kanallarıyla geri gelir
- **Bu Kanalı Şimdi Yedekle**
- **Yer Açılınca Gir** — Dolu bir kanala, yer açılır açılmaz girer
- **Önceki Kanala Dön**
- **Kanal Adını Kopyala**
- **Kanal Açıklamasını Kopyala** — Biçimlendirme kodlarıyla birlikte

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kişiler</b></summary>

- **Kişi Bul** — Bir kişiyi bağlı olduğunuz tüm sunucularda arar; daha önce kullandığı adlarla da bulur. Çift tıklarsanız sizi onun kanalına götürür
- **Takma Ad Geçmişi** — Bir kişinin kullandığını gördüğünüz her ad, tarihleri ve sunucusuyla birlikte
- **Kişi Notları** — Bir kişi hakkındaki notlarınız ve etiketleriniz. Bunları yalnızca siz görürsünüz
- **Takip Et / Takibi Bırak** — Bir kişiyle birlikte kanaldan kanala geçer
- **Çevrimdışı Mesaj Gönder**
- **UID ile Çevrimdışı Mesaj Gönder** — Sunucuda olmayan kişiler için
- **ID ile Sunucu Grubu Ekle/Çıkar**
- **Benzersiz ID'yi Kopyala**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Ban Listesi Yöneticisi</b></summary>

- **Arama ve sıralama** — IP adresi, ad, benzersiz ID, myTeamSpeak ID, neden veya banlayan kişiye göre
- **Ban ekleme, değiştirme ve silme** — Birkaçını veya tümünü tek seferde silebilirsiniz
- **Geçmişten Banla** — Sunucudan çoktan ayrılmış birini banlar
- **Dışa ve içe aktarma** — Banları başka bir sunucuya aktarır veya bir kopyasını saklar

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Sohbet Günlüğü</b></summary>

- **Mesajlarınızı saklar** — Sunucu mesajları, kanal mesajları, özel mesajlar ve dürtmeler bilgisayarınızdaki bir veritabanında tutulur. Hangi sunucuların, kaç mesajın ve ne kadar süreyle saklanacağını siz seçersiniz
- **Tam metin araması** — Kişiye, sunucuya, türe ve tarihe göre de arar. Bağlantı olmadan da çalışır
- **Konuşmalar** — Bir kişiyle olan tüm özel mesajlarınız, sırasıyla
- **Metin Olarak Aktar**, **HTML Olarak Aktar**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Uzakta ve Otomatik Yanıt</b></summary>

- **Sizi otomatik olarak uzakta gösterir** — Birkaç dakika klavye ve fare kullanmadığınızda veya Windows kilitlendiğinde. Sizi sessize alabilir ve AFK kanalına taşıyabilir; döndüğünüzde hepsini geri alır
- **Uzakta / Geri Döndüm** — Elle, menüden veya bir kısayol tuşuyla
- **Otomatik Yanıt** — Özel mesajlara ve dürtmelere sizin metninizle yanıt verir; yalnızca siz uzaktayken veya her zaman

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Araçlar</b></summary>

- **Bağlantı Geçmişi** — Girdiğiniz her sunucu; adresi, takma adınız ve tarihleriyle birlikte. Çift tıklayınca yeniden bağlanır
- **Ek Bilgi** — TeamSpeak'in bilgi panelinde sunucu, kanal veya kişi hakkında ek satırlar. Hangilerinin görüneceğini siz seçersiniz
- **Olay Günlüğü** — TeamSpeak'in eklentilere bildirdiği her şey, canlı olarak ve filtreyle
- **Sorgu Konsolu** — Bulunduğunuz sunucuya ServerQuery komutları gönderir
- **Eski Bağlantımı At** — Bağlandığınızda kendi eski bağlantınızı (zaman aşımına uğramış veya başka bir bilgisayardan açılmış) sunucudan atar ve takma adınızı size geri verir

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Temalar</b></summary>

- **Dark**, **Black** — Yerleşik temalar. TeamSpeak penceresinin tamamını değiştirirler
- **Kendi temanız** — Bir temayı çoğaltın ve 25 rengini değiştirin. Her değişikliği anında görürsünüz
- **Normal** — TeamSpeak'in kendi görünümü

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Genel</b></summary>

- **Dil** — 29 dil. Siz başka bir dil seçene kadar Windows'un dilini kullanır
- **Kısayol tuşları** — En çok kullandığınız işlemler için, TeamSpeak'te **Tools › Options › Hotkeys** altında
- **Sohbet komutları** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Ayarları Yedekle**, **Ayarları Geri Yükle**
- **Günde bir kez yeni sürüm var mı diye bak**

</details>

---

<a id="faq"></a>
## Sık sorulan sorular

**Bir işlem çalışmıyor.**
Büyük olasılıkla o sunucuda bunun için izniniz yok. Sunucunun verdiği yanıtı sohbette görebilirsiniz.

**Bir menü öğesinde kullanılamadığı yazıyor.**
O bölümde bir hata oluştu ve TeamSpeak çalışmaya devam etsin diye bölüm kendini kapattı. Yeniden kullanmak için TeamSpeak'i yeniden başlatın ve lütfen [hatayı bildirin](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Dili nasıl değiştiririm?**
**DOA Plugin › Genel Ayarlar › Dil** altından. Yeniden başlatmanız gerekmez. Yalnızca TeamSpeak'in kısayol tuşları listesindeki adlar yeniden başlatmadan sonra değişir.

**Kendi dilimde hatalı bir metin var.**
Lütfen [bildirin](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Metinler [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n) klasöründedir; her dil için bir dosya vardır.

**Yeniden oluşturulan bir kanalın şifresi de geri gelir mi?**
Hayır. TeamSpeak kanal şifrelerini eklentilere vermez, bu yüzden sizden yeni bir şifre istenir.

**Eklenti verilerimi bir yere gönderiyor mu?**
Hayır. Ayarlar, sohbet günlüğü, gördüğünüz kişiler ve kanal yedekleri bilgisayarınızda, `%APPDATA%\TS3Client\doa-plugin` klasöründeki dosyalardır. Ayrıntılı bilgi için [PRIVACY.md](../../PRIVACY.md) dosyasına bakın.

**Yeni sürümleri haber veriyor mu?**
Evet. Yenilikleri gösterir ve isterseniz yeni sürümü kendisi kurar. Bunu **DOA Plugin › Genel Ayarlar › Yeni sürümler** altından kapatabilirsiniz.

**Eklentiyi nasıl kaldırırım?**
TeamSpeak'te **Tools › Options › Addons** altından. Verileriniz, siz silene kadar yukarıda belirtilen klasörde kalır.

---

## Kaynak koddan derleme

Visual Studio 2022 veya onun Build Tools paketi (C++ ve CMake ile), PowerShell 7, kurulu bir TeamSpeak 3 istemcisi ve TeamSpeak'in kullandığı sürüm olan Qt 5.15.2 gerekir. [aqtinstall](https://github.com/miurahr/aqtinstall) Qt'yi doğru klasöre indirir:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

İlk derleme komutu testleri çalıştırır, ikincisi kurulum paketini `build\packages` klasörüne koyar.

| Klasör | İçeriği |
|---|---|
| `plugins/doa_plugin` | Eklenti ve birim testleri |
| `plugins/doa_testkit` | Uçtan uca testler için gerçek bir TeamSpeak istemcisini yönetir; yalnızca geliştirme içindir |
| `plugins/hello_world` | En küçük eklenti, yenileri için bir şablon |
| `scripts` | Derleme, kurulum, test, çeviriler |
| `third_party` | TeamSpeak'in eklenti SDK'sı ve Qt'nin yeri |

---

## Lisans

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

[GPL-3.0-only](../../LICENSE) lisanslı özgür bir yazılımdır, hiçbir garanti verilmez. Kullanılan kütüphanelerin lisansları: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Yasal bilgiler

### 1. TeamSpeak ürünü değildir

DOA Plugin for TeamSpeak 3, TeamSpeak Systems GmbH tarafından yapılmamıştır; bu şirket tarafından onaylanmaz ve desteklenmez. TeamSpeak, TeamSpeak Systems GmbH'nin ticari markasıdır. [Ticari markalar](../../TRADEMARKS.md)

### 2. TeamSpeak program dosyası içermez

Bu depoda TeamSpeak istemcisi veya sunucusu yoktur. TeamSpeak'in herkese açık eklenti SDK'sı vardır; bu SDK TeamSpeak'e aittir ve DOA Plugin lisansının kapsamında değildir.

### 3. Engelleri aşmaz

Eklenti bir sunucunun izinlerini, banlarını, şifrelerini veya lisans sınırlarını aşmaz.

### 4. Sorumluluk sizde

Bulunduğunuz sunucuların kurallarına uyun. Atma, ban ve kanal silme gibi çok sayıda kişiye uygulanan işlemler gerçek insanları etkiler. Program hiçbir garanti olmadan sunulur ve kullanım riski size aittir. [Sorumluluk reddi](../../DISCLAIMER.md)

### 5. Gizlilik

Ayrıntılı bilgi için [PRIVACY.md](../../PRIVACY.md) dosyasına bakın.
