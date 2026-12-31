<div align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="../images/banner-dark.svg" />
    <source media="(prefers-color-scheme: light)" srcset="../images/banner-light.svg" />
    <img src="../images/banner-dark.svg" alt="DOA Plugin for TeamSpeak 3" width="100%" />
  </picture>
  <p>
    <a href="https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest"><img alt="Bản phát hành mới nhất" src="https://img.shields.io/github/v/release/huseyinymk/doa-plugin-for-teamspeak-3?style=for-the-badge&logo=github&label=release&color=1a1a2e&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TeamSpeak 3.6.0 or newer" src="https://img.shields.io/badge/TeamSpeak-3.6.0%2B-3F7CC0?style=for-the-badge&logo=teamspeak&logoColor=white&labelColor=0d0d0d"/></a>
    <a href="#get-started"><img alt="TS3 API 26" src="https://img.shields.io/badge/TS3_API-26-EC6600?style=for-the-badge&labelColor=0d0d0d"/></a>
    <a href="../../LICENSE"><img alt="GPL-3.0" src="https://img.shields.io/badge/license-GPL--3.0-1a1a2e?style=for-the-badge&labelColor=0d0d0d"/></a>
  </p>
  <p>Những công cụ TeamSpeak 3 chưa bao giờ cho bạn, gói gọn trong một plugin mã nguồn mở: thao tác với nhiều người cùng lúc, bảo vệ kênh của bạn, công cụ ban và quản lý kênh, nhật ký chat, giao diện và nhiều hơn nữa. Có 29 ngôn ngữ.</p>
</div>

<div align="center">
  <p><b>🌐 Ngôn ngữ 🌐</b></p>
  <p><a href="../../README.md">English</a> · <a href="README.tr.md">Türkçe</a> · <a href="README.ar.md">العربية</a> · <a href="README.az.md">Azərbaycanca</a> · <a href="README.bn.md">বাংলা</a> · <a href="README.de.md">Deutsch</a> · <a href="README.el.md">Ελληνικά</a> · <a href="README.es.md">Español</a> · <a href="README.fa.md">فارسی</a></p>
  <p><a href="README.fr.md">Français</a> · <a href="README.he.md">עברית</a> · <a href="README.hi.md">हिन्दी</a> · <a href="README.id.md">Bahasa Indonesia</a> · <a href="README.it.md">Italiano</a> · <a href="README.ja.md">日本語</a> · <a href="README.ko.md">한국어</a> · <a href="README.mr.md">मराठी</a> · <a href="README.nl.md">Nederlands</a> · <a href="README.pl.md">Polski</a></p>
  <p><a href="README.pt-BR.md">Português (Brasil)</a> · <a href="README.ru.md">Русский</a> · <a href="README.sv.md">Svenska</a> · <a href="README.ta.md">தமிழ்</a> · <a href="README.te.md">తెలుగు</a> · <a href="README.th.md">ไทย</a> · <a href="README.ur.md">اردو</a> · <b>Tiếng Việt</b> · <a href="README.zh-CN.md">简体中文</a> · <a href="README.zh-TW.md">繁體中文</a></p>
</div>

<p align="center"><img src="../images/menu.png" width="300" alt="Các mục của DOA Plugin trong menu của một kênh"> <img src="../images/settings.png" width="500" alt="Cửa sổ cài đặt với giao diện Dark"></p>

---

<a id="get-started"></a>
## Bắt đầu

**Yêu cầu:** Windows (64-bit) và client TeamSpeak 3 phiên bản 3.6.

1. Tải tệp `.ts3_plugin` mới nhất từ [trang phát hành](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/releases/latest).
2. Nhấp đúp vào tệp, nhấn **Install** và trả lời "có" cho cả hai câu hỏi. TeamSpeak đều hỏi như vậy trước khi cài bất kỳ plugin nào.
3. Mở TeamSpeak. Menu **DOA Plugin** nằm trên thanh menu và trong menu hiện ra khi bạn nhấp phải vào một kênh hoặc một người.
4. Mở **DOA Plugin › Tùy chọn chung** để thiết lập. Ngôn ngữ, giao diện và mọi thứ khác đều ở đó.

