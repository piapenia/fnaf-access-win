# FNAF Access per Windows

<details>
<summary>Cambia lingua / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- **Italian — Italiano** (attuale)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Adattamento accessibile di **Five Nights at Freddy's (1)** per Windows realizzato da **Pía BlindAudioGamer**, pensato per giocare con screen reader, tastiera e gamepad XInput.

Lavori come guardia notturna da Freddy Fazbear's Pizza (da mezzanotte alle 6 del mattino), tenendo d'occhio entrambe le porte, le luci dei corridoi e 11 telecamere di sicurezza senza esaurire l'energia.

Questo repository non include i file originali del gioco. Devi possedere una tua copia Windows di *Five Nights at Freddy's (1)* (Steam o portatile).

## Requisiti

- Windows 10 o 11 (64 bit)
- *Five Nights at Freddy's (1)* per Windows
- [NVDA](https://www.nvaccess.org/) consigliato (passa automaticamente a Windows SAPI 5 se NVDA non è in esecuzione)
- Cuffie stereo consigliate per l'audio direzionale e per l'avviso di Foxy all'orecchio sinistro

## Installazione

Scarica `FNAF_Access_Windows_Installer.exe` da [Release v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([download diretto](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), poi procedi così:

1. Avvia `FNAF_Access_Windows_Installer.exe` e scegli la tua lingua (tutte e 12 le lingue supportate sono elencate in ordine alfabetico dalla A alla Z, con l'inglese selezionato come predefinito).
2. Il programma rileva automaticamente il gioco nella stessa cartella o tramite Steam. Per copie portatili in un'altra posizione, seleziona il file `.exe` o incolla il percorso.
3. Se Windows blocca la scrittura nella cartella del gioco (ad esempio in Programmi), propone di installare in `%LOCALAPPDATA%\FNAF_Access_Windows\` oppure di riavviare come Amministratore.
4. Al termine può creare un collegamento sul Desktop, apre la guida nella lingua scelta e permette di avviare la mod.

Se sposti il gioco in seguito, ricollegalo da **Opzioni → Stato del gioco → Scegli manualmente l'eseguibile del gioco (.exe)**.

## Comandi

### Menu
| Azione | Tastiera | Gamepad (XInput) |
| --- | --- | --- |
| Spostati | `Su` / `Giù` (`W` / `S`) | Croce direzionale / Levetta sinistra su/giù |
| Cambia valore | `Sinistra` / `Destra` (`A` / `D`) | Croce direzionale / Levetta sinistra sinistra/destra |
| Conferma | `Invio` / `Spazio` | `A` |
| Indietro | `Escape` | `B` |
| Ripeti | `R` | `Y` |
| Silenzia la voce | — | `X` |
| Aiuto e tutorial | `F1` | `Back` |

### Durante la Notte
I tasti modificatori di NVDA (`Insert`, `Bloc Maiusc`), `Maiusc` e `Control` non vengono toccati. Ogni tasto di gioco può essere riassegnato in **Opzioni → Personalizza tasti**.

| Azione | Tastiera predefinita | Gamepad (XInput) |
| --- | --- | --- |
| Gira passo dopo passo / cambia telecamera | `Sinistra` / `Destra` | Croce direzionale / Levetta sinistra sinistra/destra |
| Guarda al centro / ripeti telecamera | `Su` | — |
| Apri o chiudi il monitor delle telecamere | `Giù` | `Y` |
| Chiudi monitor / guarda al centro | `Escape` | `B` |
| Apri o chiudi la porta corrente | `Spazio` | `A` |
| Luce del lato corrente (tieni premuto) | Tieni premuto `F` | Tieni premuto `X` |
| Accesso diretto alle telecamere (monitor aperto) | `1`–`9`, `0`, `-` (fila superiore) | — |
| Silenzia / metti in coda silenziamento chiamata | `M` | `L3` |
| Trascrizione completa della chiamata | `T` | — |
| Consiglio tattico in tempo reale | `G` | — |
| Ora / energia / riepilogo | `H` / `B` / `I` | Croce direzionale Su / Giù / `Back` |
| Descrivi la vista attuale | `V` | `R3` |
| Suona il naso di Freddy | `N` | — |
| Ripeti l'ultimo annuncio | `R` | — |
| Promemoria rapido dei comandi | `F1` | — |
| Pausa (include Aiuto e tutorial) | `P` (o `Escape` in ufficio) | `Start` |

## Note

- Include un **tutorial guidato passo passo** (nessun game over e batteria ferma) e un **simulatore di pratica in ufficio** con segnali audio stereo dedicati.
- **Opzioni** permette di configurare motore vocale (NVDA / SAPI), volume dei segnali sonori, vibrazione, livello di dettaglio, sottotitoli, lingua (12 lingue ordinate dalla A alla Z, inglese predefinito), personalizzazione tasti e cronologia delle morti con consigli.
- Le traduzioni della community si trovano in `locales/*.json` (arabo, cinese semplificato, inglese, francese, tedesco, italiano, polacco, portoghese brasiliano, russo, serbo, spagnolo neutro, vietnamita) — consulta [TRANSLATING.md](../TRANSLATING.md) per aggiungere o migliorare una lingua.
- Puoi cambiare la lingua della mod in qualsiasi momento da **Opzioni → Lingua** o direttamente dal **menu di pausa** durante la partita (12 lingue ordinate dalla A alla Z). Inoltre, passare a un altro programma (`Alt+Tab`) durante una notte mette automaticamente il gioco in pausa tramite la pausa nativa; torna al gioco o alla finestra di FNAF Access per aprire il menu di pausa.
- I sottotitoli delle chiamate delle notti 1–5 partono dopo gli squilli del telefono, restano sincronizzati durante le pause e si possono attivare o disattivare da **Opzioni → Narrazione** o dal menu di pausa.
- Aprendo il monitor viene annunciata direttamente la telecamera corrente (senza il prefisso *"Monitor aperto"* e senza alcun bip di telecamera o monitor), elencando prima gli animatronici presenti (ad esempio, *"Freddy, Bonnie e Chica sul palco principale, telecamera 1A"*).

## Compilazione da sorgente

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Link e Crediti

**Pía BlindAudioGamer** (adattamento per Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (lavoro di accessibilità su Android che ha ispirato questa mod):
- Canale WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Gruppo WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Email: vgstudio.acces@gmail.com

*Five Nights at Freddy's* è stato creato da Scott Cawthon (Clickteam Fusion).
