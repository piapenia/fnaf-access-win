FNAF Access za Windows
======================

Pristupačna adaptacija igre Five Nights at Freddy's (1) za Windows, koju je napravila Pía BlindAudioGamer kako bi mogao da igraš pomoću čitača ekrana, tastature ili džojstika.

Igraš kao noćni čuvar u restoranu Freddy Fazbear's Pizza. Preživi od ponoći do 6 ujutru prateći oba vrata, svetla u hodnicima i 11 kamera bez pražnjenja baterije.

Ovaj paket ne sadrži originalne datoteke igre; potrebna ti je sopstvena Windows kopija igre Five Nights at Freddy's (1) (Steam ili prenosiva verzija).

Zahtevi
-------
- 64-bitni Windows 10 ili 11.
- Five Nights at Freddy's (1) za Windows.
- Preporučen NVDA (automatski prelazi na Windows SAPI 5 ako NVDA nije pokrenut).
- Preporučene stereo slušalice kako bi se prostorni signali i Foxy upozorenje u levom uhu jasno čuli.

Instalacija
-----------
1. Pokreni FNAF_Access_Windows_Installer.exe i izaberi svoj jezik (engleski je podrazumevan; 12 jezika je poređano abecednim redom).
2. Instaler automatski traži igru u istoj fascikli i na Steam-u. Ako imaš prenosivu kopiju na drugom mestu, izaberi .exe datoteku kroz Explorer ili nalepi njenu putanju.
3. Ako Windows blokira upis u fasciklu igre (npr. Program Files), ponudiće instalaciju u %LOCALAPPDATA%\FNAF_Access_Windows\ ili ponovni pokušaj kao administrator.
4. Na kraju može da napravi prečicu na radnoj površini, otvara ovo uputstvo i pita da li želiš da pokreneš mod.

Ako kasnije premestiš fasciklu igre, ponovo je poveži u Opcije -> Status igre -> Ručno izaberi izvršnu datoteku igre (.exe).

Kontrole u menijima
-------------------
Tastatura:
- Gore / Dole (ili W / S): pomeranje.
- Levo / Desno (ili A / D): promena vrednosti.
- Enter ili Razmak: potvrda.
- Escape: nazad.
- R: ponovi trenutnu stavku.
- F1: Pomoć i tutorijali.

Džojstik (XInput):
- Krstić ili leva palica: pomeranje i promena vrednosti.
- A: potvrda | B: nazad | Y: ponovi | X: utišaj govor.

Noćne kontrole
--------------
NVDA modifikatori (Insert, Caps Lock), Shift i Control nikada nisu blokirani. Svi tasteri za igranje mogu da se promene u Opcije -> Prilagodi tastere.

Podrazumevana tastatura:
- Strelice Levo / Desno: okretanje korak po korak kroz centar ka svakim vratima. Na monitoru, promena kamera.
- Strelica Gore: pogledaj u centar. Na monitoru, ponovi trenutnu kameru.
- Strelica Dole: otvori ili zatvori monitor.
- Razmak: otvori ili zatvori vrata u koja gledaš.
- F (drži): uključuje svetlo na strani u koju gledaš dok ga držiš; pusti da ga isključiš.
- Od 1 do 9, 0 i minus (gornji red): direktan prelazak između kamera od 1A do 7 dok je monitor otvoren.
- M: utišaj ili prekini telefonski poziv (ako pritisneš pre nego što se dugme pojavi u igri, zahtev se stavlja na čekanje i poziv se automatski prekida).
- T: pročitaj ceo transkript poziva za trenutnu noć.
- G: brzi taktički savet za ono što se trenutno dešava.
- H: vreme | B: baterija i potrošnja | I: puni sažetak.
- V: detaljno opiši kancelariju ili trenutnu kameru.
- N: pritisni nos od Freddy.
- R: ponovi poslednje obaveštenje.
- F1: brzi podsetnik tastera bez pauziranja.
- P: pauza (ili Escape u kancelariji). Pomoć i tutorijali se nalaze u meniju pauze.
- Escape: zatvori monitor ako je otvoren.

Džojstik (XInput):
- Krstić levo/desno ili leva palica: okretanje korak po korak ili promena kamere.
- A: otvori/zatvori vrata u koja gledaš.
- X (drži): svetlo na strani u koju gledaš (pusti da ga isključiš).
- Y: otvori/zatvori monitor | B: zatvori monitor ili vrati pogled u centar.
- Krstić gore: vreme | Krstić dole: baterija | Back/View: sažetak.
- R3: opiši scenu | L3: utišaj poziv | Start: pauza.

Dobro je znati
--------------
- Glavni meni sadrži vođeni tutorijal korak po korak (bez kraja igre, zaustavljena baterija) i simulator vežbe u kancelariji sa sopstvenim stereo zvukovima.
- U Opcijama možeš podesiti govorni modul (NVDA / SAPI), jačinu zvučnih signala, vibraciju, nivo detalja, titlove, jezik (12 jezika, podrazumevano engleski), prilagoditi tastere i proveriti istoriju smrti sa savetima.
- Svi prevodi nalaze se u fascikli locales\ kao UTF-8 JSON datoteke (arapski, kineski pojednostavljeni, engleski, francuski, nemački, italijanski, poljski, portugalski Brazil, ruski, srpski, neutralni španski, vijetnamski). Možeš dodavati ili menjati jezike bez ponovnog kompajliranja — pogledaj TRANSLATING.md na GitHub-u.
- Jezik moda možeš promeniti u bilo kom trenutku u Opcije -> Jezik ili direktno iz menija pauze tokom igre. Prebacivanje na drugi program (Alt+Tab) tokom noći automatski pauzira igru bez zamrzavanja; vrati se u igru ili u FNAF Access da otvoriš meni pauze.
- Telefonski pozivi za noći 1-5 imaju titlove sinhronizovane sa trenutkom kada glas zaista počinje (posle zvonjenja). Pauziraju se zajedno sa igrom i mogu se uključiti ili isključiti u Opcije -> Naracija ili u meniju pauze.
- Otvaranje monitora odmah čita trenutnu kameru (bez prefiksa "Monitor otvoren"), a animatronici se navode prvi (npr. "Freddy, Bonnie i Chica na glavnoj bini, kamera 1A").

Veze i zasluge
--------------
Windows adaptacija: Pía BlindAudioGamer:
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

Hvala studiju VG Studio za rad na pristupačnosti na Androidu koji je inspirisao ovaj mod:
- WhatsApp kanal: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp grupa: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Imejl: vgstudio.acces@gmail.com

Five Nights at Freddy's je kreirao Scott Cawthon (Clickteam Fusion).
Ako pronađeš grešku ili imaš povratne informacije, piši mi na Telegramu.