> Bạn làm được gì trên một máy chủ vẫn tùy vào quyền của bạn ở đó. Plugin không thể kick, ban, di chuyển ai hay đọc bất cứ thứ gì nếu bạn không được phép.

---

<a id="features"></a>
## Tính năng (nhấp để mở)

<details>
<summary><img src="../images/icons/mass.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Thao tác hàng loạt</b></summary>

**Mọi người trên máy chủ**

- **Chọc tất cả client**
- **Nhắn tất cả client** — Văn bản dài được chia thành nhiều tin nhắn
- **Gửi tin ngoại tuyến cho tất cả client** — Họ vẫn đọc được dù lúc đó đã rời đi
- **Nhắn mọi kênh** — Ghé qua từng kênh, viết tin nhắn của bạn ở đó rồi đưa bạn về
- **Chuyển tất cả client đến kênh của tôi**
- **Chuyển nhóm máy chủ đến kênh của tôi** — Hoặc tất cả những ai không thuộc nhóm
- **Kick tất cả client khỏi kênh của họ**
- **Kick tất cả client khỏi máy chủ**
- **Ban tất cả client khỏi máy chủ**
- **Xóa tất cả kênh** — Chỉ sau khi bạn gõ `DELETE`

**Một kênh (nhấp phải vào kênh)**

- **Nhắn tất cả client trong kênh**
- **Chọc tất cả client trong kênh**
- **Chuyển client đến kênh của tôi**
- **Chuyển client trong kênh của tôi về đây**
- **Chuyển tất cả client trên máy chủ về đây**
- **Chuyển client đã chọn về đây** — Trước tiên hãy chọn nhiều người trong cây máy chủ bằng Ctrl hoặc Shift, hoặc kéo họ cùng lúc. Họ được chuyển ngay, không có danh sách để kiểm tra
- **Cấp quyền nói cho client trong kênh**
- **Kick client khỏi kênh**
- **Ban client khỏi kênh** — Gán cho họ nhóm kênh dành cho người bị ban và đưa họ ra khỏi kênh
- **Kick client khỏi máy chủ**
- **Ban client khỏi máy chủ**

**Bạn luôn nắm quyền kiểm soát**

- **Bạn thấy rõ ai bị ảnh hưởng** — Mọi thao tác với người dùng đều hiện trước danh sách của họ, xếp theo kênh và có ô tìm kiếm. Bỏ đánh dấu những ai bạn muốn chừa ra. Bản thân bạn không bao giờ có trong danh sách
- **Danh sách tin cậy** — Người và nhóm trong danh sách này được chừa ra khỏi mọi thao tác hàng loạt, trừ khi bạn đánh dấu họ
- **Hoàn tác lần ban hàng loạt gần nhất**
- **Hoàn tác xóa tất cả kênh**
- **Hủy thao tác đang chạy**
- **Chống flood** — Gửi từng lệnh một, dành cho những máy chủ không cho bạn gửi nhiều lệnh cùng lúc

</details>

<details>
<summary><img src="../images/icons/protection.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Bảo vệ</b></summary>

- **Chống di chuyển** — Đưa bạn về khi có người di chuyển bạn hoặc kick bạn khỏi kênh. Bạn chọn ai được di chuyển bạn, và đến những kênh nào
- **Cấm lại gần** — Giữ người khác ở ngoài kênh bạn đang ở: đưa họ về chỗ cũ, kick họ, tắt tiếng họ ở phía bạn hoặc chỉ cảnh báo họ
- **Chặn vào kênh** — Tương tự, nhưng cho bất kỳ kênh nào bạn chọn, mỗi kênh một quy tắc riêng. Ai cứ quay lại có thể bị kick khỏi máy chủ
- **Chặn spam** — Ẩn những cú chọc và tin nhắn trống, quá dài, lặp lại, quá dồn dập hoặc chứa từ bạn đã chặn
- **Xem tin nhắn bị chặn** — 50 tin nhắn bị ẩn gần nhất vẫn đọc lại được, tin cũ hơn nằm trong Nhật ký chat
- **Cảnh báo ghi âm** — Báo cho bạn khi có người bắt đầu ghi âm, và có thể tắt micro của bạn cho đến khi họ dừng

