FNAF Access per Windows
=======================

Adattamento accessibile di Five Nights at Freddy's (1) per Windows, realizzato da Pía BlindAudioGamer affinché tu possa giocare con screen reader, tastiera o gamepad.

Interpreti la guardia notturna da Freddy Fazbear's Pizza. Sopravvivi da mezzanotte alle 6 del mattino controllando entrambe le porte, le luci dei corridoi e 11 telecamere senza rimanere senza energia.

Questo pacchetto non include i file originali del gioco; hai bisogno di una tua copia Windows di Five Nights at Freddy's (1) (Steam o portatile).

Requisiti
---------
- Windows 10 o 11 a 64 bit.
- Five Nights at Freddy's (1) per Windows.
- NVDA consigliato (passa automaticamente a Windows SAPI 5 se NVDA non è in esecuzione).
- Cuffie stereo consigliate per percepire chiaramente i segnali direzionali e l'avviso di Foxy all'orecchio sinistro.

Installazione
-------------
1. Avvia FNAF_Access_Windows_Installer.exe e scegli la tua lingua (l'inglese è predefinito; 12 lingue sono elencate in ordine alfabetico).
2. Cerca automaticamente il gioco nella stessa cartella e in Steam. Se tieni una copia portatile altrove, seleziona il file .exe tramite Esplora file o incolla il percorso.
3. Se Windows blocca la scrittura nella cartella del gioco (ad esempio in Programmi), propone di installare in %LOCALAPPDATA%\FNAF_Access_Windows\ oppure di riprovare come Amministratore.
4. Al termine può creare un collegamento sul Desktop, apre questa guida e ti chiede se vuoi avviare la mod.

Se sposti la cartella del gioco in seguito, ricollegala da Opzioni -> Stato del gioco -> Scegli manualmente l'eseguibile del gioco (.exe).

Comandi dei Menu
----------------
Tastiera:
- Su / Giù (oppure W / S): sposta.
- Sinistra / Destra (oppure A / D): cambia valore.
- Invio o Spazio: conferma.
- Escape: indietro.
- R: ripete la voce corrente.
- F1: Aiuto e tutorial.

Gamepad (XInput):
- Croce direzionale o levetta sinistra: sposta e cambia i valori.
- A: conferma | B: indietro | Y: ripeti | X: silenzia la voce.

Comandi della Notte
-------------------
I tasti modificatori di NVDA (Insert, Bloc Maiusc), Maiusc e Control non vengono mai bloccati. Tutti i tasti di gioco possono essere personalizzati in Opzioni -> Personalizza tasti.

Tastiera predefinita:
- Frecce Sinistra / Destra: girano passo dopo passo passando dal centro verso ciascuna porta. Sul monitor, cambiano telecamera.
- Freccia Su: guarda al centro. Sul monitor, ripete la telecamera corrente.
- Freccia Giù: apre o chiude il monitor.
- Spazio: apre o chiude la porta che stai guardando.
- F (tieni premuto): accende la luce del lato che stai guardando finché resti premuto; rilascia per spegnerla.
- Da 1 a 9, 0 e meno (fila superiore): saltano tra le telecamere dalla 1A alla 7 mentre il monitor è aperto.
- M: silenzia o chiude la chiamata telefonica (se premuto prima che compaia il pulsante nel gioco, mette in coda l'azione e chiude automaticamente).
- T: legge la trascrizione completa della chiamata della notte corrente.
- G: consiglio rapido su cosa sta succedendo in quel momento.
- H: ora | B: energia e consumo | I: riepilogo completo.
- V: descrive in dettaglio l'ufficio o la telecamera corrente.
- N: suona il naso di Freddy.
- R: ripete l'ultimo annuncio.
- F1: promemoria rapido dei tasti senza mettere in pausa.
- P: pausa (oppure Escape in ufficio). Aiuto e tutorial si trova dentro il menu di pausa.
- Escape: chiude il monitor se è aperto.

Gamepad (XInput):
- Croce direzionale sinistra/destra o levetta sinistra: gira passo dopo passo o cambia telecamera.
- A: apre o chiude la porta corrente.
- X (tieni premuto): luce del lato corrente (rilascia per spegnere).
- Y: apre o chiude il monitor | B: chiude il monitor o centra la vista.
- Croce direzionale su: ora | Croce direzionale giù: energia | Back/View: riepilogo.
- R3: descrivi scena | L3: silenzia chiamata | Start: pausa.

Buono a Sapersi
---------------
- Il menu principale include un tutorial guidato passo passo (nessun game over ed energia ferma) e un simulatore di pratica in ufficio con suoni stereo dedicati.
- Opzioni ti consente di regolare motore vocale (NVDA / SAPI), volume dei segnali sonori, vibrazione, livello di dettaglio, sottotitoli, lingua (12 lingue, inglese predefinito), personalizzazione tasti e consultare la cronologia delle morti con consigli.
- Tutte le traduzioni si trovano nella cartella locales\ come file JSON UTF-8 (arabo, cinese semplificato, inglese, francese, tedesco, italiano, polacco, portoghese brasiliano, russo, serbo, spagnolo neutro, vietnamita). Puoi aggiungere o modificare lingue senza ricompilare — consulta TRANSLATING.md su GitHub.
- Puoi cambiare la lingua della mod in qualsiasi momento in Opzioni -> Lingua o direttamente dal menu di pausa in partita. Passare a un altro programma (Alt+Tab) durante una notte mette il gioco in pausa automaticamente senza bloccarlo; torna al gioco o a FNAF Access per aprire il menu di pausa.
- Le chiamate telefoniche delle notti 1-5 hanno sottotitoli sincronizzati con il momento in cui la voce inizia davvero (dopo gli squilli). Si fermano quando metti in pausa il gioco e si possono attivare o disattivare in Opzioni -> Narrazione o nel menu di pausa.
- Aprire il monitor legge direttamente la telecamera corrente (senza il prefisso "Monitor aperto" e senza bip di telecamera o monitor), e gli animatronici vengono annunciati per primi (ad esempio, "Freddy, Bonnie e Chica sul palco principale, telecamera 1A").

Link e Crediti
--------------
Adattamento per Windows a cura di Pía BlindAudioGamer:
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

Grazie a VG Studio per il lavoro di accessibilità su Android che ha ispirato questa mod:
- Canale WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Gruppo WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Email: vgstudio.acces@gmail.com

Five Nights at Freddy's è stato creato da Scott Cawthon (Clickteam Fusion).
Se trovi un bug o vuoi inviare un feedback, scrivimi su Telegram.
