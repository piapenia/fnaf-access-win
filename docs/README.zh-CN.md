# FNAF Access for Windows

<details>
<summary>切换语言 / Change language (12)</summary>

- [Arabic — العربية](README.ar.md)
- **Chinese (Simplified) — 中文 (简体)** (当前)
- [English](../README.md)
- [French — Français](README.fr.md)
- [German — Deutsch](README.de.md)
- [Italian — Italiano](README.it.md)
- [Polish — Polski](README.pl.md)
- [Portuguese (Brazil) — Português (Brasil)](README.pt-BR.md)
- [Russian — Русский](README.ru.md)
- [Serbian — Srpski](README.sr.md)
- [Spanish — Español](../README.es.md)
- [Vietnamese — Tiếng Việt](README.vi.md)

</details>

由 **Pía BlindAudioGamer** 制作的 **Five Nights at Freddy's (1)** Windows 无障碍适配版，专为读屏软件、键盘和 XInput 手柄玩家设计。

你将在 Freddy Fazbear's Pizza 担任夜班保安（午夜 12 点至凌晨 6 点），在电量耗尽前看守左右两扇门、走廊灯光和 11 个安全监控摄像头。

本仓库不包含原版游戏文件。你需要自行准备 Windows 版 *Five Nights at Freddy's (1)*（Steam 版或绿色便携版）。

## 系统要求

- Windows 10 或 11（64 位）
- Windows 版 *Five Nights at Freddy's (1)*
- 推荐使用 [NVDA](https://www.nvaccess.org/)（未运行 NVDA 时会自动回退至 Windows SAPI 5）
- 推荐佩戴立体声耳机，以便清晰分辨方向性音效及 Foxy 的左耳警报

## 安装步骤

从 [Release v1.1](https://github.com/piapenia/fnaf-access-win/releases/tag/v1.1) 下载 `FNAF_Access_Windows_Installer.exe`（[直接下载](https://github.com/piapenia/fnaf-access-win/releases/latest/download/FNAF_Access_Windows_Installer.exe)），然后：

1. 运行 `FNAF_Access_Windows_Installer.exe` 并选择你的语言（默认选中英语；共 12 种语言按字母顺序排列）。
2. 安装程序会自动在当前文件夹或 Steam 中检测游戏。如果你的绿色便携版放在其他位置，请选择 `.exe` 文件或粘贴路径。
3. 如果系统禁止向游戏文件夹写入（例如 Program Files），安装程序会提供安装到 `%LOCALAPPDATA%\FNAF_Access_Windows\` 或以管理员身份重新运行的选项。
4. 安装完成后，可选择创建桌面快捷方式、打开所选语言的用户指南，并直接启动模组。

如果之后移动了游戏位置，可在 **选项 → 游戏状态 → 手动选择游戏可执行文件 (.exe)** 中重新关联。

## 操作控制

### 菜单
| 操作 | 键盘 | 手柄 (XInput) |
| --- | --- | --- |
| 移动选项 | `上` / `下`（`W` / `S`） | 方向键 / 左摇杆上/下 |
| 更改数值 | `左` / `右`（`A` / `D`） | 方向键 / 左摇杆左/右 |
| 确认 | `Enter` / `空格键` | `A` |
| 返回 | `Escape` | `B` |
| 重复朗读 | `R` | `Y` |
| 静音（停止朗读） | — | `X` |
| 帮助与教程 | `F1` | `Back` |

### 夜间游玩
NVDA 修饰键（`Insert`、`Caps Lock`）、`Shift` 和 `Control` 均保持原样不被拦截。所有夜间操作按键都可在 **选项 → 自定义按键** 中重新绑定。

| 操作 | 默认键盘按键 | 手柄 (XInput) |
| --- | --- | --- |
| 逐步转向 / 切换监控 | `左` / `右` | 方向键 / 左摇杆左/右 |
| 看向中央 / 重复当前监控 | `上` | — |
| 打开或关闭监控器 | `下` | `Y` |
| 关闭监控器 / 视角回中 | `Escape` | `B` |
| 开关正对着的门 | `空格键` | `A` |
| 打开正对侧灯光（按住） | 按住 `F` | 按住 `X` |
| 直接跳转监控（监控器打开时） | `1`–`9`、`0`、`-`（顶排数字键） | — |
| 静音 / 预约挂断电话 | `M` | `L3` |
| 朗读完整通话内容 | `T` | — |
| 实时战术提示 | `G` | — |
| 时间 / 电量 / 状态摘要 | `H` / `B` / `I` | 方向键上 / 下 / `Back` |
| 描述当前画面 | `V` | `R3` |
| 按响 Freddy 的鼻子 | `N` | — |
| 重复上一条播报 | `R` | — |
| 快速按键帮助 | `F1` | — |
| 暂停（内含“帮助与教程”） | `P`（或在办公室按 `Escape`） | `Start` |

## 补充说明

- 内置**分步引导教程**（不会死亡、电量冻结）以及带有专属立体声提示音的**办公室练习模拟器**。
- **选项**支持设置语音引擎（NVDA / SAPI）、提示音量、手柄震动、详细程度、通话字幕、语言（12 种语言，默认英语）、自定义按键，以及附带生存技巧的死亡记录。
- 社区翻译文件位于 `locales/*.json`（阿拉伯语、简体中文、英语、法语、德语、意大利语、波兰语、巴西葡萄牙语、俄语、塞尔维亚语、中性西班牙语、越南语）——如需新增或改进翻译，请参阅 [TRANSLATING.md](../TRANSLATING.md)。
- 你可以随时在 **选项 → 语言** 或游戏内的**暂停菜单**中切换模组语言（12 种语言按 A–Z 排列）。夜间切换到其他程序（`Alt+Tab`）会通过游戏原生暂停自动暂停进度；切回游戏或 FNAF Access 窗口即可进入暂停菜单。
- 第 1 至 5 夜的电话通话字幕会在铃声结束后同步开始，暂停时保持同步，可在 **选项 → 播报设置** 或暂停菜单中开关。
- 打开监控器后会直接播报当前监控画面（不再加“监控器已打开”前缀），并优先播报机械玩偶名称（例如：*“Freddy、Bonnie 和 Chica 在主舞台，监控 1A”*）。

## 从源码构建

```bat
build.bat
build\fnaf_access_win.exe --self-test

build_installer.bat
dist\FNAF_Access_Windows_Installer.exe --self-test
```

## 链接与鸣谢

**Pía BlindAudioGamer**（Windows 版适配）：
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

**VG Studio**（启发本模组的安卓版无障碍工作）：
- WhatsApp 频道: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp 群组: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- 电子邮箱: vgstudio.acces@gmail.com

*Five Nights at Freddy's* 由 Scott Cawthon 创作（Clickteam Fusion）。