</details>

<details>
<summary><img src="../images/icons/notifications.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Thông báo</b></summary>

- **Thông báo kênh** — Một dòng chat, âm thanh hoặc thông báo Windows khi có người vào hoặc rời kênh bạn chọn. Cũng có thể gửi tin nhắn cho người vừa vào
- **Thông báo bạn bè** — Tương tự, khi một người bạn vào hoặc rời một trong các máy chủ của bạn
- **Bạn bè** — Bạn bè của bạn, kèm nhãn và lần cuối bạn thấy họ

</details>

<details>
<summary><img src="../images/icons/channels.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Kênh</b></summary>

- **Tạo lại kênh đã xóa** — Mọi kênh đều được sao lưu ngầm. Kênh đã xóa sẽ trở lại cùng cài đặt, mô tả, quyền và các kênh con
- **Sao lưu kênh này ngay**
- **Vào khi có chỗ** — Vào một kênh đã đầy ngay khi có chỗ
- **Quay lại kênh trước**
- **Sao chép tên kênh**
- **Sao chép mô tả kênh** — Kèm cả mã định dạng

</details>

<details>
<summary><img src="../images/icons/people.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Người dùng</b></summary>

- **Tìm client** — Tìm một người trên mọi máy chủ đang kết nối, kể cả theo tên họ từng dùng. Nhấp đúp để đến kênh của họ
- **Lịch sử biệt danh** — Mọi tên mà bạn từng thấy một người sử dụng, kèm ngày và máy chủ
- **Ghi chú về client** — Ghi chú và thẻ của riêng bạn về một người. Chỉ mình bạn thấy
- **Đi theo / Ngừng đi theo** — Đi cùng một người từ kênh này sang kênh khác
- **Gửi tin nhắn ngoại tuyến**
- **Gửi tin nhắn ngoại tuyến theo UID** — Dành cho người không có mặt trên máy chủ
- **Thêm/Gỡ nhóm máy chủ theo ID**
- **Sao chép ID duy nhất**

</details>

<details>
<summary><img src="../images/icons/bans.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Quản lý danh sách ban</b></summary>

- **Tìm và sắp xếp** — Theo địa chỉ IP, tên, ID duy nhất, ID myTeamSpeak, lý do hoặc người đã ban
- **Thêm, sửa và xóa lệnh ban** — Có thể xóa nhiều lệnh hoặc tất cả cùng lúc
- **Ban từ lịch sử** — Ban người đã rời máy chủ
- **Xuất và nhập** — Chuyển các lệnh ban sang máy chủ khác hoặc giữ lại một bản sao

</details>

<details>
<summary><img src="../images/icons/chatlog.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Nhật ký chat</b></summary>

- **Lưu tin nhắn của bạn** — Tin nhắn máy chủ, tin nhắn kênh, tin nhắn riêng và những cú chọc, trong một cơ sở dữ liệu trên máy tính của bạn. Bạn chọn máy chủ nào, bao nhiêu tin nhắn và lưu trong bao lâu
- **Tìm kiếm toàn văn** — Cũng tìm được theo người, máy chủ, loại và ngày. Dùng được khi không có kết nối
- **Cuộc trò chuyện** — Toàn bộ tin nhắn riêng với một người, theo thứ tự
- **Xuất văn bản**, **Xuất HTML**

</details>

<details>
<summary><img src="../images/icons/away.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Vắng mặt và trả lời tự động</b></summary>

