FNAF Access pour Windows
========================

Adaptation accessible de Five Nights at Freddy's (1) pour Windows, réalisée par Pía BlindAudioGamer afin que vous puissiez jouer avec un lecteur d'écran, au clavier ou à la manette.

Vous incarnez le gardien de nuit chez Freddy Fazbear's Pizza. Survivez de minuit à 6 heures du matin en surveillant les deux portes, les lumières des couloirs et 11 caméras sans manquer d'énergie.

Ce pack n'inclut pas les fichiers originaux du jeu ; vous devez posséder votre propre copie Windows de Five Nights at Freddy's (1) (Steam ou portable).

Prérequis
---------
- Windows 10 ou 11 (64 bits).
- Five Nights at Freddy's (1) pour Windows.
- NVDA recommandé (bascule automatiquement sur Windows SAPI 5 si NVDA n'est pas lancé).
- Casque stéréo recommandé afin d'entendre clairement les signaux directionnels et l'alerte de Foxy dans l'oreille gauche.

Installation
------------
1. Lancez FNAF_Access_Windows_Installer.exe et choisissez votre langue (l'anglais est sélectionné par défaut ; 12 langues sont classées par ordre alphabétique).
2. L'installateur recherche automatiquement le jeu dans le même dossier et dans Steam. Si vous avez une copie portable ailleurs, sélectionnez le fichier .exe via l'Explorateur ou collez son chemin.
3. Si Windows bloque l'écriture dans le dossier du jeu (par exemple dans Program Files), il propose d'installer dans %LOCALAPPDATA%\FNAF_Access_Windows\ ou de réessayer en tant qu'administrateur.
4. À la fin, il peut créer un raccourci sur le Bureau, ouvre ce guide et vous demande si vous souhaitez lancer le mod.

Si vous déplacez le dossier du jeu par la suite, reliez-le à nouveau dans Options -> État du jeu -> Choisir l'exécutable du jeu manuellement (.exe).

Commandes des menus
-------------------
Clavier :
- Haut / Bas (ou W / S) : se déplacer.
- Gauche / Droite (ou A / D) : modifier une valeur.
- Entrée ou Espace : valider.
- Échap : retour.
- R : répéter l'élément actuel.
- F1 : Aide et tutoriels.

Manette (XInput) :
- Croix directionnelle ou stick gauche : se déplacer et modifier les valeurs.
- A : valider | B : retour | Y : répéter | X : couper la parole.

Commandes pendant la nuit
-------------------------
Les touches modificatrices de NVDA (Inser, Verr. Maj), Maj et Contrôle ne sont jamais bloquées. Toutes les touches de jeu peuvent être reconfigurées dans Options -> Personnaliser les touches.

Clavier par défaut :
- Flèches gauche / droite : tourner étape par étape en passant par le centre vers chaque porte. Sur le moniteur, changer de caméra.
- Flèche haut : regarder au centre. Sur le moniteur, répéter la caméra actuelle.
- Flèche bas : ouvrir ou fermer le moniteur.
- Espace : ouvrir ou fermer la porte devant laquelle vous êtes tourné.
- F (maintenir) : allume la lumière du côté que vous regardez tant que la touche est maintenue ; relâchez pour l'éteindre.
- 1 à 9, 0 et moins (rangée supérieure) : passer directement entre les caméras 1A à 7 lorsque le moniteur est ouvert.
- M : couper le son ou raccrocher l'appel téléphonique (si vous appuyez avant l'apparition du bouton en jeu, la demande est mise en attente et raccroche automatiquement).
- T : lire la transcription complète de l'appel de la nuit en cours.
- G : conseil rapide sur ce qui se passe en ce moment.
- H : heure | B : énergie et consommation | I : résumé complet.
- V : décrire le bureau ou la caméra actuelle en détail.
- N : klaxonner le nez de Freddy.
- R : répéter la dernière annonce.
- F1 : rappel rapide des touches sans mettre en pause.
- P : pause (ou Échap dans le bureau). Aide et tutoriels se trouve dans le menu de pause.
- Échap : fermer le moniteur s'il est ouvert.

Manette (XInput) :
- Croix directionnelle gauche/droite ou stick gauche : tourner étape par étape ou changer de caméra.
- A : ouvrir ou fermer la porte en face.
- X (maintenir) : lumière en face (relâcher pour éteindre).
- Y : ouvrir ou fermer le moniteur | B : fermer le moniteur ou revenir au centre.
- Croix directionnelle haut : heure | Croix directionnelle bas : énergie | Back/Affichage : résumé.
- R3 : décrire la scène | L3 : couper l'appel | Start : pause.

Bon à savoir
------------
- Le menu principal inclut un tutoriel guidé étape par étape (sans fin de partie, énergie figée) et un simulateur d'entraînement au bureau avec ses propres sons stéréo.
- Options permet de régler le moteur vocal (NVDA / SAPI), le volume des signaux sonores, la vibration, le niveau de détail, les sous-titres, la langue (12 langues, anglais par défaut), la personnalisation des touches et de consulter l'historique des morts avec des conseils.
- Toutes les traductions se trouvent dans le dossier locales\ sous forme de fichiers JSON UTF-8 (allemand, anglais, arabe, chinois simplifié, espagnol neutre, français, italien, polonais, portugais du Brésil, russe, serbe, vietnamien). Vous pouvez ajouter ou modifier des langues sans recompiler — consultez TRANSLATING.md sur GitHub.
- Vous pouvez changer la langue du mod à tout moment dans Options -> Langue ou directement depuis le menu de pause en partie. Basculer vers un autre programme (Alt+Tab) pendant une nuit met automatiquement le jeu en pause sans le figer ; revenez au jeu ou à FNAF Access pour ouvrir le menu de pause.
- Les appels téléphoniques des nuits 1 à 5 disposent de sous-titres synchronisés avec le moment où la voix commence réellement (après les sonneries). Ils se mettent en pause avec le jeu et peuvent être activés ou désactivés dans Options -> Narration ou dans le menu de pause.
- Ouvrir le moniteur annonce directement la caméra actuelle (sans préfixe "Moniteur ouvert"), et les animatroniques sont annoncés en premier (par exemple : "Freddy, Bonnie et Chica sur la scène, caméra 1A").

Liens et crédits
----------------
Adaptation Windows par Pía BlindAudioGamer :
- Telegram : https://t.me/blindaudiogamer
- PayPal : https://paypal.me/blindaudiogamer
- Mercado Pago : https://link.mercadopago.com.ar/piatecno

Merci à VG Studio pour leur travail d'accessibilité sur Android qui a inspiré ce mod :
- Chaîne WhatsApp : https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Groupe WhatsApp : https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram : https://t.me/VGStudio2
- Instagram : https://www.instagram.com/vg.studio.acces
- E-mail : vgstudio.acces@gmail.com

Five Nights at Freddy's a été créé par Scott Cawthon (Clickteam Fusion).
Si vous trouvez un bug ou avez des retours, envoyez-moi un message sur Telegram.
