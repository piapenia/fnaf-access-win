FNAF Access for Windows
=======================

Accessible adaptation of Five Nights at Freddy's (1) for Windows, made by Pía BlindAudioGamer so you can play with a screen reader, keyboard, or gamepad.

You play the night-shift guard at Freddy Fazbear's Pizza. Survive from 12 AM to 6 AM watching both doors, hallway lights, and 11 cameras without running out of power.

This package doesn't include original game files; you need your own Windows copy of Five Nights at Freddy's (1) (Steam or portable).

Requirements
------------
- 64-bit Windows 10 or 11.
- Five Nights at Freddy's (1) for Windows.
- NVDA recommended (falls back to Windows SAPI 5 automatically if NVDA isn't running).
- Stereo headphones recommended so directional cues and Foxy's left-ear alert come through clearly.

Installation
------------
1. Run FNAF_Access_Windows_Installer.exe and pick your language (English is default; 12 languages are listed alphabetically).
2. It looks for the game in the same folder and in Steam automatically. If you keep a portable copy elsewhere, select the .exe via Explorer or paste its path.
3. If Windows blocks writing to the game folder (e.g., Program Files), it offers to install to %LOCALAPPDATA%\FNAF_Access_Windows\ or retry as Administrator.
4. At the end it can create a Desktop shortcut, opens this guide, and asks if you want to launch the mod.

If you move the game folder later, re-link it under Options -> Game status -> Choose game executable manually (.exe).

Menu Controls
-------------
Keyboard:
- Up / Down (or W / S): move.
- Left / Right (or A / D): change value.
- Enter or Space: confirm.
- Escape: back.
- R: repeat current item.
- F1: Help and tutorials.

Gamepad (XInput):
- D-Pad or left stick: move and change values.
- A: confirm | B: back | Y: repeat | X: silence speech.

Night Controls
--------------
NVDA modifiers (Insert, Caps Lock), Shift, and Control are never blocked. All gameplay keys can be rebound in Options -> Customize keys.

Default keyboard:
- Left / Right arrows: turn step by step through the center to each door. On the monitor, switch cameras.
- Up arrow: look center. On the monitor, repeat the current camera.
- Down arrow: open or close the monitor.
- Space: open or close the door you are facing.
- F (hold): turns on the light on the side you are facing while held; release to turn it off.
- 1 to 9, 0, and minus (top row): jump between cameras 1A through 7 while the monitor is open.
- M: mute or hang up the phone call (if pressed before the in-game button shows up, it queues and hangs up automatically).
- T: read the full call transcript for the current night.
- G: quick hint for what's happening right now.
- H: time | B: power and usage | I: full summary.
- V: describe the office or current camera in detail.
- N: honk Freddy's nose.
- R: repeat last announcement.
- F1: quick key reminder without pausing.
- P: pause (or Escape in the office). Help and tutorials is inside the pause menu.
- Escape: close the monitor if open.

Gamepad (XInput):
- D-Pad left/right or left stick: step turn or switch camera.
- A: toggle facing door.
- X (hold): facing light (release to turn off).
- Y: toggle monitor | B: close monitor or center view.
- D-Pad up: time | D-Pad down: power | Back/View: summary.
- R3: describe scene | L3: mute call | Start: pause.

Good to Know
------------
- The main menu includes a guided step-by-step tutorial (no game over, frozen power) and an office practice simulator with its own stereo sounds.
- Options lets you tweak narrator engine (NVDA / SAPI), cue volume, vibration, detail level, subtitles, language (12 languages, English default), keybinds, and check death history with tips.
- All translations live in the locales\ folder as UTF-8 JSON files (Arabic, Chinese Simplified, English, French, German, Italian, Polish, Portuguese Brazil, Russian, Serbian, neutral Spanish, Vietnamese). You can add or edit languages without recompiling — see TRANSLATING.md on GitHub.
- You can switch the mod language anytime in Options -> Language or directly from the in-game pause menu. Switching to another program (Alt+Tab) during a night pauses the game automatically without freezing it; switch back to the game or to FNAF Access to open the pause menu.
- Nights 1-5 phone calls have subtitles synced to when the voice actually starts (after the rings). They pause with the game and can be toggled in Options -> Narration or the pause menu.
- Opening the monitor reads the current camera directly (no "Monitor up" prefix), and animatronics are announced first (e.g., "Freddy, Bonnie and Chica on the show stage, camera 1A").

Links & Credits
---------------
Windows adaptation by Pía BlindAudioGamer:
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

Thanks to VG Studio for the Android accessibility work that inspired this mod:
- WhatsApp Channel: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp Group: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Email: vgstudio.acces@gmail.com

Five Nights at Freddy's was created by Scott Cawthon (Clickteam Fusion).
If you find a bug or have feedback, message me on Telegram.