- **Tự động vắng mặt** — Sau vài phút không dùng bàn phím và chuột, hoặc khi Windows bị khóa. Có thể tắt tiếng bạn và chuyển bạn đến kênh AFK, rồi hoàn tác tất cả khi bạn quay lại
- **Đặt vắng mặt / Quay lại** — Bằng tay, từ menu hoặc bằng phím tắt
- **Trả lời tự động** — Trả lời tin nhắn riêng và cú chọc bằng nội dung của bạn, chỉ khi bạn vắng mặt hoặc luôn luôn

</details>

<details>
<summary><img src="../images/icons/tools.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Công cụ</b></summary>

- **Lịch sử kết nối** — Mọi máy chủ bạn từng vào, kèm địa chỉ, biệt danh của bạn và ngày. Nhấp đúp để kết nối lại
- **Thông tin thêm** — Thêm dòng trong bảng thông tin của TeamSpeak về máy chủ, kênh hoặc một người. Bạn chọn hiện những dòng nào
- **Nhật ký sự kiện** — Mọi thứ TeamSpeak báo cho plugin, theo thời gian thực, có bộ lọc
- **Bảng lệnh Query** — Gửi lệnh ServerQuery đến máy chủ bạn đang ở
- **Kick kết nối cũ** — Khi bạn kết nối, gỡ kết nối cũ của chính bạn (đã hết thời gian chờ hoặc từ máy tính khác) và trả lại biệt danh cho bạn

</details>

<details>
<summary><img src="../images/icons/themes.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Giao diện</b></summary>

- **Dark**, **Black** — Có sẵn. Thay đổi toàn bộ cửa sổ TeamSpeak
- **Của riêng bạn** — Nhân bản một giao diện và đổi 25 màu của nó. Bạn thấy mọi thay đổi ngay lập tức
- **Normal** — Giao diện gốc của TeamSpeak

</details>

<details>
<summary><img src="../images/icons/general.svg" width="20" height="20" align="absmiddle" alt="" /> <b>Chung</b></summary>

- **Ngôn ngữ** — 29 ngôn ngữ. Theo ngôn ngữ của Windows cho đến khi bạn chọn ngôn ngữ khác
- **Phím tắt** — Cho những thao tác bạn dùng nhiều nhất, trong TeamSpeak tại **Tools › Options › Hotkeys**
- **Lệnh chat** — `/doa help`, `/doa version`, `/doa cancel`, `/doa theme <name>`
- **Sao lưu cài đặt**, **Khôi phục cài đặt**
- **Tìm phiên bản mới mỗi ngày một lần**

</details>

---

<a id="faq"></a>
## Câu hỏi thường gặp

**Một thao tác không hoạt động.**
Có lẽ bạn không có quyền cần thiết trên máy chủ đó. Khung chat cho biết máy chủ đã trả lời gì.

**Một mục menu báo là không dùng được.**
Phần đó đã gặp lỗi và tự tắt để TeamSpeak tiếp tục chạy. Hãy khởi động lại TeamSpeak để dùng lại, và vui lòng [báo lỗi](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues).

**Làm sao để đổi ngôn ngữ?**
Trong **DOA Plugin › Tùy chọn chung › Ngôn ngữ**. Không cần khởi động lại. Riêng các tên trong danh sách phím tắt của TeamSpeak chỉ đổi sau khi khởi động lại.

