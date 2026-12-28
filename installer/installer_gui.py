"""Accessible wxPython GUI installer for FNAF Access Windows."""

from __future__ import annotations

import ctypes
import errno
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import winreg
import winsound

import wx

PAYLOAD_FILES = (
    "fnaf_access_win.exe",
    "nvdaControllerClient64.dll",
    "tolk.dll",
    "LEEME.txt",
    "README_EN.txt",
)

IGNORED_EXES = {
    "fnaf_access_win.exe",
    "fnaf_access_windows_installer.exe",
    "fnaf_access_windows_instalador.exe",
    "unins000.exe",
}

DEFAULT_LANG = "en"

FALLBACK_EN: dict[str, str] = {
    "title": "FNAF Access Windows Installer",
    "header": "FNAF Access for Windows",
    "subtitle": "Adapted by Pía BlindAudioGamer (inspired by VG Studio on Android).",
    "lang_label": "Language:",
    "path_label": "Five Nights at Freddy's executable or folder:",
    "browse": "Browse...",
    "browse_title": "Select Five Nights at Freddy's executable (.exe)",
    "browse_filter": "Executables (*.exe)|*.exe|All files (*.*)|*.*",
    "status_detected": "Game detected automatically. No original game files are modified.",
    "status_manual": "Game not detected automatically. Choose the .exe file or paste the path.",
    "status_selected": "Location selected. No original game files are modified.",
    "opt_shortcut": "Create Desktop shortcut",
    "opt_readme": "Open user guide (README_EN.txt)",
    "opt_launch": "Launch FNAF Access Windows when finished",
    "install": "Install",
    "cancel": "Cancel",
    "err_title": "Installation error",
    "err_invalid_path": "The path does not exist or is not a valid folder or .exe file.",
    "warn_no_unique_exe_title": "No unique executable",
    "warn_no_unique_exe": (
        "No unique game executable was found in that folder.\n"
        "Do you still want to install the files in that folder?"
    ),
    "err_install_fmt": "Installation could not be completed:\n{err}",
    "err_missing_payload": "Missing embedded installer file: {name}",
    "err_appdata": "Could not determine the LOCALAPPDATA folder.",
    "err_relaunch_admin": "Could not launch the installer as Administrator.",
    "access_title": "Insufficient permissions",
    "access_msg": (
        "Windows did not allow writing to that folder without administrator permissions.\n"
        "Choose how you want to continue:"
    ),
    "access_appdata": "Install to AppData (no admin)",
    "access_admin": "Retry as Administrator",
    "done_title": "Installation completed",
    "done_msg": "FNAF Access Windows was installed successfully to:\n{dir}",
    "shortcut_desc": "FNAF Access Windows - Pía BlindAudioGamer",
    "readme_file": "README_EN.txt",
}


def print_safe(text: str) -> None:
    if sys.stdout is not None:
        sys.stdout.write(text + "\n")
        sys.stdout.flush()


def get_self_exe_path() -> str:
    if getattr(sys, "frozen", False):
        return os.path.abspath(sys.executable)
    return os.path.abspath(__file__)


def resolve_payload_sources() -> dict[str, str]:
    if getattr(sys, "frozen", False):
        base = os.path.join(getattr(sys, "_MEIPASS", os.path.dirname(get_self_exe_path())), "payload")
        return {name: os.path.join(base, name) for name in PAYLOAD_FILES}
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return {
        "fnaf_access_win.exe": os.path.join(repo_root, "build", "fnaf_access_win.exe"),
        "nvdaControllerClient64.dll": os.path.join(repo_root, "build", "nvdaControllerClient64.dll"),
        "tolk.dll": os.path.join(repo_root, "build", "tolk.dll"),
        "LEEME.txt": os.path.join(repo_root, "dist", "LEEME.txt"),
        "README_EN.txt": os.path.join(repo_root, "dist", "README_EN.txt"),
    }


def resolve_locales_dir() -> str:
    if getattr(sys, "frozen", False):
        return os.path.join(
            getattr(sys, "_MEIPASS", os.path.dirname(get_self_exe_path())),
            "payload",
            "locales",
        )
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return os.path.join(repo_root, "locales")


def resolve_guides_dir() -> str:
    if getattr(sys, "frozen", False):
        return os.path.join(
            getattr(sys, "_MEIPASS", os.path.dirname(get_self_exe_path())),
            "payload",
            "guides",
        )
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    return os.path.join(repo_root, "dist", "guides")


