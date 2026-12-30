# FNAF Access cho Windows

<details>
<summary>Đổi ngôn ngữ / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- **Vietnamese — Tiếng Việt** (hiện tại)

</details>

Bản chuyển thể hỗ trợ tiếp cận của **Five Nights at Freddy's (1)** cho Windows do **Pía BlindAudioGamer** thực hiện, được thiết kế để chơi bằng trình đọc màn hình, bàn phím và tay cầm XInput.

Bạn làm bảo vệ ca đêm tại Freddy Fazbear's Pizza (từ 12 giờ đêm đến 6 giờ sáng), canh chừng cả hai cửa, đèn hành lang và 11 camera an ninh mà không để cạn pin.

Kho lưu trữ này không bao gồm các tệp gốc của trò chơi. Bạn cần có bản sao *Five Nights at Freddy's (1)* dành cho Windows của riêng mình (bản Steam hoặc bản di động).

## Yêu cầu

- Windows 10 hoặc 11 (64-bit)
- *Five Nights at Freddy's (1)* cho Windows
- Khuyên dùng [NVDA](https://www.nvaccess.org/) (tự động chuyển sang Windows SAPI 5 nếu NVDA không chạy)
- Khuyên dùng tai nghe stereo để nghe rõ âm thanh định hướng và cảnh báo Foxy bên tai trái

## Cài đặt

Tải xuống `FNAF_Access_Windows_Installer.exe` từ [Bản phát hành v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([tải trực tiếp](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), sau đó:

1. Chạy `FNAF_Access_Windows_Installer.exe` và chọn ngôn ngữ của bạn (mặc định chọn tiếng Anh; 12 ngôn ngữ được liệt kê theo thứ tự bảng chữ cái).
2. Trình cài đặt tự động tìm trò chơi trong cùng thư mục hoặc qua Steam. Với bản di động ở thư mục khác, hãy chọn tệp `.exe` hoặc dán đường dẫn.
3. Nếu quyền ghi vào thư mục trò chơi bị chặn (ví dụ: Program Files), trình cài đặt sẽ đề xuất cài vào `%LOCALAPPDATA%\FNAF_Access_Windows\` hoặc chạy lại với quyền Quản trị viên.
4. Khi hoàn tất, trình cài đặt có thể tạo lối tắt trên Màn hình nền, mở hướng dẫn bằng ngôn ngữ bạn đã chọn và cho phép bạn khởi chạy bản mod.

Nếu sau này bạn di chuyển thư mục trò chơi, hãy liên kết lại trong **Tùy chọn → Trạng thái trò chơi → Chọn tệp chạy trò chơi thủ công (.exe)**.

## Điều khiển

### Các menu
| Hành động | Bàn phím | Tay cầm (XInput) |
| --- | --- | --- |
| Di chuyển | `Lên` / `Xuống` (`W` / `S`) | D-Pad / Cần gạt trái lên/xuống |
| Thay đổi giá trị | `Trái` / `Phải` (`A` / `D`) | D-Pad / Cần gạt trái trái/phải |
| Xác nhận | `Enter` / `Phím Cách` | `A` |
| Quay lại | `Escape` | `B` |
| Đọc lại | `R` | `Y` |
| Im lặng giọng nói | — | `X` |
| Trợ giúp và hướng dẫn | `F1` | `Back` |

### Trong đêm chơi
Các phím bổ trợ của NVDA (`Insert`, `Caps Lock`), `Shift` và `Control` đều được giữ nguyên. Mọi phím chơi game đều có thể gán lại trong **Tùy chọn → Tùy chỉnh phím**.

| Hành động | Bàn phím mặc định | Tay cầm (XInput) |
| --- | --- | --- |
| Quay từng bước / chuyển camera | `Trái` / `Phải` | D-Pad / Cần gạt trái trái/phải |
| Nhìn chính giữa / đọc lại camera | `Lên` | — |
| Bật/tắt màn hình camera | `Xuống` | `Y` |
| Đóng màn hình / nhìn chính giữa | `Escape` | `B` |
| Đóng/mở cửa đang nhìn | `Phím Cách` | `A` |
| Đèn phía đang nhìn (nhấn giữ) | Nhấn giữ `F` | Nhấn giữ `X` |
| Nhảy trực tiếp giữa các camera (khi màn hình mở) | `1`–`9`, `0`, `-` (hàng phím trên) | — |
| Tắt tiếng / xếp lịch cúp cuộc gọi | `M` | `L3` |
| Toàn bộ nội dung cuộc gọi | `T` | — |
| Gợi ý theo thời gian thực | `G` | — |
| Giờ / pin / tóm tắt | `H` / `B` / `I` | D-Pad Lên / Xuống / `Back` |
| Mô tả góc nhìn hiện tại | `V` | `R3` |
| Bóp mũi Freddy | `N` | — |
| Đọc lại thông báo gần nhất | `R` | — |
| Nhắc nhanh phím điều khiển | `F1` | — |
| Tạm dừng (gồm Trợ giúp và hướng dẫn) | `P` (hoặc `Escape` trong văn phòng) | `Start` |

## Ghi chú

- Bao gồm **hướng dẫn từng bước** (không bị thua, pin được đóng băng) và **trình mô phỏng luyện tập trong văn phòng** với các tín hiệu âm thanh stereo riêng.
- **Tùy chọn** cho phép chỉnh bộ đọc giọng nói (NVDA / SAPI), âm lượng tín hiệu, rung tay cầm, mức độ chi tiết, phụ đề, ngôn ngữ (12 ngôn ngữ, mặc định tiếng Anh), tùy chỉnh phím và xem lịch sử tử vong kèm mẹo phòng tránh.
- Các bản dịch cộng đồng nằm trong `locales/*.json` (tiếng Ả Rập, tiếng Trung Giản thể, tiếng Anh, tiếng Pháp, tiếng Đức, tiếng Ý, tiếng Ba Lan, tiếng Bồ Đào Nha Brazil, tiếng Nga, tiếng Serbia, tiếng Tây Ban Nha trung lập, tiếng Việt) — xem [TRANSLATING.md](../TRANSLATING.md) để thêm hoặc cải thiện bản dịch.
- Bạn có thể đổi ngôn ngữ bản mod bất cứ lúc nào trong **Tùy chọn → Ngôn ngữ** hoặc ngay trong **menu tạm dừng** khi đang chơi (12 ngôn ngữ xếp theo A–Z). Chuyển sang chương trình khác (`Alt+Tab`) trong đêm chơi sẽ tự động tạm dừng trò chơi bằng chế độ tạm dừng gốc; chuyển lại vào trò chơi hoặc cửa sổ FNAF Access để mở menu tạm dừng.
- Phụ đề cuộc gọi của các đêm 1–5 bắt đầu sau tiếng chuông điện thoại, luôn đồng bộ khi tạm dừng và có thể bật/tắt trong **Tùy chọn → Thuyết minh** hoặc menu tạm dừng.
- Khi mở màn hình camera, trò chơi đọc thẳng camera hiện tại (không thêm tiền tố *"Đã bật màn hình"*) và đọc tên các animatronic trước (ví dụ: *"Freddy, Bonnie và Chica trên sân khấu chính, camera 1A"*).

## Biên dịch từ mã nguồn

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Liên kết & Ghi công

**Pía BlindAudioGamer** (bản chuyển thể Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (dự án hỗ trợ tiếp cận trên Android đã truyền cảm hứng cho bản mod này):
- Kênh WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Nhóm WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Email: vgstudio.acces@gmail.com

*Five Nights at Freddy's* được sáng tạo bởi Scott Cawthon (Clickteam Fusion).
