# FNAF Access para Windows

[Read in English](README.md)

Adaptación accesible de **Five Nights at Freddy's (1)** para Windows, hecha por **Pía BlindAudioGamer** para jugar con lector de pantalla, teclado o joystick XInput.

Sos el guardia del turno noche en Freddy Fazbear's Pizza (de 12 AM a 6 AM), cuidando las dos puertas, las luces de los pasillos y las 11 cámaras sin quedarte sin batería.

Este repositorio no incluye archivos originales del juego. Necesitás tu propia copia de *Five Nights at Freddy's (1)* para Windows (Steam o portable).

## Requisitos

- Windows 10 u 11 (64 bits)
- *Five Nights at Freddy's (1)* para Windows
- [NVDA](https://www.nvaccess.org/) recomendado (si no está abierto, usa Windows SAPI 5 automáticamente)
- Auriculares estéreo recomendados para los avisos direccionales y la alerta de Foxy en el oído izquierdo

## Instalación

Descargá `FNAF_Access_Windows_Instalador.exe` desde la sección [Releases](https://github.com/piapenia/fnaf-access-win/releases):

1. Abrí `FNAF_Access_Windows_Instalador.exe` y elegí idioma (español o inglés).
2. El instalador busca el juego solo en la misma carpeta o en Steam. Si usás una portable en otro lado, elegí el `.exe` o pegá la ruta.
3. Si Windows no deja escribir en la carpeta del juego (por ejemplo en Archivos de programa), te ofrece instalarlo en `%LOCALAPPDATA%\FNAF_Access_Windows\` o reintentar como administrador.
4. Al terminar puede crear un acceso directo en el Escritorio, abre la guía en tu idioma y te pregunta si querés iniciar el mod.

Si después movés el juego de carpeta, lo volvés a vincular desde **Opciones → Estado del juego → Elegir ejecutable del juego manualmente (.exe)**.

## Controles

### Menús
| Acción | Teclado | Joystick (XInput) |
| --- | --- | --- |
| Moverse | `Arriba` / `Abajo` (`W` / `S`) | Cruceta / palanca izquierda arriba/abajo |
| Cambiar valor | `Izquierda` / `Derecha` (`A` / `D`) | Cruceta / palanca izquierda izq/der |
| Aceptar | `Enter` / `Espacio` | `A` |
| Volver | `Escape` | `B` |
| Repetir | `R` | `Y` |
| Callar la voz | `Control` | `X` |
| Ayuda y tutoriales | `F1` | `Back` |

### Durante la noche
No pisa las teclas de NVDA (`Insert`, `Bloq Mayús`), `Shift` ni `Control`. Todas las teclas de juego se pueden cambiar en **Opciones → Configurar teclas**.

| Acción | Teclado por defecto | Joystick (XInput) |
| --- | --- | --- |
| Girar paso a paso / cambiar cámara | `Izquierda` / `Derecha` | Cruceta / palanca izquierda izq/der |
| Mirar al centro / repetir cámara | `Arriba` | — |
| Abrir o cerrar monitor | `Abajo` | `Y` |
| Cerrar monitor / volver al centro | `Escape` | `B` |
| Abrir o cerrar la puerta que mirás | `Espacio` | `A` |
| Luz del lado que mirás (mantener) | Mantener `F` | Mantener `X` |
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
| Callar la voz | `Control` | — |

## Detalles útiles

- Incluye un **Tutorial guiado paso a paso** (sin perder ni gastar batería) y una **Práctica de oficina** con sonidos estéreo propios.
- En **Opciones** podés ajustar motor de voz (NVDA / SAPI), volumen de avisos, vibración, nivel de detalle, subtítulos, idioma (ES/EN), teclas y ver el historial de muertes con consejos.
- Las llamadas de las noches 1 a 5 tienen subtítulos sincronizados con la voz (arrancan después de los tonos), se pausan con el juego y se activan o desactivan en **Opciones → Narración** o desde pausa.
- Al abrir el monitor anuncia directo la cámara actual (sin decir *"Monitor abierto"*) y si hay animatrónicos los nombra primero (por ejemplo: *"Freddy, Bonnie y Chica en el escenario, cámara 1A"*).

## Compilar desde el código fuente

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Instalador.exe --self-test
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
