# FNAF Access for Windows

<details>
<summary>Change language (12 languages)</summary>

- [Arabic — العربية](docs/README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](docs/README.zh-CN.md)
- **English** (current)
- [French — Français](docs/README.fr.md)
- [German — Deutsch](docs/README.de.md)
- [Italian — Italiano](docs/README.it.md)
- [Polish — Polski](docs/README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](docs/README.pt-BR.md)
- [Russian — Русский](docs/README.ru.md)
- [Serbian — Srpski](docs/README.sr.md)
- [Spanish — Español](README.es.md)
- [Vietnamese — Tiếng Việt](docs/README.vi.md)

</details>

Accessible adaptation of **Five Nights at Freddy's (1)** for Windows by **Pía BlindAudioGamer**, designed for screen-reader, keyboard, and XInput gamepad play.

You work the night shift at Freddy Fazbear's Pizza (12 AM to 6 AM), keeping an eye on both doors, hallway lights, and 11 security cameras without draining your power.

This repository does not include original game files. You need your own Windows copy of *Five Nights at Freddy's (1)* (Steam or portable).

## Requirements

- Windows 10 or 11 (64-bit)
- *Five Nights at Freddy's (1)* for Windows
- [NVDA](https://www.nvaccess.org/) recommended (automatically falls back to Windows SAPI 5)
- Stereo headphones recommended for directional audio and Foxy's left-ear alert

## Installation

Download `FNAF_Access_Windows_Installer.exe` from [Release v1.0](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.0) ([direct download](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), then:

1. Run `FNAF_Access_Windows_Installer.exe` and choose your language (English is selected by default; 12 languages are listed alphabetically).
2. It detects the game automatically in the same folder or via Steam. For portable copies elsewhere, pick the `.exe` or paste the path.
3. If writing to the game folder is blocked (e.g., Program Files), it offers `%LOCALAPPDATA%\FNAF_Access_Windows\` or relaunching as Administrator.
4. At the end it can add a Desktop shortcut, opens the guide in your chosen language, and lets you launch the mod.

If you move the game later, re-link it from **Options → Game status → Choose game executable manually (.exe)**.

## Controls

### Menus
| Action | Keyboard | Gamepad (XInput) |
| --- | --- | --- |
| Move | `Up` / `Down` (`W` / `S`) | D-Pad / Left stick up/down |
| Change value | `Left` / `Right` (`A` / `D`) | D-Pad / Left stick left/right |
| Confirm | `Enter` / `Space` | `A` |
| Back | `Escape` | `B` |
| Repeat | `R` | `Y` |
| Silence speech | `Control` | `X` |
| Help and tutorials | `F1` | `Back` |

### During the Night
NVDA modifier keys (`Insert`, `Caps Lock`), `Shift`, and `Control` are left untouched. Every gameplay key can be rebound in **Options → Customize keys**.

| Action | Default Keyboard | Gamepad (XInput) |
| --- | --- | --- |
| Turn step by step / switch camera | `Left` / `Right` | D-Pad / Left stick left/right |
| Look center / repeat camera | `Up` | — |
| Toggle camera monitor | `Down` | `Y` |
| Close monitor / center | `Escape` | `B` |
| Open/close facing door | `Space` | `A` |
| Facing light (hold) | Hold `F` | Hold `X` |
| Jump cameras (monitor open) | `1`–`9`, `0`, `-` (top row) | — |
| Mute / queue call mute | `M` | `L3` |
| Full call transcript | `T` | — |
| Real-time hint | `G` | — |
| Time / power / summary | `H` / `B` / `I` | D-Pad Up / Down / `Back` |
| Describe current view | `V` | `R3` |
| Honk Freddy's nose | `N` | — |
| Repeat last announcement | `R` | — |
| Quick controls reminder | `F1` | — |
| Pause (includes Help & tutorials) | `P` (or `Escape` in office) | `Start` |
| Silence speech | `Control` | — |

## Notes

- Includes a **guided step-by-step tutorial** (no deaths, frozen battery) and an **office practice simulator** with custom stereo cues.
- **Options** covers voice engine (NVDA / SAPI), cue volume, vibration, detail level, subtitles, language (12 languages, English default), keybinds, and death history with tips.
- Community translations live in `locales/*.json` (Arabic, Chinese Simplified, English, French, German, Italian, Polish, Portuguese Brazil, Russian, Serbian, neutral Spanish, Vietnamese) — see [TRANSLATING.md](TRANSLATING.md) to add or improve a language.
- Switching to another program (`Alt+Tab`) during a night pauses it. Switch back to the game or to the mod's window to reach the pause menu.
- The game runs in a window so that pausing and `Alt+Tab` are instant. To keep it in full screen, set `windowed_game=0` in `fnaf_access_win.ini`.
- Nights 1–5 call subtitles start after the phone rings, stay synced across pauses, and can be toggled from **Options → Narration** or the pause menu.
- Opening the monitor jumps straight to the camera announcement (no *"Monitor up"* prefix) and names any animatronics first (e.g., *"Freddy, Bonnie and Chica on the show stage, camera 1A"*).

## Build from Source

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Links & Credits

**Pía BlindAudioGamer** (Windows adaptation):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (Android accessibility work that inspired this mod):
- WhatsApp Channel: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp Group: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Email: vgstudio.acces@gmail.com

*Five Nights at Freddy's* was created by Scott Cawthon (Clickteam Fusion).
