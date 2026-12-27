"""Accessible wxPython GUI installer for FNAF Access Windows."""

from __future__ import annotations

import ctypes
import errno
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
    "fnaf_access_windows_instalador.exe",
    "unins000.exe",
}

STRINGS = {
    "es": {
        "title": "Instalador de FNAF Access Windows",
        "header": "FNAF Access para Windows",
        "subtitle": "Adaptado por Pía BlindAudioGamer (inspirado en VG Studio para Android).",
        "lang_label": "Idioma:",
        "path_label": "Ejecutable o carpeta de Five Nights at Freddy's:",
        "browse": "Examinar...",
        "browse_title": "Elige el ejecutable de Five Nights at Freddy's (.exe)",
        "browse_filter": "Ejecutables (*.exe)|*.exe|Todos los archivos (*.*)|*.*",
        "status_detected": "Juego detectado automáticamente. No se modifica ningún archivo original.",
        "status_manual": "No se detectó automáticamente. Elige el archivo .exe o pega la ruta.",
        "status_selected": "Ubicación seleccionada. No se modifica ningún archivo original.",
        "opt_shortcut": "Crear acceso directo en el Escritorio",
        "opt_readme": "Abrir guía de uso (LEEME.txt)",
        "opt_launch": "Iniciar FNAF Access Windows al terminar",
        "install": "Instalar",
        "cancel": "Cancelar",
        "err_title": "Error de instalación",
        "err_invalid_path": "La ruta ingresada no existe o no corresponde a una carpeta ni a un archivo .exe válido.",
        "warn_no_unique_exe_title": "Ejecutable no único",
        "warn_no_unique_exe": (
            "En esa carpeta no se encontró un único ejecutable del juego.\n"
            "¿Quieres instalar los archivos de todas formas en esa carpeta?"
        ),
        "err_install_fmt": "No se pudo completar la instalación:\n{err}",
        "err_missing_payload": "Falta un archivo empaquetado del instalador: {name}",
        "err_appdata": "No se pudo determinar la carpeta LOCALAPPDATA.",
        "err_relaunch_admin": "No se pudo abrir el instalador como Administrador.",
        "access_title": "Permisos insuficientes",
        "access_msg": (
            "Windows no permitió escribir en esa carpeta sin permisos de administrador.\n"
            "Elige cómo deseas continuar:"
        ),
        "access_appdata": "Instalar en AppData (sin administrador)",
        "access_admin": "Reintentar como Administrador",
        "done_title": "Instalación completada",
        "done_msg": "FNAF Access Windows se instaló correctamente en:\n{dir}",
        "readme_file": "LEEME.txt",
        "shortcut_desc": "FNAF Access Windows - Pía BlindAudioGamer",
    },
    "en": {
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
        "readme_file": "README_EN.txt",
        "shortcut_desc": "FNAF Access Windows - Pía BlindAudioGamer",
    },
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
    english: bool,
) -> tuple[bool, str, bool]:
    tr = STRINGS["en" if english else "es"]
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

    def __init__(self, initial_lang: str = "es", auto_detect: bool = True):
        style = wx.DEFAULT_FRAME_STYLE & ~(wx.RESIZE_BORDER | wx.MAXIMIZE_BOX)
        super().__init__(None, title=STRINGS[initial_lang]["title"], style=style)

        self.lang = initial_lang if initial_lang in STRINGS else "es"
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

        # Language selector
        lang_row = wx.BoxSizer(wx.HORIZONTAL)
        self.lang_lbl = wx.StaticText(self.panel, label="")
        lang_row.Add(self.lang_lbl, 0, wx.ALIGN_CENTER_VERTICAL | wx.RIGHT, 8)
        self.lang_choice = wx.Choice(self.panel, choices=["Español", "English"])
        self.lang_choice.SetSelection(0 if self.lang == "es" else 1)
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
        return STRINGS[self.lang]

    def apply_language(self, lang_code: str) -> None:
        self.lang = "en" if lang_code == "en" else "es"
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
        self.apply_language("en" if self.lang_choice.GetSelection() == 1 else "es")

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
        english = self.lang == "en"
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
            ok, err_msg, access_denied = extract_payload_to_dir(install_dir, game_exe, self.lang, english)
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
                ok, err_msg, _ = extract_payload_to_dir(install_dir, game_exe, self.lang, english)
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
            readme_path = os.path.join(install_dir, t["readme_file"])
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

    # 1. Verify all 5 payloads exist and meet integrity/content requirements.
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

    # 2. Verify path resolution, extraction, and INI preservation with accented Spanish folder name.
    tmp_root = tempfile.mkdtemp(prefix="_fnaf_inst_test_")
    resolve_ok = False
    extract_ok = False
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

        ok, err_msg, _ = extract_payload_to_dir(accent_dir, fake_game, "", False)
        if ok:
            extract_ok = all(
                os.path.isfile(os.path.join(accent_dir, fn))
                and os.path.getsize(os.path.join(accent_dir, fn)) == expected_sizes.get(fn, -1)
                for fn in PAYLOAD_FILES
            )
            with open(ini_path, "r", encoding="utf-8") as f:
                ini_data = f.read()
            ini_ok = (
                "lang=en" in ini_data
                and f"steam_exe_path={fake_game}" in ini_data
                and "C:\\old\\path.exe" not in ini_data
            )
            if ini_ok:
                update_ini_file(ini_path, fake_game, "es")
                with open(ini_path, "r", encoding="utf-8") as f:
                    ini_data2 = f.read()
                ini_ok = (
                    "lang=es" in ini_data2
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

    if extract_ok and ini_ok:
        print_safe("[PASS] Payload extraction and INI preservation verified.")
    else:
        print_safe(f"[FAIL] Extraction/INI check failed: extract={extract_ok} ini={ini_ok}")
        failures += 1

    # 3. Verify wxPython GUI frame construction, live ES/EN switch, and neutral Spanish UI strings.
    ui_ok = False
    es_bad = ""
    for k, val in STRINGS["es"].items():
        m = forbidden_re.search(val)
        if m:
            es_bad = f"{k}: {m.group(0)}"
            break

    try:
        app = wx.App(False)
        frame = InstallerFrame(initial_lang="es", auto_detect=False)
        es_ok = (
            frame.GetTitle() == STRINGS["es"]["title"]
            and frame.install_btn.GetLabel() == "Instalar"
        )
        frame.lang_choice.SetSelection(1)
        frame.apply_language("en")
        en_ok = (
            frame.GetTitle() == STRINGS["en"]["title"]
            and frame.install_btn.GetLabel() == "Install"
        )
        frame.lang_choice.SetSelection(0)
        frame.apply_language("es")
        back_ok = frame.install_btn.GetLabel() == "Instalar"
        frame.Destroy()
        app.Destroy()
        ui_ok = es_ok and en_ok and back_ok and not es_bad
    except Exception as exc:
        print_safe(f"[FAIL] wxPython GUI self-test exception: {exc}")
        ui_ok = False

    if ui_ok:
        print_safe("[PASS] wxPython GUI frame, live ES/EN switching & neutral Spanish UI verified.")
    else:
        print_safe(f"[FAIL] wxPython GUI check failed (bad_es={es_bad!r}).")
        failures += 1

    print_safe(f"=== Installer self-test finished with {failures} failure(s) ===")
    return 0 if failures == 0 else 1


def main() -> int:
    if "--self-test" in sys.argv[1:]:
        return run_self_test()

    app = wx.App(False)
    frame = InstallerFrame(initial_lang="es", auto_detect=True)
    frame.Show()
    app.MainLoop()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