def load_locales() -> tuple[list[dict[str, str]], dict[str, dict[str, str]]]:
    """Load all locale JSON files, sorted alphabetically (A-Z) by meta.name."""
    loc_dir = resolve_locales_dir()
    meta_list: list[dict[str, str]] = []
    strings_map: dict[str, dict[str, str]] = {}

    if os.path.isdir(loc_dir):
        for fname in sorted(os.listdir(loc_dir)):
            if not fname.lower().endswith(".json"):
                continue
            fpath = os.path.join(loc_dir, fname)
            if not os.path.isfile(fpath):
                continue
            try:
                with open(fpath, "r", encoding="utf-8") as f:
                    raw = json.load(f)
            except (OSError, json.JSONDecodeError):
                continue
            if not isinstance(raw, dict):
                continue
            meta = raw.get("meta", {})
            raw_strings = raw.get("strings", {})
            if not isinstance(meta, dict) or not isinstance(raw_strings, dict):
                continue
            code = str(meta.get("code") or os.path.splitext(fname)[0]).strip()
            if not code:
                continue
            name = str(meta.get("name") or code).strip()
            native_name = str(meta.get("native_name") or name).strip()
            readme_file = str(meta.get("readme_file") or "README_EN.txt").strip()
            display_label = name if name == native_name else f"{name} - {native_name}"

            inst_strings: dict[str, str] = {}
            for k, v in raw_strings.items():
                if isinstance(k, str) and k.startswith("installer.") and isinstance(v, str):
                    inst_strings[k[len("installer."):]] = v
            inst_strings["readme_file"] = readme_file
            strings_map[code] = inst_strings
            meta_list.append({
                "code": code,
                "name": name,
                "native_name": native_name,
                "display_label": display_label,
                "readme_file": readme_file,
            })

    meta_list.sort(key=lambda m: (m["name"].lower(), m["code"].lower()))

    if not meta_list:
        meta_list.append({
            "code": DEFAULT_LANG,
            "name": "English",
            "native_name": "English",
            "display_label": "English",
            "readme_file": "README_EN.txt",
        })
        strings_map[DEFAULT_LANG] = dict(FALLBACK_EN)

    return meta_list, strings_map


LOCALES_META, LOCALE_STRINGS = load_locales()


def get_installer_strings(lang_code: str) -> dict[str, str]:
    base = dict(FALLBACK_EN)
    en_json = LOCALE_STRINGS.get(DEFAULT_LANG)
    if en_json:
        base.update(en_json)
    selected = LOCALE_STRINGS.get(lang_code)
    if selected and lang_code != DEFAULT_LANG:
        base.update(selected)
    return base


def trim_path(raw: str) -> str:
    s = raw.strip()
    while len(s) >= 2 and ((s[0] == '"' and s[-1] == '"') or (s[0] == "'" and s[-1] == "'")):
        s = s[1:-1].strip()
    while len(s) > 3 and s[-1] in ("\\", "/"):
        s = s[:-1]
    return s


def is_ignored_exe(name: str) -> bool:
    low = name.lower()
    if low in IGNORED_EXES:
        return True
    self_name = os.path.basename(get_self_exe_path()).lower()
    if self_name and low == self_name:
        return True
    return False


def resolve_user_input_path(raw_path: str) -> tuple[str, str]:
    p = trim_path(raw_path)
    if not p or not os.path.exists(p):
        return "", ""

    if os.path.isfile(p):
        fname = os.path.basename(p)
        if not fname.lower().endswith(".exe") or is_ignored_exe(fname):
            return "", ""
        return os.path.dirname(p), p

    if not os.path.isdir(p):
        return "", ""

    preferred = os.path.join(p, "FiveNightsatFreddys.exe")
    if os.path.isfile(preferred):
        return p, preferred

    candidates: list[str] = []
    try:
        for entry in os.scandir(p):
            if entry.is_file() and entry.name.lower().endswith(".exe") and not is_ignored_exe(entry.name):
                candidates.append(entry.path)
    except OSError:
        return p, ""

    if len(candidates) == 1:
        return p, candidates[0]
    return p, ""


def detect_game_exe_auto() -> str:
    # 1. Check same directory as installer (portable or extracted next to the game).
    self_dir = os.path.dirname(get_self_exe_path())
    if self_dir:
        local = os.path.join(self_dir, "FiveNightsatFreddys.exe")
        if os.path.isfile(local):
            return local

    def check_lib(lib_root: str) -> str:
        root = lib_root.replace("/", "\\").rstrip("\\")
        if not root:
            return ""
        cand = os.path.join(root, "steamapps", "common", "Five Nights at Freddy's", "FiveNightsatFreddys.exe")
        return cand if os.path.isfile(cand) else ""

    # 2. Query Steam registry path and libraryfolders.vdf across all drives.
    try:
        with winreg.OpenKey(winreg.HKEY_CURRENT_USER, r"Software\Valve\Steam") as key:
            steam_path, _ = winreg.QueryValueEx(key, "SteamPath")
            if isinstance(steam_path, str) and steam_path:
                direct = check_lib(steam_path)
                if direct:
                    return direct
                vdf_path = os.path.join(steam_path.replace("/", "\\"), "steamapps", "libraryfolders.vdf")
                if os.path.isfile(vdf_path):
                    with open(vdf_path, "r", encoding="utf-8", errors="ignore") as f:
                        content = f.read()
                    for match in re.finditer(r'"path"\s*"([^"]+)"', content):
                        lib = match.group(1).replace("\\\\", "\\")
                        found = check_lib(lib)
                        if found:
                            return found
    except OSError:
        pass

    # 3. Fallback to standard C: paths.
    for cand in (
        r"C:\Program Files (x86)\Steam\steamapps\common\Five Nights at Freddy's\FiveNightsatFreddys.exe",
        r"C:\Program Files\Steam\steamapps\common\Five Nights at Freddy's\FiveNightsatFreddys.exe",
    ):
        if os.path.isfile(cand):
            return cand
    return ""


