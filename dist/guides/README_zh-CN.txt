FNAF Access Windows 版
======================

由 Pía BlindAudioGamer 制作的 Five Nights at Freddy's (1) Windows 无障碍适配版，让你可以通过读屏软件、键盘或手柄畅玩。

你将在 Freddy Fazbear's Pizza 扮演夜班保安。从午夜 12 点活到凌晨 6 点，看守左右两扇门、走廊灯光和 11 个安全监控摄像头，同时不要耗光电量。

本安装包不包含原版游戏文件；你需要自行准备 Windows 版 Five Nights at Freddy's (1)（Steam 版或绿色便携版）。

系统要求
--------
- 64 位 Windows 10 或 11。
- Windows 版 Five Nights at Freddy's (1)。
- 推荐使用 NVDA（如果未运行 NVDA，会自动回退至 Windows SAPI 5）。
- 推荐佩戴立体声耳机，以便清晰听到方向性提示音和 Foxy 的左耳警报。

安装步骤
--------
1. 运行 FNAF_Access_Windows_Installer.exe 并选择你的语言（默认英语；共 12 种语言按字母顺序排列）。
2. 安装程序会自动在当前文件夹和 Steam 中查找游戏。如果你的绿色便携版存放在其他位置，可通过资源管理器选择 .exe 文件或粘贴其路径。
3. 如果 Windows 阻止向游戏文件夹写入（例如 Program Files），安装程序会提供安装到 %LOCALAPPDATA%\FNAF_Access_Windows\ 或以管理员身份重试的选项。
4. 安装完成后，它可以创建桌面快捷方式、打开本用户指南，并询问是否立即启动模组。

如果之后移动了游戏文件夹，请在 选项 -> 游戏状态 -> 手动选择游戏可执行文件 (.exe) 中重新关联。

菜单控制
--------
键盘：
- 上 / 下（或 W / S）：移动选项。
- 左 / 右（或 A / D）：更改数值。
- Enter 或 空格键：确认。
- Escape：返回。
- R：重复当前项。
- F1：帮助与教程。

手柄 (XInput)：
- 方向键或左摇杆：移动选项和更改数值。
- A：确认 | B：返回 | Y：重复 | X：静音。

夜间控制
--------
NVDA 修饰键（Insert、Caps Lock）、Shift 和 Control 永远不会被拦截。所有夜间操作按键都可以在 选项 -> 自定义按键 中重新绑定。

默认键盘按键：
- 左 / 右方向键：经由中央逐步转向左右两扇门。在监控器界面中用于切换监控。
- 上方向键：看向中央。在监控器界面中用于重复播报当前监控。
- 下方向键：打开或关闭监控器。
- 空格键：打开或关闭你正对着的门。
- F（按住）：按住时打开正对侧的灯光；松开即关。
- 1 到 9、0 和减号键（顶排数字键）：打开监控器时，在监控 1A 到 7 之间直接跳转。
- M：静音或挂断电话（如果在游戏内按钮出现前按下，会自动预约并在按钮出现时立即挂断）。
- T：朗读当前夜晚的完整电话记录。
- G：针对当前局势提供快速战术提示。
- H：时间 | B：电量和耗电 | I：完整状态摘要。
- V：详细描述当前办公室视角或监控画面。
- N：按响 Freddy 的鼻子。
- R：重复上一条播报。
- F1：不暂停快速朗读按键帮助。
- P：暂停（或在办公室按 Escape）。暂停菜单内也包含“帮助与教程”。
- Escape：如果监控器开着，则关闭监控器。

手柄 (XInput)：
- 方向键左/右或左摇杆：逐步转向或切换监控。
- A：开关正对着的门。
- X（按住）：打开正对侧灯光（松开即关）。
- Y：打开或关闭监控器 | B：关闭监控器或视角回中。
- 方向键上：时间 | 方向键下：电量 | Back/View：状态摘要。
- R3：描述当前画面 | L3：静音电话 | Start：暂停。

实用提示
--------
- 主菜单包含分步引导教程（不会游戏结束、电量冻结）以及带有专属立体声音效的办公室练习模拟器。
- 在“选项”中可以调整旁白语音引擎（NVDA / SAPI）、提示音量、手柄震动、详细程度、通话字幕、语言（12 种语言，默认英语）、自定义按键，以及查看附带生存技巧的死亡记录。
- 所有翻译文件都以 UTF-8 JSON 格式保存在 locales\ 文件夹中（阿拉伯语、简体中文、英语、法语、德语、意大利语、波兰语、巴西葡萄牙语、俄语、塞尔维亚语、中性西班牙语、越南语）。无需重新编译即可添加或编辑语言——请参阅 GitHub 上的 TRANSLATING.md。
- 你可以随时在 选项 -> 语言 或游戏内的暂停菜单中切换模组语言。夜间切换到其他程序（Alt+Tab）会自动暂停游戏且不会卡死；切回游戏或 FNAF Access 即可打开暂停菜单。
- 第 1 至 5 夜的电话通话带有字幕，并在语音真正开始时（铃声之后）同步显示。字幕会随游戏暂停，可在 选项 -> 播报设置 或暂停菜单中开关。
- 打开监控器后会直接播报当前监控画面（没有“监控器已打开”前缀），并优先播报机械玩偶名称（例如：“Freddy、Bonnie 和 Chica 在主舞台，监控 1A”）。

链接与鸣谢
----------
Windows 版由 Pía BlindAudioGamer 适配：
- Telegram: https://t.me/blindaudiogamer
- PayPal: https://paypal.me/blindaudiogamer
- Mercado Pago: https://link.mercadopago.com.ar/piatecno

感谢 VG Studio 为本作安卓版所做的无障碍工作，启发了本模组的诞生：
- WhatsApp 频道: https://whatsapp.com/channel/0029VbE4w17Bvvsmlt10dI3c
- WhatsApp 群组: https://chat.whatsapp.com/EfnAsPN6GZ3AAXkZi44svJ
- Telegram: https://t.me/VGStudio2
- Instagram: https://www.instagram.com/vg.studio.acces
- 电子邮箱: vgstudio.acces@gmail.com

Five Nights at Freddy's 由 Scott Cawthon 创作（Clickteam Fusion）。
如果你发现问题或有任何建议，欢迎在 Telegram 联系我。
