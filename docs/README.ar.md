# FNAF Access for Windows

<details>
<summary>تغيير اللغة / Change language (12)</summary>

- **Arabic — العربية** (الحالية)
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
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

تكييف متاح للعبة **Five Nights at Freddy's (1)** لنظام Windows من إعداد **Pía BlindAudioGamer**، مصمم للعب باستخدام قارئ الشاشة، ولوحة المفاتيح، وذراع اللعب XInput.

تعمل حارس أمن في الوردية الليلية في Freddy Fazbear's Pizza (من 12 منتصف الليل حتى 6 صباحاً)، وعليك مراقبة البابين وأضواء الممرين و11 كاميرا مراقبة دون استنفاد الطاقة.

لا يتضمن هذا المستودع ملفات اللعبة الأصلية. ستحتاج إلى نسختك الخاصة من *Five Nights at Freddy's (1)* لنظام Windows (عبر Steam أو نسخة محمولة).

## المتطلبات

- نظام Windows 10 أو 11 (64 بت)
- لعبة *Five Nights at Freddy's (1)* لنظام Windows
- يُنصح باستخدام [NVDA](https://www.nvaccess.org/) (ينتقل تلقائياً إلى Windows SAPI 5 إذا لم يكن NVDA قيد التشغيل)
- يُنصح بسماعات ستيريو لسماع الصوت الاتجاهي وتنبيه Foxy في الأذن اليسرى بوضوح

## التثبيت

نزّل ملف `FNAF_Access_Windows_Instalador.exe` من [الإصدار v1.0](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.0) ([تنزيل مباشر](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Instalador.exe))، ثم:

1. شغّل `FNAF_Access_Windows_Instalador.exe` واختر لغتك (الإنجليزية محددة افتراضياً؛ وتُعرض 12 لغة مرتبة أبجدياً).
2. يكتشف المثبّت اللعبة تلقائياً في المجلد نفسه أو عبر Steam. للنسخ المحمولة في مجلد آخر، اختر ملف `.exe` أو الصق المسار.
3. إذا مُنعت الكتابة في مجلد اللعبة (مثل Program Files)، يقترح المثبّت التثبيت في `%LOCALAPPDATA%\FNAF_Access_Windows\` أو إعادة التشغيل كمسؤول.
4. في النهاية يمكنك إنشاء اختصار على سطح المكتب، وفتح الدليل باللغة التي اخترتها، وتشغيل التعديل مباشرة.

إذا نقلت مجلد اللعبة لاحقاً، أعد ربطه من **الخيارات ← حالة اللعبة ← اختيار الملف التنفيذي للعبة يدوياً (.exe)**.

## عناصر التحكم

### القوائم
| الإجراء | لوحة المفاتيح | ذراع اللعب (XInput) |
| --- | --- | --- |
| التنقل | `أعلى` / `أسفل` (`W` / `S`) | أزرار الاتجاهات / العصا اليسرى أعلى/أسفل |
| تغيير القيمة | `يسار` / `يمين` (`A` / `D`) | أزرار الاتجاهات / العصا اليسرى يسار/يمين |
| تأكيد | `Enter` / `المسافة` | `A` |
| رجوع | `Escape` | `B` |
| تكرار | `R` | `Y` |
| إسكات الصوت | `Control` | `X` |
| المساعدة والدروس | `F1` | `Back` |

### أثناء الليلة
لا يتم حجب مفاتيح تعديل NVDA (`Insert`، `Caps Lock`) أو `Shift` أو `Control`. يمكن إعادة تعيين كل مفتاح من مفاتيح اللعب في **الخيارات ← تخصيص المفاتيح**.

| الإجراء | لوحة المفاتيح الافتراضية | ذراع اللعب (XInput) |
| --- | --- | --- |
| الالتفات خطوة بخطوة / تبديل الكاميرا | `يسار` / `يمين` | أزرار الاتجاهات / العصا اليسرى يسار/يمين |
| النظر للوسط / تكرار الكاميرا | `أعلى` | — |
| فتح أو إغلاق شاشة الكاميرات | `أسفل` | `Y` |
| إغلاق الشاشة / العودة للوسط | `Escape` | `B` |
| فتح أو إغلاق الباب المقابل | `المسافة` | `A` |
| ضوء الجانب المقابل (مع الاستمرار) | استمر بالضغط على `F` | استمر بالضغط على `X` |
| الانتقال السريع بين الكاميرات (والشاشة مفتوحة) | `1`–`9`، `0`، `-` (الصف العلوي) | — |
| كتم / جدولة كتم المكالمة | `M` | `L3` |
| النص الكامل للمكالمة | `T` | — |
| تلميح تكتيكي فوري | `G` | — |
| الوقت / الطاقة / الملخص | `H` / `B` / `I` | اتجاه أعلى / أسفل / `Back` |
| وصف المشهد الحالي | `V` | `R3` |
| الضغط على أنف Freddy | `N` | — |
| تكرار آخر إعلان | `R` | — |
| تذكير سريع بعناصر التحكم | `F1` | — |
| إيقاف مؤقت (يشمل المساعدة والدروس) | `P` (أو `Escape` في المكتب) | `Start` |
| إسكات الصوت | `Control` | — |

## ملاحظات

- يتضمن **دليلاً تعليمياً موجّهاً خطوة بخطوة** (دون خسارة ومع بطارية مجمدة) و**محاكي تدريب للمكتب** بأصوات ستيريو مخصصة.
- تغطي **الخيارات** محرك الصوت (NVDA / SAPI)، ومستوى صوت التنبيهات، والاهتزاز، ومستوى التفصيل، وترجمة المكالمات، واللغة (12 لغة، الإنجليزية افتراضياً)، وتخصيص المفاتيح، وسجل الخسارات مع نصائح.
- توجد ترجمات المجتمع في `locales/*.json` (العربية، الصينية المبسطة، الإنجليزية، الفرنسية، الألمانية، الإيطالية، البولندية، البرتغالية البرازيلية، الروسية، الصربية، الإسبانية المحايدة، الفيتنامية) — راجع [TRANSLATING.md](../TRANSLATING.md) لإضافة لغة أو تحسينها.
- تبدأ ترجمة مكالمات الليالي 1–5 بعد رنين الهاتف، وتبقى متزامنة عند الإيقاف المؤقت، ويمكن تفعيلها أو تعطيلها من **الخيارات ← السرد الصوتي** أو قائمة الإيقاف المؤقت.
- عند فتح الشاشة يتم الإعلان عن الكاميرا مباشرة (دون عبارة *"تم رفع الشاشة"*)، وتُذكر الشخصيات الآلية أولاً (مثلاً: *"Freddy وBonnie وChica على المسرح الرئيسي، الكاميرا 1A"*).

## البناء من المصدر

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Instalador.exe --self-test
```

## الروابط والشكر والتقدير

**Pía BlindAudioGamer** (تكييف Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (عمل الإتاحة على Android الذي ألهم هذا التعديل):
- قناة WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- مجموعة WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- البريد الإلكتروني: vgstudio.acces@gmail.com

لعبة *Five Nights at Freddy's* من ابتكار Scott Cawthon (Clickteam Fusion).