def update_ini_file(ini_path: str, game_exe: str, lang_code: str) -> None:
    if not game_exe and not lang_code:
        return

    existing = ""
    if os.path.isfile(ini_path):
        try:
            with open(ini_path, "r", encoding="utf-8", errors="replace") as f:
                existing = f.read()
        except OSError:
            existing = ""

    if not existing.strip():
        lines = ["[fnaf_access_win]"]
        if lang_code:
            lines.append(f"lang={lang_code}")
        if game_exe:
            lines.append(f"steam_exe_path={game_exe}")
        out = "\r\n".join(lines) + "\r\n"
    else:
        out_lines: list[str] = []
        has_section = False
        replaced_lang = False
        replaced_path = False
        for raw_line in existing.splitlines():
            trimmed = raw_line.strip()
            if trimmed == "[fnaf_access_win]":
                has_section = True
            if game_exe and trimmed.startswith("steam_exe_path="):
                out_lines.append(f"steam_exe_path={game_exe}")
                replaced_path = True
            elif lang_code and trimmed.startswith("lang="):
                out_lines.append(f"lang={lang_code}")
                replaced_lang = True
            else:
                out_lines.append(raw_line)
        if not has_section:
            out_lines.insert(0, "[fnaf_access_win]")
        if lang_code and not replaced_lang:
            out_lines.append(f"lang={lang_code}")
        if game_exe and not replaced_path:
            out_lines.append(f"steam_exe_path={game_exe}")
        out = "\r\n".join(out_lines) + "\r\n"

    with open(ini_path, "wb") as f:
        f.write(out.encode("utf-8"))


def _is_access_denied(exc: BaseException) -> bool:
    if isinstance(exc, PermissionError):
        return True
    if isinstance(exc, OSError):
        return getattr(exc, "winerror", None) == 5 or exc.errno == errno.EACCES
    return False


def extract_payload_to_dir(
    install_dir: str,
    game_exe: str,
    lang_code: str,
    ui_lang: str = DEFAULT_LANG,
) -> tuple[bool, str, bool]:
    tr = get_installer_strings(ui_lang)
    sources = resolve_payload_sources()

    try:
        os.makedirs(install_dir, exist_ok=True)
    except OSError as exc:
        return False, str(exc), _is_access_denied(exc)

    for fname in PAYLOAD_FILES:
        src = sources.get(fname, "")
        if not src or not os.path.isfile(src):
            return False, tr["err_missing_payload"].format(name=fname), False
        dst = os.path.join(install_dir, fname)
        try:
            shutil.copyfile(src, dst)
        except OSError as exc:
            return False, str(exc), _is_access_denied(exc)

    # Copy all locale JSON files into <install_dir>\locales\
    src_locales = resolve_locales_dir()
    if os.path.isdir(src_locales):
        dst_locales = os.path.join(install_dir, "locales")
        try:
            os.makedirs(dst_locales, exist_ok=True)
            for fname in os.listdir(src_locales):
                if fname.lower().endswith(".json"):
                    src_f = os.path.join(src_locales, fname)
                    if os.path.isfile(src_f):
                        shutil.copyfile(src_f, os.path.join(dst_locales, fname))
        except OSError as exc:
            return False, str(exc), _is_access_denied(exc)

    # Copy all translated plain-text guides into <install_dir>\guides\
    src_guides = resolve_guides_dir()
    if os.path.isdir(src_guides):
        dst_guides = os.path.join(install_dir, "guides")
        try:
            os.makedirs(dst_guides, exist_ok=True)
            for fname in os.listdir(src_guides):
                if fname.lower().endswith(".txt"):
                    src_g = os.path.join(src_guides, fname)
                    if os.path.isfile(src_g):
                        shutil.copyfile(src_g, os.path.join(dst_guides, fname))
        except OSError as exc:
            return False, str(exc), _is_access_denied(exc)

    if game_exe or lang_code:
        try:
            update_ini_file(os.path.join(install_dir, "fnaf_access_win.ini"), game_exe, lang_code)
        except OSError as exc:
            return False, str(exc), _is_access_denied(exc)

    return True, "", False


def get_local_appdata_install_dir() -> str:
    base = os.environ.get("LOCALAPPDATA", "")
    if not base:
        buf = ctypes.create_unicode_buffer(260)
        if ctypes.windll.shell32.SHGetFolderPathW(None, 0x001C, None, 0, buf) == 0:
            base = buf.value
    return os.path.join(base, "FNAF_Access_Windows") if base else ""


def get_desktop_dir() -> str:
    buf = ctypes.create_unicode_buffer(260)
    if ctypes.windll.shell32.SHGetFolderPathW(None, 0x0010, None, 0, buf) == 0:
        return buf.value
    return ""


