# FNAF Access para Windows

<details>
<summary>Cambiar idioma / Change language (12)</summary>

- [Arabic — العربية](docs/README.ar.md)
- [Chinese (Simplified) — 中文 (简体)](docs/README.zh-CN.md)
- [English](README.md)
- [French — Français](docs/README.fr.md)
- [German — Deutsch](docs/README.de.md)
- [Italian — Italiano](docs/README.it.md)
- [Polish — Polski](docs/README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](docs/README.pt-BR.md)
- [Russian — Русский](docs/README.ru.md)
- [Serbian — Srpski](docs/README.sr.md)
- **Spanish — Español** (actual)
- [Vietnamese — Tiếng Việt](docs/README.vi.md)

</details>

Adaptación accesible de **Five Nights at Freddy's (1)** para Windows, creada por **Pía BlindAudioGamer** para jugar con lector de pantalla, teclado o control XInput.

Eres el guardia del turno nocturno en Freddy Fazbear's Pizza (de 12 AM a 6 AM), cuidando las dos puertas, las luces de los pasillos y las 11 cámaras sin quedarte sin batería.

Este repositorio no incluye archivos originales del juego. Necesitas tu propia copia de *Five Nights at Freddy's (1)* para Windows (Steam o portable).

## Requisitos

- Windows 10 u 11 (64 bits)
- *Five Nights at Freddy's (1)* para Windows
- [NVDA](https://www.nvaccess.org/) recomendado (si no está abierto, usa Windows SAPI 5 automáticamente)
- Auriculares estéreo recomendados para los avisos direccionales y la alerta de Foxy en el oído izquierdo

## Instalación

Descarga `FNAF_Access_Windows_Installer.exe` desde el [Release v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) ([descarga directa](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)):

1. Abre `FNAF_Access_Windows_Installer.exe` y elige el idioma (el inglés viene predeterminado; los 12 idiomas están ordenados alfabéticamente).
2. El instalador busca el juego automáticamente en la misma carpeta o en Steam. Si usas una versión portable en otra ubicación, elige el archivo `.exe` o pega la ruta.
3. Si Windows no permite escribir en la carpeta del juego (por ejemplo, en Archivos de programa), te ofrece instalarlo en `%LOCALAPPDATA%\FNAF_Access_Windows\` o reintentar como administrador.
4. Al terminar puede crear un acceso directo en el Escritorio, abre la guía en tu idioma y te pregunta si quieres iniciar el mod.

Si después mueves el juego de carpeta, puedes volver a vincularlo desde **Opciones → Estado del juego → Elegir ejecutable del juego manualmente (.exe)**.

## Controles

### Menús
| Acción | Teclado | Control (XInput) |
| --- | --- | --- |
| Moverse | `Arriba` / `Abajo` (`W` / `S`) | Cruceta / palanca izquierda arriba/abajo |
| Cambiar valor | `Izquierda` / `Derecha` (`A` / `D`) | Cruceta / palanca izquierda izq/der |
| Aceptar | `Enter` / `Espacio` | `A` |
| Volver | `Escape` | `B` |
| Repetir | `R` | `Y` |
| Silenciar la voz | — | `X` |
| Ayuda y tutoriales | `F1` | `Back` |

### Durante la noche
No interfiere con las teclas de NVDA (`Insert`, `Bloq Mayús`), `Shift` ni `Control`. Todas las teclas de juego se pueden cambiar en **Opciones → Configurar teclas**.

| Acción | Teclado predeterminado | Control (XInput) |
| --- | --- | --- |
| Girar paso a paso / cambiar cámara | `Izquierda` / `Derecha` | Cruceta / palanca izquierda izq/der |
| Mirar al centro / repetir cámara | `Arriba` | — |
| Abrir o cerrar monitor | `Abajo` | `Y` |
| Cerrar monitor / volver al centro | `Escape` | `B` |
| Abrir o cerrar la puerta que miras | `Espacio` | `A` |
| Luz del lado que miras (mantener) | Mantener `F` | Mantener `X` |
| Saltar entre cámaras (monitor abierto) | `1`–`9`, `0`, `-` (fila superior) | — |
| Mutear / dejar en espera llamada | `M` | `L3` |
| Leer llamada completa | `T` | — |
| Consejo rápido | `G` | — |
| Hora / batería / resumen | `H` / `B` / `I` | Cruceta arriba / abajo / `Back` |
| Describir vista actual | `V` | `R3` |
| Tocar la nariz de Freddy | `N` | — |
| Repetir último aviso | `R` | — |
| Recordatorio rápido de teclas | `F1` | — |
| Pausa (incluye Ayuda y tutoriales) | `P` (o `Escape` en la oficina) | `Start` |

## Detalles útiles

- Incluye un **Tutorial guiado paso a paso** (sin perder ni gastar batería) y una **Práctica de oficina** con sonidos estéreo propios.
- En **Opciones** puedes ajustar motor de voz (NVDA / SAPI), volumen de avisos, vibración, nivel de detalle, subtítulos, idioma (12 idiomas, inglés predeterminado), teclas y ver el historial de muertes con consejos.
- Las traducciones de la comunidad están en `locales/*.json` (alemán, árabe, chino simplificado, español neutro, francés, inglés, italiano, polaco, portugués de Brasil, ruso, serbio y vietnamita). Consulta [TRANSLATING.md](TRANSLATING.md) para agregar o mejorar un idioma.
- Puedes cambiar el idioma del mod en cualquier momento desde **Opciones → Idioma** o directamente desde el **menú de pausa** en plena partida (12 idiomas ordenados de la A a la Z). Además, cambiar a otro programa (`Alt+Tab`) durante una noche la pausa automáticamente mediante la pausa nativa del juego; vuelve al juego o a la ventana de FNAF Access para abrir el menú de pausa.
- Las llamadas de las noches 1 a 5 tienen subtítulos sincronizados con la voz (comienzan después de los tonos), se pausan con el juego y se activan o desactivan en **Opciones → Narración** o desde pausa.
- Al abrir el monitor anuncia directamente la cámara actual (sin decir *"Monitor abierto"*) y si hay animatrónicos los nombra primero (por ejemplo: *"Freddy, Bonnie y Chica en el escenario, cámara 1A"*).

## Compilar desde el código fuente

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## Enlaces y créditos

**Pía BlindAudioGamer** (adaptación para Windows):
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio** (trabajo de accesibilidad en Android que inspiró este mod):
- Canal de WhatsApp: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- Grupo de WhatsApp: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- Correo: vgstudio.acces@gmail.com

*Five Nights at Freddy's* es de Scott Cawthon (Clickteam Fusion).
