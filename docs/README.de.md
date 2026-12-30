# FNAF Access für Windows

<details>
<summary>Sprache ändern / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- **German — Deutsch** (aktuell)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Barrierefreie Anpassung von **Five Nights at Freddy's (1)** für Windows von **Pía BlindAudioGamer**, entwickelt für das Spielen mit Screenreader, Tastatur und XInput-Gamepad.

Du arbeitest in der Nachtschicht bei Freddy Fazbear's Pizza (0 bis 6 Uhr) und behältst beide Türen, die Flurlichter und 11 Überwachungskameras im Blick, ohne dass dir der Strom ausgeht.

Dieses Repository enthält keine Originaldateien des Spiels. Du benötigst deine eigene Windows-Kopie von *Five Nights at Freddy's (1)* (Steam oder portable Version).

## Voraussetzungen

- Windows 10 oder 11 (64-Bit)
- *Five Nights at Freddy's (1)* für Windows
- [NVDA](https://www.nvaccess.org/) empfohlen (wechselt automatisch zu Windows SAPI 5, falls NVDA nicht läuft)
- Stereo-Kopfhörer empfohlen für räumliche Tonsignale und Foxys Alarm auf dem linken Ohr

## Installation

Lade `FNAF_Access_Windows_Installer.exe` aus [Release v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) herunter ([direkter Download](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)) und gehe dann wie folgt vor:

1. Starte `FNAF_Access_Windows_Installer.exe` und wähle deine Sprache (Englisch ist standardmäßig ausgewählt; 12 Sprachen sind alphabetisch aufgeführt).
2. Das Installationsprogramm erkennt das Spiel automatisch im selben Ordner oder über Steam. Für portable Kopien an einem anderen Ort wähle die `.exe`-Datei aus oder füge den Pfad ein.
3. Wenn das Schreiben in den Spielordner blockiert ist (z. B. unter Programme), bietet es die Installation in `%LOCALAPPDATA%\FNAF_Access_Windows\` oder einen Neustart als Administrator an.
4. Am Ende kann eine Desktop-Verknüpfung erstellt werden, das Benutzerhandbuch wird in der gewählten Sprache geöffnet und du kannst den Mod direkt starten.

Wenn du das Spiel später verschiebst, verknüpfe es erneut unter **Optionen → Spielstatus → Ausführbare Spieldatei manuell wählen (.exe)**.

## Steuerung

### Menüs
| Aktion | Tastatur | Gamepad (XInput) |
| --- | --- | --- |
| Bewegen | `Hoch` / `Runter` (`W` / `S`) | Steuerkreuz / Linker Stick hoch/runter |
| Wert ändern | `Links` / `Rechts` (`A` / `D`) | Steuerkreuz / Linker Stick links/rechts |
| Bestätigen | `Enter` / `Leertaste` | `A` |
| Zurück | `Escape` | `B` |
| Wiederholen | `R` | `Y` |
| Sprachausgabe stummschalten | — | `X` |
| Hilfe und Tutorials | `F1` | `Back` |

### Während der Nacht
NVDA-Zusatztasten (`Einfg`, `Feststelltaste`), `Umschalt` und `Steuerung` bleiben unverändert. Jede Spieltaste kann unter **Optionen → Tasten anpassen** neu belegt werden.

| Aktion | Standard-Tastatur | Gamepad (XInput) |
| --- | --- | --- |
| Schrittweise drehen / Kamera wechseln | `Links` / `Rechts` | Steuerkreuz / Linker Stick links/rechts |
| In die Mitte schauen / Kamera wiederholen | `Hoch` | — |
| Kameramonitor öffnen oder schließen | `Runter` | `Y` |
| Monitor schließen / in die Mitte schauen | `Escape` | `B` |
| Aktuelle Tür öffnen oder schließen | `Leertaste` | `A` |
| Aktuelles Licht (gedrückt halten) | `F` gedrückt halten | `X` gedrückt halten |
| Direkt zu Kameras springen (bei offenem Monitor) | `1`–`9`, `0`, `-` (obere Zahlenreihe) | — |
| Anruf stummschalten / Stummschaltung vormerken | `M` | `L3` |
| Vollständiges Anruf-Transkript | `T` | — |
| Taktischer Hinweis in Echtzeit | `G` | — |
| Uhrzeit / Energie / Statusübersicht | `H` / `B` / `I` | Steuerkreuz Hoch / Runter / `Back` |
| Aktuelle Ansicht beschreiben | `V` | `R3` |
| Freddys Nase hupen | `N` | — |
| Letzte Ansage wiederholen | `R` | — |
| Schnellhilfe zur Steuerung | `F1` | — |
| Pause (enthält Hilfe und Tutorials) | `P` (oder `Escape` im Büro) | `Start` |

## Hinweise

- Enthält ein **geführtes Schritt-für-Schritt-Tutorial** (ohne Game over, angehaltene Energie) und einen **Büro-Übungssimulator** mit eigenen Stereo-Tonsignalen.
- Unter **Optionen** lassen sich Sprach-Engine (NVDA / SAPI), Lautstärke für Tonsignale, Vibration, Detailgrad, Untertitel, Sprache (12 Sprachen, Standard Englisch), Tastenbelegung sowie der Todesverlauf mit Tipps einsehen und anpassen.
- Community-Übersetzungen befinden sich in `locales/*.json` (Arabisch, Chinesisch vereinfacht, Deutsch, Englisch, Französisch, Italienisch, Polnisch, Portugiesisch Brasilien, Russisch, Serbisch, neutrales Spanisch, Vietnamesisch) — siehe [TRANSLATING.md](../TRANSLATING.md), um eine Sprache hinzuzufügen oder zu verbessern.
- Die Sprache des Mods lässt sich jederzeit unter **Optionen → Sprache** oder direkt im **Pausenmenü** während einer Nacht wechseln (12 Sprachen von A bis Z). Wenn du während einer Nacht zu einem anderen Programm wechselst (`Alt+Tab`), pausiert das Spiel automatisch über seine native Pause; wechsle zurück zum Spiel oder zu FNAF Access, um das Pausenmenü zu öffnen.
- Die Untertitel der Telefonanrufe in den Nächten 1–5 starten nach dem Klingeln, bleiben bei Pausen synchron und können unter **Optionen → Sprachausgabe** oder im Pausenmenü umgeschaltet werden.
- Das Öffnen des Monitors springt direkt zur Kameraansage (ohne den Vorsatz *„Monitor geöffnet“*) und nennt vorhandene Animatronics zuerst (z. B. *„Freddy, Bonnie und Chica auf der Showbühne, Kamera 1A“*).

## Aus dem Quellcode erstellen

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Links und Danksagung

**Pía BlindAudioGamer** (Windows-Anpassung):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (Android-Barrierefreiheitsarbeit, die diesen Mod inspiriert hat):
- WhatsApp-Kanal: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp-Gruppe: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- E-Mail: vgstudio.acces@gmail.com

*Five Nights at Freddy's* wurde von Scott Cawthon (Clickteam Fusion) erstellt.