def create_desktop_shortcut(target_exe: str, work_dir: str, description: str) -> bool:
    desktop = get_desktop_dir()
    if not desktop:
        return False
    lnk_path = os.path.join(desktop, "FNAF Access Windows.lnk")
    ps_script = (
        "$s = (New-Object -ComObject WScript.Shell).CreateShortcut($env:FNAF_LNK); "
        "$s.TargetPath = $env:FNAF_TARGET; "
        "$s.WorkingDirectory = $env:FNAF_WORKDIR; "
        "$s.Description = $env:FNAF_DESC; "
        "$s.Save()"
    )
    env = os.environ.copy()
    env["FNAF_LNK"] = lnk_path
    env["FNAF_TARGET"] = target_exe
    env["FNAF_WORKDIR"] = work_dir
    env["FNAF_DESC"] = description
    flags = getattr(subprocess, "CREATE_NO_WINDOW", 0)
    try:
        res = subprocess.run(
            ["powershell.exe", "-NoProfile", "-NonInteractive", "-WindowStyle", "Hidden", "-Command", ps_script],
            env=env,
            capture_output=True,
            timeout=15,
            creationflags=flags,
            check=False,
        )
        return res.returncode == 0 and os.path.isfile(lnk_path)
    except (OSError, subprocess.SubprocessError):
        return False


def relaunch_as_admin() -> bool:
    exe = get_self_exe_path()
    if getattr(sys, "frozen", False):
        res = ctypes.windll.shell32.ShellExecuteW(None, "runas", exe, None, None, 1)
    else:
        res = ctypes.windll.shell32.ShellExecuteW(None, "runas", sys.executable, f'"{exe}"', None, 1)
    return int(res) > 32


class AccessDeniedDialog(wx.Dialog):
    """Compact accessible dialog shown when writing requires admin permissions."""

    CHOICE_CANCEL = 0
    CHOICE_APPDATA = 1
    CHOICE_ADMIN = 2

    def __init__(self, parent: wx.Window, tr: dict[str, str]):
        super().__init__(
            parent,
            title=tr["access_title"],
            style=wx.DEFAULT_DIALOG_STYLE,
        )
        self.choice = self.CHOICE_CANCEL

        panel = wx.Panel(self)
        sizer = wx.BoxSizer(wx.VERTICAL)

        msg = wx.StaticText(panel, label=tr["access_msg"])
        msg.Wrap(420)
        sizer.Add(msg, 0, wx.ALL, 12)

        btn_appdata = wx.Button(panel, label=tr["access_appdata"])
        btn_appdata.SetDefault()
        btn_appdata.Bind(wx.EVT_BUTTON, lambda _: self._finish(self.CHOICE_APPDATA))
        sizer.Add(btn_appdata, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 8)

        btn_admin = wx.Button(panel, label=tr["access_admin"])
        btn_admin.Bind(wx.EVT_BUTTON, lambda _: self._finish(self.CHOICE_ADMIN))
        sizer.Add(btn_admin, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.BOTTOM, 8)

        btn_cancel = wx.Button(panel, id=wx.ID_CANCEL, label=tr["cancel"])
        btn_cancel.Bind(wx.EVT_BUTTON, lambda _: self._finish(self.CHOICE_CANCEL))
        sizer.Add(btn_cancel, 0, wx.ALIGN_RIGHT | wx.LEFT | wx.RIGHT | wx.BOTTOM, 12)

        panel.SetSizer(sizer)
        outer = wx.BoxSizer(wx.VERTICAL)
        outer.Add(panel, 1, wx.EXPAND)
        self.SetSizerAndFit(outer)
        self.CentreOnParent()
        btn_appdata.SetFocus()

    def _finish(self, choice: int) -> None:
        self.choice = choice
        self.EndModal(wx.ID_OK if choice != self.CHOICE_CANCEL else wx.ID_CANCEL)


