# FNAF Access para Windows

<details>
<summary>Mudar idioma / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](README.zh-CN.md)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- **Portuguese (Brazil) — Português (Brasil)** (atual)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

Adaptação acessível de **Five Nights at Freddy's (1)** para Windows criada por **Pía BlindAudioGamer**, pensada para jogar com leitor de telas, teclado e controle XInput.

Você trabalha no turno da noite na Freddy Fazbear's Pizza (da meia-noite às 6 da manhã), vigiando as duas portas, as luzes dos corredores e 11 câmeras de segurança sem deixar a energia acabar.

Este repositório não inclui os arquivos originais do jogo. Você precisa ter sua própria cópia de *Five Nights at Freddy's (1)* para Windows (Steam ou portátil).

## Requisitos

- Windows 10 ou 11 (64 bits)
- *Five Nights at Freddy's (1)* para Windows
- [NVDA](https://www.nvaccess.org/) recomendado (usa Windows SAPI 5 automaticamente se o NVDA não estiver aberto)
- Fones de ouvido estéreo recomendados para áudio direcional e para o alerta do Foxy no ouvido esquerdo

## Instalação

Baixe `FNAF_Access_Windows_Installer.exe` na [Release v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([download direto](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)) e siga os passos:

1. Execute `FNAF_Access_Windows_Installer.exe` e escolha seu idioma (os 12 idiomas suportados aparecem em ordem alfabética de A a Z, com inglês selecionado por padrão).
2. O instalador detecta o jogo automaticamente na mesma pasta ou pelo Steam. Para cópias portáteis em outro local, selecione o arquivo `.exe` ou cole o caminho.
3. Se a gravação na pasta do jogo for bloqueada pelo Windows (por exemplo, em Arquivos de Programas), o instalador oferece gravar em `%LOCALAPPDATA%\FNAF_Access_Windows\` ou reiniciar como Administrador.
4. Ao concluir, ele pode criar um atalho na Área de Trabalho, abre o guia no idioma escolhido e permite iniciar o mod.

Se você mover o jogo depois, reconecte-o em **Opções → Status do jogo → Escolher executável do jogo manualmente (.exe)**.

## Controles

### Menus
| Ação | Teclado | Controle (XInput) |
| --- | --- | --- |
| Mover | `Cima` / `Baixo` (`W` / `S`) | Direcional / Analógico esquerdo cima/baixo |
| Alterar valor | `Esquerda` / `Direita` (`A` / `D`) | Direcional / Analógico esquerdo esquerda/direita |
| Confirmar | `Enter` / `Espaço` | `A` |
| Voltar | `Escape` | `B` |
| Repetir | `R` | `Y` |
| Silenciar fala | — | `X` |
| Ajuda e tutoriais | `F1` | `Back` |

### Durante a Noite
As teclas modificadoras do NVDA (`Insert`, `Caps Lock`), `Shift` e `Control` não são bloqueadas. Todas as teclas de jogo podem ser redefinidas em **Opções → Personalizar teclas**.

| Ação | Teclado padrão | Controle (XInput) |
| --- | --- | --- |
| Virar passo a passo / trocar de câmera | `Esquerda` / `Direita` | Direcional / Analógico esquerdo esquerda/direita |
| Olhar para o centro / repetir câmera | `Cima` | — |
| Abrir ou fechar o monitor de câmeras | `Baixo` | `Y` |
| Fechar monitor / olhar para o centro | `Escape` | `B` |
| Abrir ou fechar a porta atual | `Espaço` | `A` |
| Luz do lado atual (manter pressionada) | Manter `F` pressionada | Manter `X` pressionada |
| Saltar entre câmeras (monitor aberto) | `1`–`9`, `0`, `-` (fileira superior) | — |
| Silenciar / agendar silenciamento da ligação | `M` | `L3` |
| Transcrição completa da ligação | `T` | — |
| Dica tática em tempo real | `G` | — |
| Hora / energia / resumo | `H` / `B` / `I` | Direcional Cima / Baixo / `Back` |
| Descrever visão atual | `V` | `R3` |
| Buzinar o nariz do Freddy | `N` | — |
| Repetir último aviso | `R` | — |
| Lembrete rápido de controles | `F1` | — |
| Pausa (inclui Ajuda e tutoriais) | `P` (ou `Escape` no escritório) | `Start` |

## Notas

- Inclui um **tutorial guiado passo a passo** (sem mortes e com bateria congelada) e um **simulador de prática de escritório** com avisos sonoros estéreo próprios.
- Em **Opções** você ajusta o mecanismo de voz (NVDA / SAPI), volume dos avisos sonoros, vibração, nível de detalhe, legendas, idioma (12 idiomas listados de A a Z, com inglês como padrão), personalização de teclas e histórico de mortes com dicas.
- As traduções da comunidade ficam em `locales/*.json` (árabe, chinês simplificado, inglês, francês, alemão, italiano, polonês, português do Brasil, russo, sérvio, espanhol neutro e vietnamita) — veja [TRANSLATING.md](../TRANSLATING.md) para adicionar ou melhorar um idioma.
- Você pode mudar o idioma do mod a qualquer momento em **Opções → Idioma** ou diretamente no **menu de pausa** durante a partida (12 idiomas de A a Z). Além disso, alternar para outro programa (`Alt+Tab`) durante uma noite pausa o jogo automaticamente usando a pausa nativa; volte ao jogo ou à janela do FNAF Access para abrir o menu de pausa.
- As legendas das ligações das noites 1 a 5 começam depois que o telefone toca, permanecem sincronizadas nas pausas e podem ser ativadas ou desativadas em **Opções → Narração** ou no menu de pausa.
- Ao abrir o monitor, a câmera atual é anunciada diretamente (sem o prefixo *"Monitor aberto"* e sem bipes de câmera ou monitor), começando pelos animatrônicos presentes (por exemplo, *"Freddy, Bonnie e Chica no palco principal, câmera 1A"*).

## Compilar a partir do código-fonte

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Links e Créditos

**Pía BlindAudioGamer** (adaptação para Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (trabalho de acessibilidade no Android que inspirou este mod):
- Canal do WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Grupo do WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- E-mail: vgstudio.acces@gmail.com

*Five Nights at Freddy's* foi criado por Scott Cawthon (Clickteam Fusion).