**Có chỗ viết chưa ổn trong ngôn ngữ của tôi.**
Vui lòng [báo lại](https://github.com/huseyinymk/doa-plugin-for-teamspeak-3/issues). Các văn bản nằm trong [`plugins/doa_plugin/resources/i18n`](../../plugins/doa_plugin/resources/i18n), mỗi ngôn ngữ một tệp.

**Kênh được tạo lại có lấy lại được mật khẩu không?**
Không. TeamSpeak không cung cấp mật khẩu kênh cho plugin, nên bạn sẽ được hỏi mật khẩu mới.

**Plugin có gửi dữ liệu của tôi đi đâu không?**
Không. Cài đặt, nhật ký chat, những người bạn từng thấy và bản sao lưu kênh đều là các tệp trên máy tính của bạn, trong `%APPDATA%\TS3Client\doa-plugin`. Để biết thông tin chi tiết, hãy xem [PRIVACY.md](../../PRIVACY.md).

**Nó có báo cho tôi khi có phiên bản mới không?**
Có. Plugin cho bạn thấy có gì mới và tự cài đặt phiên bản mới nếu bạn muốn. Bạn có thể tắt việc này trong **DOA Plugin › Tùy chọn chung › Phiên bản mới**.

**Làm sao để gỡ plugin?**
Trong TeamSpeak, tại **Tools › Options › Addons**. Dữ liệu của bạn vẫn nằm trong thư mục nêu trên cho đến khi bạn xóa nó.

---

## Biên dịch từ mã nguồn

Bạn cần Visual Studio 2022 hoặc Build Tools của nó (có C++ và CMake), PowerShell 7, một client TeamSpeak 3 đã cài đặt và Qt 5.15.2, phiên bản mà TeamSpeak dùng. [aqtinstall](https://github.com/miurahr/aqtinstall) tải Qt về đúng thư mục:

```powershell
git clone https://github.com/huseyinymk/doa-plugin-for-teamspeak-3.git
cd doa-plugin-for-teamspeak-3
aqt install-qt --outputdir third_party/qt5 windows desktop 5.15.2 win64_msvc2019_64
.\scripts\build.ps1 -Test
.\scripts\build.ps1 -Package
```

Lệnh build đầu tiên chạy các bài kiểm thử, lệnh thứ hai đặt gói cài đặt vào `build\packages`.

| Thư mục | Nội dung |
|---|---|
| `plugins/doa_plugin` | Plugin và các kiểm thử đơn vị của nó |
| `plugins/doa_testkit` | Điều khiển một client TeamSpeak thật cho kiểm thử đầu cuối; chỉ dùng để phát triển |
| `plugins/hello_world` | Plugin nhỏ nhất, làm mẫu cho plugin mới |
| `scripts` | Biên dịch, cài đặt, kiểm thử, bản dịch |
| `third_party` | SDK plugin của TeamSpeak, và chỗ để đặt Qt |

---

## Giấy phép

Copyright (C) 2026, 2027 Hüseyin Yamakoğlu · [huseyin@yamakoglu.com](mailto:huseyin@yamakoglu.com)

Phần mềm tự do theo giấy phép [GPL-3.0-only](../../LICENSE), không kèm bất kỳ bảo hành nào. Giấy phép của các thư viện: [THIRD-PARTY-NOTICES.md](../../THIRD-PARTY-NOTICES.md)

---

<a id="legal-notices"></a>
## Thông tin pháp lý

### 1. Không phải sản phẩm của TeamSpeak

DOA Plugin for TeamSpeak 3 không do TeamSpeak Systems GmbH làm ra, bảo chứng hay hỗ trợ. TeamSpeak là nhãn hiệu của TeamSpeak Systems GmbH. [Nhãn hiệu](../../TRADEMARKS.md)

### 2. Không có tệp chương trình TeamSpeak

Kho mã này không chứa client hay máy chủ TeamSpeak. Nó chứa SDK plugin công khai của TeamSpeak; SDK này thuộc về TeamSpeak và không nằm trong phạm vi giấy phép của DOA Plugin.

### 3. Không vượt qua giới hạn

Plugin không vượt qua quyền hạn, lệnh ban, mật khẩu hay giới hạn giấy phép của máy chủ.

### 4. Trách nhiệm của bạn

Hãy tuân theo quy định của các máy chủ bạn tham gia. Thao tác với nhiều người, như kick, ban và xóa kênh, ảnh hưởng đến người thật. Chương trình không kèm bất kỳ bảo hành nào, và bạn tự chịu rủi ro khi sử dụng. [Tuyên bố miễn trừ trách nhiệm](../../DISCLAIMER.md)

### 5. Quyền riêng tư

Để biết thông tin chi tiết, hãy xem [PRIVACY.md](../../PRIVACY.md).