class InstallerFrame(wx.Frame):
    """Small, simple, screen-reader-friendly wxPython installer window."""

    def __init__(self, initial_lang: str = DEFAULT_LANG, auto_detect: bool = True):
        codes = [m["code"] for m in LOCALES_META]
        if initial_lang in codes:
            self.lang = initial_lang
        elif DEFAULT_LANG in codes:
            self.lang = DEFAULT_LANG
        else:
            self.lang = codes[0]

        style = wx.DEFAULT_FRAME_STYLE & ~(wx.RESIZE_BORDER | wx.MAXIMIZE_BOX)
        super().__init__(None, title=get_installer_strings(self.lang)["title"], style=style)

        self.detected_exe = detect_game_exe_auto() if auto_detect else ""
        self.status_key = "status_detected" if self.detected_exe else "status_manual"

        self.panel = wx.Panel(self)
        main = wx.BoxSizer(wx.VERTICAL)

        self.header_lbl = wx.StaticText(self.panel, label="")
        font = self.header_lbl.GetFont()
        font.PointSize += 3
        font = font.Bold()
        self.header_lbl.SetFont(font)
        main.Add(self.header_lbl, 0, wx.LEFT | wx.RIGHT | wx.TOP, 16)

        self.subtitle_lbl = wx.StaticText(self.panel, label="")
        main.Add(self.subtitle_lbl, 0, wx.LEFT | wx.RIGHT | wx.TOP, 6)

        # Alphabetically sorted language selector
        lang_row = wx.BoxSizer(wx.HORIZONTAL)
        self.lang_lbl = wx.StaticText(self.panel, label="")
        lang_row.Add(self.lang_lbl, 0, wx.ALIGN_CENTER_VERTICAL | wx.RIGHT, 8)
        labels = [m["display_label"] for m in LOCALES_META]
        self.lang_choice = wx.Choice(self.panel, choices=labels)
        self.lang_choice.SetSelection(codes.index(self.lang))
        self.lang_choice.Bind(wx.EVT_CHOICE, self.on_lang_change)
        lang_row.Add(self.lang_choice, 0, wx.ALIGN_CENTER_VERTICAL)
        main.Add(lang_row, 0, wx.LEFT | wx.RIGHT | wx.TOP, 14)

        # Path selector
        self.path_lbl = wx.StaticText(self.panel, label="")
        main.Add(self.path_lbl, 0, wx.LEFT | wx.RIGHT | wx.TOP, 14)

        path_row = wx.BoxSizer(wx.HORIZONTAL)
        self.path_ctrl = wx.TextCtrl(self.panel, value=self.detected_exe, size=(380, -1))
        self.path_ctrl.Bind(wx.EVT_TEXT, self.on_path_text)
        path_row.Add(self.path_ctrl, 1, wx.ALIGN_CENTER_VERTICAL | wx.RIGHT, 8)
        self.browse_btn = wx.Button(self.panel, label="")
        self.browse_btn.Bind(wx.EVT_BUTTON, self.on_browse)
        path_row.Add(self.browse_btn, 0, wx.ALIGN_CENTER_VERTICAL)
        main.Add(path_row, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.TOP, 6)

        # Status text
        self.status_lbl = wx.StaticText(self.panel, label="")
        main.Add(self.status_lbl, 0, wx.EXPAND | wx.LEFT | wx.RIGHT | wx.TOP, 8)

        # Options checkboxes
        self.chk_shortcut = wx.CheckBox(self.panel, label="")
        self.chk_shortcut.SetValue(True)
        main.Add(self.chk_shortcut, 0, wx.LEFT | wx.RIGHT | wx.TOP, 12)

        self.chk_readme = wx.CheckBox(self.panel, label="")
        self.chk_readme.SetValue(True)
        main.Add(self.chk_readme, 0, wx.LEFT | wx.RIGHT | wx.TOP, 6)

        self.chk_launch = wx.CheckBox(self.panel, label="")
        self.chk_launch.SetValue(True)
        main.Add(self.chk_launch, 0, wx.LEFT | wx.RIGHT | wx.TOP, 6)

        # Buttons row
        btn_row = wx.BoxSizer(wx.HORIZONTAL)
        btn_row.AddStretchSpacer()
        self.install_btn = wx.Button(self.panel, id=wx.ID_OK, label="")
        self.install_btn.SetDefault()
        self.install_btn.Bind(wx.EVT_BUTTON, self.on_install)
        btn_row.Add(self.install_btn, 0, wx.RIGHT, 8)

        self.cancel_btn = wx.Button(self.panel, id=wx.ID_CANCEL, label="")
        self.cancel_btn.Bind(wx.EVT_BUTTON, lambda _: self.Close())
        btn_row.Add(self.cancel_btn, 0)
        main.Add(btn_row, 0, wx.EXPAND | wx.ALL, 16)

        self.panel.SetSizer(main)
        outer = wx.BoxSizer(wx.VERTICAL)
        outer.Add(self.panel, 1, wx.EXPAND)
        self.SetSizerAndFit(outer)
        self.SetSize((max(540, self.GetSize().width), self.GetSize().height))
        self.Centre()

        self.Bind(wx.EVT_CHAR_HOOK, self.on_char_hook)
        self.apply_language(self.lang)
        self.lang_choice.SetFocus()

    def tr(self) -> dict[str, str]:
        return get_installer_strings(self.lang)

    def apply_language(self, lang_code: str) -> None:
        codes = [m["code"] for m in LOCALES_META]
        if lang_code in codes:
            self.lang = lang_code
        else:
            self.lang = DEFAULT_LANG if DEFAULT_LANG in codes else codes[0]
        idx = codes.index(self.lang)
        if self.lang_choice.GetSelection() != idx:
            self.lang_choice.SetSelection(idx)

        t = self.tr()
        self.SetTitle(t["title"])
        self.header_lbl.SetLabel(t["header"])
        self.subtitle_lbl.SetLabel(t["subtitle"])
        self.subtitle_lbl.Wrap(500)
        self.lang_lbl.SetLabel(t["lang_label"])
        self.lang_choice.SetName(t["lang_label"].rstrip(":"))
        self.path_lbl.SetLabel(t["path_label"])
        self.path_ctrl.SetName(t["path_label"].rstrip(":"))
        self.browse_btn.SetLabel(t["browse"])
        self.status_lbl.SetLabel(t[self.status_key])
        self.status_lbl.Wrap(500)
        self.chk_shortcut.SetLabel(t["opt_shortcut"])
        self.chk_readme.SetLabel(t["opt_readme"])
        self.chk_launch.SetLabel(t["opt_launch"])
        self.install_btn.SetLabel(t["install"])
        self.cancel_btn.SetLabel(t["cancel"])
        self.panel.Layout()
        self.Fit()
        self.SetSize((max(540, self.GetSize().width), self.GetSize().height))

    def on_lang_change(self, _evt: wx.CommandEvent) -> None:
        sel = self.lang_choice.GetSelection()
        if 0 <= sel < len(LOCALES_META):
            self.apply_language(LOCALES_META[sel]["code"])

    def on_path_text(self, _evt: wx.CommandEvent) -> None:
        val = self.path_ctrl.GetValue().strip()
        if not val:
            self.status_key = "status_manual"
        elif self.detected_exe and os.path.normcase(val) == os.path.normcase(self.detected_exe):
            self.status_key = "status_detected"
        else:
            self.status_key = "status_selected"
        self.status_lbl.SetLabel(self.tr()[self.status_key])

    def on_browse(self, _evt: wx.CommandEvent) -> None:
        t = self.tr()
        cur = trim_path(self.path_ctrl.GetValue())
        default_dir = cur if os.path.isdir(cur) else (os.path.dirname(cur) if cur else "")
        with wx.FileDialog(
            self,
            message=t["browse_title"],
            defaultDir=default_dir,
            wildcard=t["browse_filter"],
            style=wx.FD_OPEN | wx.FD_FILE_MUST_EXIST,
        ) as dlg:
            if dlg.ShowModal() == wx.ID_OK:
                chosen = dlg.GetPath()
                self.path_ctrl.SetValue(chosen)
                self.status_key = "status_selected"
                self.status_lbl.SetLabel(t[self.status_key])
        self.path_ctrl.SetFocus()

    def on_char_hook(self, evt: wx.KeyEvent) -> None:
        if evt.GetKeyCode() == wx.WXK_ESCAPE:
            self.Close()
            return
        evt.Skip()

    def on_install(self, _evt: wx.CommandEvent) -> None:
        t = self.tr()
        raw = self.path_ctrl.GetValue()
        install_dir, game_exe = resolve_user_input_path(raw)
        if not install_dir:
            wx.MessageBox(t["err_invalid_path"], t["err_title"], wx.OK | wx.ICON_WARNING, parent=self)
            self.path_ctrl.SetFocus()
            return

        if not game_exe:
            ans = wx.MessageBox(
                t["warn_no_unique_exe"],
                t["warn_no_unique_exe_title"],
                wx.YES_NO | wx.NO_DEFAULT | wx.ICON_QUESTION,
                parent=self,
            )
            if ans != wx.YES:
                self.path_ctrl.SetFocus()
                return

        self.install_btn.Disable()
        self.cancel_btn.Disable()
        wx.BeginBusyCursor()
        try:
            ok, err_msg, access_denied = extract_payload_to_dir(install_dir, game_exe, self.lang, self.lang)
        finally:
            wx.EndBusyCursor()

        if not ok and access_denied:
            dlg = AccessDeniedDialog(self, t)
            dlg.ShowModal()
            choice = dlg.choice
            dlg.Destroy()
            if choice == AccessDeniedDialog.CHOICE_ADMIN:
                if relaunch_as_admin():
                    self.Close()
                    return
                wx.MessageBox(t["err_relaunch_admin"], t["err_title"], wx.OK | wx.ICON_ERROR, parent=self)
                self.install_btn.Enable()
                self.cancel_btn.Enable()
                return
            if choice == AccessDeniedDialog.CHOICE_APPDATA:
                fallback = get_local_appdata_install_dir()
                if not fallback:
                    wx.MessageBox(t["err_appdata"], t["err_title"], wx.OK | wx.ICON_ERROR, parent=self)
                    self.install_btn.Enable()
                    self.cancel_btn.Enable()
                    return
                install_dir = fallback
                ok, err_msg, _ = extract_payload_to_dir(install_dir, game_exe, self.lang, self.lang)
            else:
                self.install_btn.Enable()
                self.cancel_btn.Enable()
                return

        if not ok:
            wx.MessageBox(t["err_install_fmt"].format(err=err_msg), t["err_title"], wx.OK | wx.ICON_ERROR, parent=self)
            self.install_btn.Enable()
            self.cancel_btn.Enable()
            return

        installed_exe = os.path.join(install_dir, "fnaf_access_win.exe")
        if self.chk_shortcut.GetValue():
            create_desktop_shortcut(installed_exe, install_dir, t["shortcut_desc"])

        opened_readme = False
        if self.chk_readme.GetValue():
            readme_name = t.get("readme_file", "README_EN.txt")
            readme_path = os.path.join(install_dir, *readme_name.replace("\\", "/").split("/"))
            if not os.path.isfile(readme_path):
                readme_path = os.path.join(install_dir, "README_EN.txt")
            if os.path.isfile(readme_path):
                try:
                    os.startfile(readme_path)
                    opened_readme = True
                except OSError:
                    pass

        launched_mod = False
        if self.chk_launch.GetValue() and os.path.isfile(installed_exe):
            try:
                subprocess.Popen([installed_exe], cwd=install_dir)
                launched_mod = True
            except OSError:
                pass

        try:
            winsound.MessageBeep(winsound.MB_OK)
        except RuntimeError:
            pass

        if not opened_readme and not launched_mod:
            wx.MessageBox(t["done_msg"].format(dir=install_dir), t["done_title"], wx.OK | wx.ICON_INFORMATION, parent=self)

        # Auto-close cleanly when installation succeeds.
        self.Close()


