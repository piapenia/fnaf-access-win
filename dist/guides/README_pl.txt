FNAF Access dla Windows
=======================

Dostępna adaptacja gry Five Nights at Freddy's (1) dla systemu Windows, stworzona przez Pía BlindAudioGamer, aby można było grać z czytnikiem ekranu, klawiaturą lub padem.

Wcielasz się w nocnego ochroniarza w Freddy Fazbear's Pizza. Przetrwaj od północy do 6:00 rano, kontrolując oboje drzwi, światła w korytarzach i 11 kamer, nie dopuszczając do wyczerpania energii.

Ten pakiet nie zawiera oryginalnych plików gry; potrzebujesz własnej kopii gry Five Nights at Freddy's (1) dla systemu Windows (Steam lub wersja przenośna).

Wymagania
---------
- 64-bitowy system Windows 10 lub 11.
- Five Nights at Freddy's (1) dla systemu Windows.
- Zalecany czytnik NVDA (automatycznie przełącza się na Windows SAPI 5, jeśli NVDA nie jest uruchomiony).
- Zalecane słuchawki stereo, aby dźwięki kierunkowe i alarm Foxy w lewym uchu były wyraźnie słyszalne.

Instalacja
----------
1. Uruchom FNAF_Access_Windows_Installer.exe i wybierz swój język (domyślnie angielski; 12 języków jest wymienionych alfabetycznie).
2. Instalator automatycznie szuka gry w tym samym folderze oraz na platformie Steam. Jeśli przechowujesz wersję przenośną w innym miejscu, wskaż plik .exe przez Eksplorator lub wklej jego ścieżkę.
3. Jeśli Windows zablokuje zapis w folderze gry (np. Program Files), instalator zaproponuje instalację w %LOCALAPPDATA%\FNAF_Access_Windows\ lub ponowienie próby jako Administrator.
4. Na końcu może utworzyć skrót na Pulpicie, otworzyć tę instrukcję i zapytać, czy chcesz uruchomić mod.

Jeśli później przeniesiesz folder gry, wskaż go ponownie w menu Opcje -> Stan gry -> Wybierz plik wykonywalny gry ręcznie (.exe).

Sterowanie w menu
-----------------
Klawiatura:
- Góra / Dół (lub W / S): nawigacja.
- Lewo / Prawo (lub A / D): zmiana wartości.
- Enter lub Spacja: zatwierdź.
- Escape: wstecz.
- R: powtórz bieżący element.
- F1: Pomoc i samouczki.

Pad (XInput):
- Krzyżak lub lewy drążek: nawigacja i zmiana wartości.
- A: zatwierdź | B: wstecz | Y: powtórz | X: ucisz mowę.

Sterowanie podczas nocy
-----------------------
Klawisze modyfikujące NVDA (Insert, Caps Lock), Shift i Control nigdy nie są blokowane. Wszystkie klawisze rozgrywki można zmienić w menu Opcje -> Dostosuj klawisze.

Domyślna klawiatura:
- Strzałki w lewo / w prawo: obrót krok po kroku przez środek w stronę obu drzwi. Na monitorze przełączają kamery.
- Strzałka w górę: spójrz na środek. Na monitorze powtarza bieżącą kamerę.
- Strzałka w dół: otwórz lub zamknij monitor.
- Spacja: otwórz lub zamknij drzwi, na które patrzysz.
- F (przytrzymaj): włącza światło po stronie, na którą patrzysz, dopóki trzymasz klawisz; puść, aby wyłączyć.
- Od 1 do 9, 0 i minus (górny rząd): bezpośredni skok między kamerami od 1A do 7 przy otwartym monitorze.
- M: wycisz lub rozłącz rozmowę telefoniczną (naciśnięcie przed pojawieniem się przycisku w grze zakolejkuje akcję i rozłączy automatycznie).
- T: przeczytaj pełną transkrypcję rozmowy z bieżącej nocy.
- G: szybka wskazówka na temat tego, co dzieje się w tej chwili.
- H: godzina | B: energia i zużycie | I: pełne podsumowanie.
- V: szczegółowo opisz biuro lub bieżącą kamerę.
- N: naciśnij nos Freddy.
- R: powtórz ostatni komunikat.
- F1: szybkie przypomnienie klawiszy bez pauzy.
- P: pauza (lub Escape w biurze). Pomoc i samouczki znajdują się w menu pauzy.
- Escape: zamknij monitor, jeśli jest otwarty.

Pad (XInput):
- Krzyżak lewo/prawo lub lewy drążek: obrót krok po kroku lub zmiana kamery.
- A: otwórz lub zamknij bieżące drzwi.
- X (przytrzymaj): światło po bieżącej stronie (puść, aby wyłączyć).
- Y: otwórz lub zamknij monitor | B: zamknij monitor lub spójrz na środek.
- Krzyżak w górę: godzina | Krzyżak w dół: energia | Back/View: podsumowanie.
- R3: opisz scenę | L3: wycisz rozmowę | Start: pauza.

Warto wiedzieć
--------------
- Menu główne zawiera samouczek krok po kroku (bez przegranej, z zamrożoną energią) oraz symulator treningu w biurze z własnymi dźwiękami stereo.
- W Opcjach możesz dostosować silnik lektora (NVDA / SAPI), głośność sygnałów, wibracje, poziom szczegółowości, napisy, język (12 języków, domyślnie angielski), przypisanie klawiszy oraz przejrzeć historię śmierci z poradami.
- Wszystkie tłumaczenia znajdują się w folderze locales\ jako pliki JSON w kodowaniu UTF-8 (angielski, arabski, chiński uproszczony, francuski, hiszpański neutralny, niemiecki, polski, portugalski brazylijski, rosyjski, serbski, wietnamski, włoski). Możesz dodawać i edytować języki bez ponownej kompilacji — zobacz TRANSLATING.md na GitHubie.
- Język moda można zmienić w dowolnym momencie w menu Opcje -> Język lub bezpośrednio w menu pauzy w trakcie gry. Przełączenie się do innego programu (Alt+Tab) podczas nocy automatycznie wstrzymuje grę bez jej zawieszania; wróć do gry lub do FNAF Access, aby otworzyć menu pauzy.
- Rozmowy telefoniczne z nocy 1-5 mają napisy zsynchronizowane z momentem rozpoczęcia głosu (po dzwonkach). Zatrzymują się wraz z pauzą gry i można je przełączać w menu Opcje -> Narracja lub w menu pauzy.
- Otwarcie monitora od razu odczytuje bieżącą kamerę (bez prefiksu „Monitor podniesiony”), a animatroniki są ogłaszane jako pierwsze (np. „Freddy, Bonnie i Chica na scenie, kamera 1A”).

Linki i podziękowania
---------------------
Adaptacja dla systemu Windows autorstwa Pía BlindAudioGamer:
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

Podziękowania dla VG Studio za pracę nad dostępnością wersji na Androida, która zainspirowała ten mod:
- Kanał WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Grupa WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- E-mail: vgstudio.acces@gmail.com

Gra Five Nights at Freddy's została stworzona przez Scotta Cawthona (Clickteam Fusion).
Jeśli znajdziesz błąd lub masz uwagi, napisz do mnie na Telegramie.
