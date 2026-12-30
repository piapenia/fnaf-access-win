# FNAF Access dla Windows

<details>
<summary>Zmień język / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- **Polish — Polski** (bieżący)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Dostępna adaptacja gry **Five Nights at Freddy's (1)** dla systemu Windows autorstwa **Pía BlindAudioGamer**, zaprojektowana do gry z czytnikiem ekranu, klawiaturą oraz padem XInput.

Pracujesz na nocnej zmianie w Freddy Fazbear's Pizza (od północy do 6:00 rano), kontrolując oboje drzwi, światła w korytarzach i 11 kamer bezpieczeństwa tak, aby nie zabrakło ci energii.

To repozytorium nie zawiera oryginalnych plików gry. Potrzebujesz własnej kopii gry *Five Nights at Freddy's (1)* dla systemu Windows (ze Steam lub w wersji przenośnej).

## Wymagania

- Windows 10 lub 11 (64-bitowy)
- *Five Nights at Freddy's (1)* dla systemu Windows
- Zalecany czytnik [NVDA](https://www.nvaccess.org/) (w razie braku automatycznie przełącza się na Windows SAPI 5)
- Zalecane słuchawki stereo dla wyraźnego dźwięku kierunkowego oraz alarmu Foxy w lewym uchu

## Instalacja

Pobierz `FNAF_Access_Windows_Installer.exe` ze strony [wydania v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([bezpośrednie pobieranie](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), a następnie:

1. Uruchom `FNAF_Access_Windows_Installer.exe` i wybierz język (domyślnie wybrany jest angielski; 12 języków jest wymienionych alfabetycznie).
2. Instalator automatycznie wykrywa grę w tym samym folderze lub przez Steam. Jeśli masz wersję przenośną w innym miejscu, wskaż plik `.exe` lub wklej ścieżkę.
3. Jeśli zapis w folderze gry jest zablokowany (np. w Program Files), instalator zaproponuje folder `%LOCALAPPDATA%\FNAF_Access_Windows\` lub ponowne uruchomienie jako Administrator.
4. Na końcu może dodać skrót na Pulpicie, otworzyć instrukcję w wybranym języku i pozwolić od razu uruchomić mod.

Jeśli później przeniesiesz folder gry, wskaż go ponownie w menu **Opcje → Stan gry → Wybierz plik wykonywalny gry ręcznie (.exe)**.

## Sterowanie

### W menu
| Akcja | Klawiatura | Pad (XInput) |
| --- | --- | --- |
| Nawigacja | `Góra` / `Dół` (`W` / `S`) | Krzyżak / lewy drążek góra/dół |
| Zmiana wartości | `Lewo` / `Prawo` (`A` / `D`) | Krzyżak / lewy drążek lewo/prawo |
| Zatwierdź | `Enter` / `Spacja` | `A` |
| Wstecz | `Escape` | `B` |
| Powtórz | `R` | `Y` |
| Ucisz mowę | — | `X` |
| Pomoc i samouczki | `F1` | `Back` |

### Podczas nocy
Klawisze modyfikujące NVDA (`Insert`, `Caps Lock`), `Shift` oraz `Control` pozostają nienaruszone. Każdy klawisz akcji można zmienić w menu **Opcje → Dostosuj klawisze**.

| Akcja | Klawiatura (domyślna) | Pad (XInput) |
| --- | --- | --- |
| Obrót krok po kroku / zmiana kamery | `Lewo` / `Prawo` | Krzyżak / lewy drążek lewo/prawo |
| Spójrz na środek / powtórz kamerę | `Góra` | — |
| Otwórz lub zamknij monitor kamer | `Dół` | `Y` |
| Zamknij monitor / środek | `Escape` | `B` |
| Otwórz lub zamknij bieżące drzwi | `Spacja` | `A` |
| Światło po bieżącej stronie (przytrzymaj) | Przytrzymaj `F` | Przytrzymaj `X` |
| Bezpośredni skok do kamer (otwarty monitor) | `1`–`9`, `0`, `-` (górny rząd) | — |
| Wycisz / zakolejkuj rozłączenie rozmowy | `M` | `L3` |
| Pełna transkrypcja rozmowy | `T` | — |
| Wskazówka taktyczna na żywo | `G` | — |
| Godzina / energia / podsumowanie | `H` / `B` / `I` | Krzyżak góra / dół / `Back` |
| Opisz bieżący widok | `V` | `R3` |
| Naciśnij nos Freddy | `N` | — |
| Powtórz ostatni komunikat | `R` | — |
| Szybkie przypomnienie sterowania | `F1` | — |
| Pauza (zawiera Pomoc i samouczki) | `P` (lub `Escape` w biurze) | `Start` |

## Uwagi

- Zawiera **samouczek krok po kroku** (bez przegranej, z zamrożoną energią) oraz **symulator treningu w biurze** z własnymi sygnałami stereo.
- Menu **Opcje** obejmuje silnik mowy (NVDA / SAPI), głośność sygnałów, wibracje, poziom szczegółowości, napisy, język (12 języków, domyślnie angielski), dostosowanie klawiszy oraz historię śmierci ze wskazówkami.
- Tłumaczenia społeczności znajdują się w plikach `locales/*.json` (angielski, arabski, chiński uproszczony, francuski, hiszpański neutralny, niemiecki, polski, portugalski brazylijski, rosyjski, serbski, wietnamski, włoski) — zobacz [TRANSLATING.md](../TRANSLATING.md), aby dodać lub ulepszyć język.
- Język moda można zmienić w dowolnym momencie w menu **Opcje → Język** lub bezpośrednio w **menu pauzy** w trakcie nocy (12 języków od A do Z). Przełączenie się do innego programu (`Alt+Tab`) podczas nocy automatycznie wstrzymuje grę za pomocą jej natywnej pauzy; wróć do gry lub okna FNAF Access, aby otworzyć menu pauzy.
- Napisy rozmów telefonicznych z nocy 1–5 pojawiają się po zakończeniu dzwonienia, pozostają zsynchronizowane podczas pauzy i można je przełączać w menu **Opcje → Narracja** lub w menu pauzy.
- Otwarcie monitora od razu odczytuje bieżącą kamerę (bez prefiksu *„Monitor podniesiony”*) i w pierwszej kolejności wymienia obecne animatroniki (np. *„Freddy, Bonnie i Chica na scenie, kamera 1A”*).

## Kompilacja ze źródeł

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Linki i podziękowania

**Pía BlindAudioGamer** (adaptacja dla systemu Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (praca nad dostępnością wersji na Androida, która zainspirowała ten mod):
- Kanał WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Grupa WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- E-mail: vgstudio.acces@gmail.com

Gra *Five Nights at Freddy's* została stworzona przez Scotta Cawthona (Clickteam Fusion).