def run_self_test() -> int:
    print_safe("=== FNAF Access Windows Installer Self-Test ===")
    failures = 0

    forbidden_re = re.compile(
        r"\b(vos|sos|tenés|podés|querés|mirás|abrí|elegí|descargá|apretás|pegá|necesitás|"
        r"movés|volvés|usás|encontrás|escribime|dejá|chicos|chico|corrida|aguantar|cada tanto)\b",
        re.IGNORECASE,
    )

    # 1. Verify all 5 root payloads exist and meet integrity/content requirements.
    sources = resolve_payload_sources()
    expected_sizes: dict[str, int] = {}
    payload_ok = True
    for i, fname in enumerate(PAYLOAD_FILES):
        src = sources.get(fname, "")
        if not src or not os.path.isfile(src):
            print_safe(f"[FAIL] Missing payload: {fname} ({src})")
            payload_ok = False
            continue
        size = os.path.getsize(src)
        expected_sizes[fname] = size
        if size == 0:
            print_safe(f"[FAIL] Empty payload: {fname}")
            payload_ok = False
            continue
        with open(src, "rb") as f:
            if i < 3:
                if f.read(2) != b"MZ":
                    print_safe(f"[FAIL] Payload is not a valid PE (MZ) binary: {fname}")
                    payload_ok = False
            else:
                text = f.read().decode("utf-8", errors="replace")
                if (
                    "Pía BlindAudioGamer" not in text
                    or "paypal.me/blindaudiogamer" not in text
                    or "link.mercadopago.com.ar/piatecno" not in text
                ):
                    print_safe(f"[FAIL] Payload missing creator or donation links: {fname}")
                    payload_ok = False
                if fname == "LEEME.txt" and forbidden_re.search(text):
                    print_safe(f"[FAIL] Non-neutral Spanish detected in {fname}")
                    payload_ok = False

    if payload_ok:
        print_safe("[PASS] All 5 payloads verified (PE headers + donation links + neutral Spanish).")
    else:
        failures += 1

    # 2. Verify all 12 locale JSON files loaded and sorted alphabetically (A-Z).
    codes = [m["code"] for m in LOCALES_META]
    names_lower = [m["name"].lower() for m in LOCALES_META]
    loc_ok = (
        len(LOCALES_META) == 12
        and names_lower == sorted(names_lower)
        and codes[0] == "ar"
        and codes[-1] == "vi"
        and "en" in codes
        and "es" in codes
    )
    if loc_ok:
        print_safe(f"[PASS] All 12 locales loaded and sorted A-Z ({', '.join(codes)}).")
    else:
        print_safe(f"[FAIL] Locale list check failed: {codes}")
        failures += 1

    # 2b. Verify all 10 translated guides exist, have no UTF-8 BOM, and contain creator + donation links.
    guides_dir = resolve_guides_dir()
    expected_guide_codes = [m["code"] for m in LOCALES_META if m["code"] not in ("en", "es")]
    guides_ok = os.path.isdir(guides_dir) and len(expected_guide_codes) == 10
    if guides_ok:
        for gcode in expected_guide_codes:
            gpath = os.path.join(guides_dir, f"README_{gcode}.txt")
            if not os.path.isfile(gpath):
                print_safe(f"[FAIL] Missing translated guide: {gpath}")
                guides_ok = False
                continue
            raw_g = open(gpath, "rb").read()
            if raw_g.startswith(b"\xef\xbb\xbf"):
                print_safe(f"[FAIL] Translated guide has UTF-8 BOM: {gpath}")
                guides_ok = False
                continue
            gtext = raw_g.decode("utf-8", errors="replace")
            if (
                "Pía BlindAudioGamer" not in gtext
                or "paypal.me/blindaudiogamer" not in gtext
                or "link.mercadopago.com.ar/piatecno" not in gtext
            ):
                print_safe(f"[FAIL] Translated guide missing creator or donation links: {gpath}")
                guides_ok = False
    if guides_ok:
        print_safe(f"[PASS] All 10 translated guides verified (UTF-8 no BOM + donation links).")
    else:
        print_safe("[FAIL] Translated guides verification failed.")
        failures += 1

    # 3. Verify path resolution, payload + locales/*.json + guides/*.txt extraction, and INI preservation.
    tmp_root = tempfile.mkdtemp(prefix="_fnaf_inst_test_")
    resolve_ok = False
    extract_ok = False
    locales_copied_ok = False
    guides_copied_ok = False
    ini_ok = False
    try:
        accent_dir = os.path.join(tmp_root, "Prueba Ñáéíóú")
        os.makedirs(accent_dir, exist_ok=True)
        fake_game = os.path.join(accent_dir, "FiveNightsatFreddys.exe")
        with open(fake_game, "wb") as f:
            f.write(b"FAKE")
        fake_mod = os.path.join(accent_dir, "fnaf_access_win.exe")
        with open(fake_mod, "wb") as f:
            f.write(b"FAKE")

        d1, e1 = resolve_user_input_path(f'  "{accent_dir}\\"  ')
        d2, e2 = resolve_user_input_path(f'"{fake_game}"')
        d3, e3 = resolve_user_input_path(fake_mod)
        resolve_ok = (
            os.path.normcase(d1) == os.path.normcase(accent_dir)
            and os.path.normcase(e1) == os.path.normcase(fake_game)
            and os.path.normcase(d2) == os.path.normcase(accent_dir)
            and os.path.normcase(e2) == os.path.normcase(fake_game)
            and d3 == ""
            and e3 == ""
        )

        ini_path = os.path.join(accent_dir, "fnaf_access_win.ini")
        with open(ini_path, "wb") as f:
            f.write(b"[fnaf_access_win]\r\nlang=en\r\nsteam_exe_path=C:\\old\\path.exe\r\n")

        ok, err_msg, _ = extract_payload_to_dir(accent_dir, fake_game, "", DEFAULT_LANG)
        if ok:
            extract_ok = all(
                os.path.isfile(os.path.join(accent_dir, fn))
                and os.path.getsize(os.path.join(accent_dir, fn)) == expected_sizes.get(fn, -1)
                for fn in PAYLOAD_FILES
            )
            dst_loc_dir = os.path.join(accent_dir, "locales")
            locales_copied_ok = os.path.isdir(dst_loc_dir) and all(
                os.path.isfile(os.path.join(dst_loc_dir, f"{code}.json")) for code in codes
            )
            guides_copied_ok = all(
                os.path.isfile(os.path.join(accent_dir, *m["readme_file"].replace("\\", "/").split("/")))
                for m in LOCALES_META
            )
            with open(ini_path, "r", encoding="utf-8") as f:
                ini_data = f.read()
            ini_ok = (
                "lang=en" in ini_data
                and f"steam_exe_path={fake_game}" in ini_data
                and "C:\\old\\path.exe" not in ini_data
            )
            if ini_ok:
                update_ini_file(ini_path, fake_game, "pt-BR")
                with open(ini_path, "r", encoding="utf-8") as f:
                    ini_data2 = f.read()
                ini_ok = (
                    "lang=pt-BR" in ini_data2
                    and "lang=en" not in ini_data2
                    and f"steam_exe_path={fake_game}" in ini_data2
                )
        else:
            print_safe(f"[FAIL] extract_payload_to_dir failed: {err_msg}")
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)

    if resolve_ok:
        print_safe("[PASS] resolve_user_input_path verified (quotes, folders, accented paths, mod exclusion).")
    else:
        print_safe("[FAIL] resolve_user_input_path check failed.")
        failures += 1

    if extract_ok and locales_copied_ok and guides_copied_ok and ini_ok:
        print_safe("[PASS] Payload + 12 locales + all 12 readme guides extraction and INI preservation verified.")
    else:
        print_safe(
            f"[FAIL] Extraction/INI check failed: extract={extract_ok} locales={locales_copied_ok} guides={guides_copied_ok} ini={ini_ok}"
        )
        failures += 1

    # 4. Verify wxPython GUI frame construction, default English, multi-lang switching, and neutral Spanish UI strings.
    ui_ok = False
    es_bad = ""
    es_strings = LOCALE_STRINGS.get("es", {})
    for k, val in es_strings.items():
        m = forbidden_re.search(val)
        if m:
            es_bad = f"{k}: {m.group(0)}"
            break

    try:
        app = wx.App(False)
        frame = InstallerFrame(auto_detect=False)
        def_ok = (
            frame.lang == "en"
            and frame.install_btn.GetLabel() == get_installer_strings("en")["install"]
            and frame.lang_choice.GetCount() == 12
        )
        switch_ok = True
        for test_code in ("es", "pt-BR", "ru", "ar", "zh-CN", "en"):
            frame.apply_language(test_code)
            exp = get_installer_strings(test_code)
            if (
                frame.lang != test_code
                or frame.GetTitle() != exp["title"]
                or frame.install_btn.GetLabel() != exp["install"]
            ):
                print_safe(f"[FAIL] Live switch mismatch for {test_code}")
                switch_ok = False
                break
        frame.Destroy()
        app.Destroy()
        ui_ok = def_ok and switch_ok and not es_bad
    except Exception as exc:
        print_safe(f"[FAIL] wxPython GUI self-test exception: {exc}")
        ui_ok = False

    if ui_ok:
        print_safe("[PASS] wxPython GUI frame (default EN, 12 locales A-Z, live multi-lang switch, neutral ES) verified.")
    else:
        print_safe(f"[FAIL] wxPython GUI check failed (bad_es={es_bad!r}).")
        failures += 1

    print_safe(f"=== Installer self-test finished with {failures} failure(s) ===")
    return 0 if failures == 0 else 1


def main() -> int:
    if "--self-test" in sys.argv[1:]:
        return run_self_test()

    app = wx.App(False)
    frame = InstallerFrame(initial_lang=DEFAULT_LANG, auto_detect=True)
    frame.Show()
    app.MainLoop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
