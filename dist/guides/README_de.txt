FNAF Access für Windows
=======================

Barrierefreie Anpassung von Five Nights at Freddy's (1) für Windows, erstellt von Pía BlindAudioGamer, damit du mit Screenreader, Tastatur oder Gamepad spielen kannst.

Du spielst den Nachtwächter bei Freddy Fazbear's Pizza. Überlebe von 0 bis 6 Uhr morgens, indem du beide Türen, die Flurlichter und 11 Kameras im Auge behältst, ohne dass dir der Strom ausgeht.

Dieses Paket enthält keine Originaldateien des Spiels; du benötigst deine eigene Windows-Kopie von Five Nights at Freddy's (1) (Steam oder portable Version).

Voraussetzungen
---------------
- Windows 10 oder 11 (64-Bit).
- Five Nights at Freddy's (1) für Windows.
- NVDA empfohlen (wechselt automatisch zu Windows SAPI 5, wenn NVDA nicht läuft).
- Stereo-Kopfhörer empfohlen, damit räumliche Tonsignale und Foxys Alarm auf dem linken Ohr klar zu hören sind.

Installation
------------
1. Starte FNAF_Access_Windows_Installer.exe und wähle deine Sprache (Englisch ist Standard; 12 Sprachen sind alphabetisch aufgeführt).
2. Das Programm sucht automatisch im selben Ordner und in Steam nach dem Spiel. Wenn du eine portable Kopie an einem anderen Ort hast, wähle die .exe-Datei über den Explorer aus oder füge ihren Pfad ein.
3. Wenn Windows das Schreiben in den Spielordner blockiert (z. B. unter Programme), bietet es an, in %LOCALAPPDATA%\FNAF_Access_Windows\ zu installieren oder es als Administrator erneut zu versuchen.
4. Am Ende kann eine Desktop-Verknüpfung erstellt werden, dieses Benutzerhandbuch wird geöffnet und du wirst gefragt, ob du den Mod starten möchtest.

Wenn du den Spielordner später verschiebst, verknüpfe ihn erneut unter Optionen -> Spielstatus -> Ausführbare Spieldatei manuell wählen (.exe).

Menüsteuerung
-------------
Tastatur:
- Hoch / Runter (oder W / S): bewegen.
- Links / Rechts (oder A / D): Wert ändern.
- Enter oder Leertaste: bestätigen.
- Escape: zurück.
- R: aktuellen Eintrag wiederholen.
- F1: Hilfe und Tutorials.

Gamepad (XInput):
- Steuerkreuz oder linker Stick: bewegen und Werte ändern.
- A: bestätigen | B: zurück | Y: wiederholen | X: Sprachausgabe stummschalten.

Nachtsteuerung
--------------
NVDA-Zusatztasten (Einfg, Feststelltaste), Umschalt und Steuerung werden niemals blockiert. Alle Spieltasten können unter Optionen -> Tasten anpassen neu belegt werden.

Standard-Tastatur:
- Pfeil links / rechts: Schritt für Schritt über die Mitte zu jeder Tür drehen. Auf dem Monitor: Kameras wechseln.
- Pfeil hoch: in die Mitte schauen. Auf dem Monitor: aktuelle Kamera wiederholen.
- Pfeil runter: Monitor öffnen oder schließen.
- Leertaste: die Tür öffnen oder schließen, zu der du schaust.
- F (gedrückt halten): schaltet das Licht auf der Seite ein, zu der du schaust, solange die Taste gehalten wird; zum Ausschalten loslassen.
- 1 bis 9, 0 und Minus (obere Zahlenreihe): direkt zwischen den Kameras 1A bis 7 wechseln, während der Monitor geöffnet ist.
- M: Telefonanruf stummschalten oder auflegen (wenn gedrückt, bevor die Schaltfläche im Spiel erscheint, wird es vorgemerkt und automatisch aufgelegt).
- T: vollständiges Anruf-Transkript der aktuellen Nacht vorlesen.
- G: schneller Hinweis, was gerade passiert.
- H: Uhrzeit | B: Energie und Verbrauch | I: vollständige Übersicht.
- V: Büro oder aktuelle Kamera ausführlich beschreiben.
- N: Freddys Nase hupen.
- R: letzte Ansage wiederholen.
- F1: schnelle Tastenerinnerung ohne zu pausieren.
- P: Pause (oder Escape im Büro). Hilfe und Tutorials findest du im Pausenmenü.
- Escape: Monitor schließen, falls geöffnet.

Gamepad (XInput):
- Steuerkreuz links/rechts oder linker Stick: schrittweise drehen oder Kamera wechseln.
- A: aktuelle Tür öffnen oder schließen.
- X (gedrückt halten): aktuelles Licht (zum Ausschalten loslassen).
- Y: Monitor öffnen oder schließen | B: Monitor schließen oder Ansicht zentrieren.
- Steuerkreuz hoch: Uhrzeit | Steuerkreuz runter: Energie | Back/Ansicht: Übersicht.
- R3: Szene beschreiben | L3: Anruf stummschalten | Start: Pause.

Gut zu wissen
-------------
- Das Hauptmenü enthält ein geführtes Schritt-für-Schritt-Tutorial (kein Game over, angehaltene Energie) und einen Büro-Übungssimulator mit eigenen Stereo-Geräuschen.
- Unter Optionen kannst du Sprach-Engine (NVDA / SAPI), Lautstärke für Tonsignale, Vibration, Detailgrad, Untertitel, Sprache (12 Sprachen, Standard Englisch) und Tastenbelegung anpassen sowie den Todesverlauf mit Tipps prüfen.
- Alle Übersetzungen befinden sich im Ordner locales\ als UTF-8-JSON-Dateien (Arabisch, Chinesisch vereinfacht, Deutsch, Englisch, Französisch, Italienisch, Polnisch, Portugiesisch Brasilien, Russisch, Serbisch, neutrales Spanisch, Vietnamesisch). Du kannst Sprachen ohne Neukompilierung hinzufügen oder bearbeiten — siehe TRANSLATING.md auf GitHub.
- Die Sprache des Mods kann jederzeit unter Optionen -> Sprache oder direkt im Pausenmenü gewechselt werden. Ein Wechsel zu einem anderen Programm (Alt+Tab) während einer Nacht pausiert das Spiel automatisch, ohne es einzufrieren; wechsle zurück zum Spiel oder zu FNAF Access, um das Pausenmenü zu öffnen.
- Die Telefonanrufe der Nächte 1-5 haben Untertitel, die mit dem tatsächlichen Beginn der Stimme (nach dem Klingeln) synchronisiert sind. Sie pausieren mit dem Spiel und können unter Optionen -> Sprachausgabe oder im Pausenmenü umgeschaltet werden.
- Das Öffnen des Monitors liest die aktuelle Kamera direkt vor (ohne den Vorsatz "Monitor geöffnet"), und Animatronics werden zuerst genannt (z. B. "Freddy, Bonnie und Chica auf der Showbühne, Kamera 1A").

Links und Danksagung
--------------------
Windows-Anpassung von Pía BlindAudioGamer:
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

Vielen Dank an VG Studio für die Android-Barrierefreiheitsarbeit, die diesen Mod inspiriert hat:
- WhatsApp-Kanal: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp-Gruppe: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- E-Mail: vgstudio.acces@gmail.com

Five Nights at Freddy's wurde von Scott Cawthon (Clickteam Fusion) erstellt.
Wenn du einen Fehler findest oder Feedback hast, schreib mir auf Telegram.
