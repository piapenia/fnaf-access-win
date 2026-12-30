# FNAF Access za Windows

<details>
<summary>Promeni jezik / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- **Serbian — Srpski** (trenutni)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Pristupačna adaptacija igre **Five Nights at Freddy's (1)** za Windows koju je napravila **Pía BlindAudioGamer**, osmišljena za igranje pomoću čitača ekrana, tastature i XInput džojstika.

Radiš noćnu smenu u restoranu Freddy Fazbear's Pizza (od ponoći do 6 ujutru), pazeći na oba vrata, svetla u hodnicima i 11 bezbednosnih kamera bez pražnjenja baterije.

Ovaj repozitorijum ne sadrži originalne datoteke igre. Potrebna ti je sopstvena Windows kopija igre *Five Nights at Freddy's (1)* (Steam ili prenosiva verzija).

## Zahtevi

- Windows 10 ili 11 (64-bitni)
- *Five Nights at Freddy's (1)* za Windows
- Preporučen [NVDA](https://www.nvaccess.org/) (automatski prelazi na Windows SAPI 5 ako NVDA nije pokrenut)
- Preporučene stereo slušalice za prostorni zvuk i Foxy upozorenje u levom uhu

## Instalacija

Preuzmi `FNAF_Access_Windows_Installer.exe` sa stranice [Izdanje v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([direktno preuzimanje](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), a zatim:

1. Pokreni `FNAF_Access_Windows_Installer.exe` i izaberi svoj jezik (podrazumevano je izabran engleski; 12 jezika je poređano abecednim redom).
2. Instaler automatski pronalazi igru u istoj fascikli ili putem Steam-a. Za prenosive kopije na drugoj lokaciji izaberi `.exe` datoteku ili nalepi putanju.
3. Ako je upis u fasciklu igre blokiran (npr. Program Files), ponudiće instalaciju u `%LOCALAPPDATA%\FNAF_Access_Windows\` ili ponovno pokretanje kao administrator.
4. Na kraju može da napravi prečicu na radnoj površini, otvara uputstvo na izabranom jeziku i omogućava ti da pokreneš mod.

Ako kasnije premestiš igru, ponovo je poveži u **Opcije → Status igre → Ručno izaberi izvršnu datoteku igre (.exe)**.

## Kontrole

### Meniji
| Radnja | Tastatura | Džojstik (XInput) |
| --- | --- | --- |
| Pomeranje | `Gore` / `Dole` (`W` / `S`) | Krstić / Leva palica gore/dole |
| Promena vrednosti | `Levo` / `Desno` (`A` / `D`) | Krstić / Leva palica levo/desno |
| Potvrda | `Enter` / `Razmak` | `A` |
| Nazad | `Escape` | `B` |
| Ponovi | `R` | `Y` |
| Utišaj govor | — | `X` |
| Pomoć i tutorijali | `F1` | `Back` |

### Tokom noći
NVDA modifikatorski tasteri (`Insert`, `Caps Lock`), `Shift` i `Control` ostaju netaknuti. Svaki taster za igranje može da se prilagodi u **Opcije → Prilagodi tastere**.

| Radnja | Podrazumevana tastatura | Džojstik (XInput) |
| --- | --- | --- |
| Okret korak po korak / promena kamere | `Levo` / `Desno` | Krstić / Leva palica levo/desno |
| Pogledaj u centar / ponovi kameru | `Gore` | — |
| Otvori/zatvori monitor kamera | `Dole` | `Y` |
| Zatvori monitor / centar | `Escape` | `B` |
| Otvori/zatvori vrata u koja gledaš | `Razmak` | `A` |
| Svetlo na strani u koju gledaš (drži) | Drži `F` | Drži `X` |
| Direktan skok na kamere (monitor otvoren) | `1`–`9`, `0`, `-` (gornji red) | — |
| Utišaj / zakaži prekid poziva | `M` | `L3` |
| Ceo transkript poziva | `T` | — |
| Taktički savet u realnom vremenu | `G` | — |
| Vreme / baterija / sažetak | `H` / `B` / `I` | Krstić Gore / Dole / `Back` |
| Opiši trenutni pogled | `V` | `R3` |
| Pritisni nos od Freddy | `N` | — |
| Ponovi poslednje obaveštenje | `R` | — |
| Brzi podsetnik kontrola | `F1` | — |
| Pauza (uključuje Pomoć i tutorijale) | `P` (ili `Escape` u kancelariji) | `Start` |

## Napomene

- Uključuje **vođeni tutorijal korak po korak** (bez smrti, zaustavljena baterija) i **simulator vežbe u kancelariji** sa sopstvenim stereo zvučnim signalima.
- **Opcije** obuhvataju govorni modul (NVDA / SAPI), jačinu zvučnih signala, vibraciju, nivo detalja, titlove, jezik (12 jezika, podrazumevano engleski), prilagođavanje tastera i istoriju smrti sa savetima.
- Prevodi zajednice nalaze se u `locales/*.json` (arapski, kineski pojednostavljeni, engleski, francuski, nemački, italijanski, poljski, portugalski Brazil, ruski, srpski, neutralni španski, vijetnamski) — pogledaj [TRANSLATING.md](../TRANSLATING.md) da dodaš ili poboljšaš jezik.
- Jezik moda možeš promeniti u bilo kom trenutku u **Opcije → Jezik** ili direktno iz **menija pauze** tokom igre (12 jezika poređanih od A do Z). Prebacivanje na drugi program (`Alt+Tab`) tokom noći automatski pauzira igru pomoću njene izvorne pauze; vrati se u igru ili u prozor FNAF Access da otvoriš meni pauze.
- Titlovi telefonskih poziva za noći 1–5 počinju nakon zvonjenja telefona, ostaju sinhronizovani tokom pauze i mogu se uključiti ili isključiti u **Opcije → Naracija** ili u meniju pauze.
- Otvaranje monitora odmah čita trenutnu kameru (bez prefiksa *„Monitor otvoren“*) i prvo navodi animatronike ako su prisutni (npr. *„Freddy, Bonnie i Chica na glavnoj bini, kamera 1A“*).

## Izgradnja iz izvornog koda

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Veze i zasluge

**Pía BlindAudioGamer** (Windows adaptacija):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (rad na pristupačnosti za Android koji je inspirisao ovaj mod):
- WhatsApp kanal: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp grupa: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Imejl: vgstudio.acces@gmail.com

*Five Nights at Freddy's* je kreirao Scott Cawthon (Clickteam Fusion).
