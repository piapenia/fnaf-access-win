# FNAF Access pour Windows

<details>
<summary>Changer de langue / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- **French — Français** (actuel)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Adaptation accessible de **Five Nights at Freddy's (1)** pour Windows réalisée par **Pía BlindAudioGamer**, conçue pour jouer avec un lecteur d'écran, au clavier et avec une manette XInput.

Vous travaillez de nuit chez Freddy Fazbear's Pizza (de minuit à 6 heures du matin), en surveillant les deux portes, les lumières des couloirs et 11 caméras de sécurité sans épuiser votre énergie.

Ce dépôt n'inclut pas les fichiers originaux du jeu. Vous devez disposer de votre propre copie Windows de *Five Nights at Freddy's (1)* (Steam ou portable).

## Prérequis

- Windows 10 ou 11 (64 bits)
- *Five Nights at Freddy's (1)* pour Windows
- [NVDA](https://www.nvaccess.org/) recommandé (bascule automatiquement sur Windows SAPI 5 si NVDA n'est pas lancé)
- Casque stéréo recommandé pour l'audio directionnel et l'alerte de Foxy dans l'oreille gauche

## Installation

Téléchargez `FNAF_Access_Windows_Installer.exe` depuis la [version v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([téléchargement direct](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)), puis :

1. Lancez `FNAF_Access_Windows_Installer.exe` et choisissez votre langue (l'anglais est sélectionné par défaut ; les 12 langues sont classées par ordre alphabétique).
2. L'installateur détecte automatiquement le jeu dans le même dossier ou via Steam. Pour une copie portable située ailleurs, sélectionnez le fichier `.exe` ou collez son chemin.
3. Si l'écriture dans le dossier du jeu est bloquée (par exemple dans Program Files), il propose d'installer dans `%LOCALAPPDATA%\FNAF_Access_Windows\` ou de relancer en tant qu'administrateur.
4. À la fin, il peut créer un raccourci sur le Bureau, ouvre le guide dans la langue choisie et vous propose de lancer le mod.

Si vous déplacez le jeu par la suite, reliez-le à nouveau depuis **Options → État du jeu → Choisir l'exécutable du jeu manuellement (.exe)**.

## Commandes

### Menus
| Action | Clavier | Manette (XInput) |
| --- | --- | --- |
| Se déplacer | `Haut` / `Bas` (`W` / `S`) | Croix directionnelle / Stick gauche haut/bas |
| Modifier une valeur | `Gauche` / `Droite` (`A` / `D`) | Croix directionnelle / Stick gauche gauche/droite |
| Valider | `Entrée` / `Espace` | `A` |
| Retour | `Échap` | `B` |
| Répéter | `R` | `Y` |
| Couper la parole | — | `X` |
| Aide et tutoriels | `F1` | `Back` |

### Pendant la nuit
Les touches modificatrices de NVDA (`Inser`, `Verr. Maj`), `Maj` et `Contrôle` ne sont pas modifiées. Chaque touche de jeu peut être reconfigurée dans **Options → Personnaliser les touches**.

| Action | Clavier par défaut | Manette (XInput) |
| --- | --- | --- |
| Tourner étape par étape / changer de caméra | `Gauche` / `Droite` | Croix directionnelle / Stick gauche gauche/droite |
| Regarder au centre / répéter la caméra | `Haut` | — |
| Ouvrir ou fermer le moniteur des caméras | `Bas` | `Y` |
| Fermer le moniteur / regarder au centre | `Échap` | `B` |
| Ouvrir ou fermer la porte en face | `Espace` | `A` |
| Lumière en face (maintenir) | Maintenir `F` | Maintenir `X` |
| Accès direct aux caméras (moniteur ouvert) | `1`–`9`, `0`, `-` (rangée supérieure) | — |
| Couper / mettre en file la coupure d'appel | `M` | `L3` |
| Transcription complète de l'appel | `T` | — |
| Conseil tactique en temps réel | `G` | — |
| Heure / énergie / résumé | `H` / `B` / `I` | Croix directionnelle Haut / Bas / `Back` |
| Décrire la vue actuelle | `V` | `R3` |
| Klaxonner le nez de Freddy | `N` | — |
| Répéter la dernière annonce | `R` | — |
| Aide rapide des commandes | `F1` | — |
| Pause (inclut Aide et tutoriels) | `P` (ou `Échap` dans le bureau) | `Start` |

## Notes

- Inclut un **tutoriel guidé étape par étape** (sans mort, batterie figée) et un **simulateur d'entraînement au bureau** avec des signaux sonores stéréo dédiés.
- **Options** permet de régler le moteur vocal (NVDA / SAPI), le volume des signaux sonores, la vibration, le niveau de détail, les sous-titres, la langue (12 langues, anglais par défaut), la personnalisation des touches et l'historique des morts avec des conseils.
- Les traductions communautaires se trouvent dans `locales/*.json` (allemand, anglais, arabe, chinois simplifié, espagnol neutre, français, italien, polonais, portugais du Brésil, russe, serbe, vietnamien) — consultez [TRANSLATING.md](../TRANSLATING.md) pour ajouter ou améliorer une langue.
- Vous pouvez changer la langue du mod à tout moment depuis **Options → Langue** ou directement dans le **menu de pause** en cours de partie (12 langues triées de A à Z). De plus, basculer vers un autre programme (`Alt+Tab`) pendant une nuit met automatiquement le jeu en pause via sa pause native ; revenez au jeu ou à la fenêtre de FNAF Access pour accéder au menu de pause.
- Les sous-titres des appels des nuits 1 à 5 démarrent après la sonnerie du téléphone, restent synchronisés pendant les pauses et peuvent être activés ou désactivés dans **Options → Narration** ou depuis le menu de pause.
- Ouvrir le moniteur annonce directement la caméra actuelle (sans préfixe *« Moniteur ouvert »*) et nomme d'abord les animatroniques présents (par exemple : *« Freddy, Bonnie et Chica sur la scène, caméra 1A »*).

## Compiler depuis les sources

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Liens et crédits

**Pía BlindAudioGamer** (adaptation Windows) :
- Telegram : https://t.me/blindaudiogamer
- PayPal : https://paypal.me/blindaudiogamer
- Mercado Pago : https://link.mercadopago.com.ar/piatecno

**VG Studio** (travail d'accessibilité sur Android qui a inspiré ce mod) :
- Chaîne WhatsApp : https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Groupe WhatsApp : https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram : https://t.me/VGStudio2
- Instagram : https://www.instagram.com/vg.studio.acces
- E-mail : vgstudio.acces@gmail.com

*Five Nights at Freddy's* a été créé par Scott Cawthon (Clickteam Fusion).
