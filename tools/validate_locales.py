"""Validate all locale JSON files in locales/*.json against locales/en.json."""

from __future__ import annotations

import json
import re
import sys
from pathlib import Path

PLACEHOLDER_RE = re.compile(r"\{([a-zA-Z_][a-zA-Z0-9_]*)\}")
ES_FORBIDDEN_RE = re.compile(
    r"\b(vos|sos|tenés|podés|querés|mirás|abrí|elegí|descargá|apretás|pegá|necesitás|"
    r"movés|volvés|usás|encontrás|escribime|dejá|chicos|chico|corrida|aguantar|cada tanto)\b",
    re.IGNORECASE,
)
REQUIRED_META = ("code", "name", "native_name", "author", "readme_file")


def extract_placeholders(text: str) -> set[str]:
    return set(PLACEHOLDER_RE.findall(text))


def main() -> int:
    repo_root = Path(__file__).resolve().parent.parent
    locales_dir = repo_root / "locales"
    if not locales_dir.is_dir():
        print(f"[FAIL] Locales directory not found: {locales_dir}")
        return 1

    en_path = locales_dir / "en.json"
    if not en_path.is_file():
        print(f"[FAIL] Canonical locale missing: {en_path}")
        return 1

    try:
        en_data = json.loads(en_path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        print(f"[FAIL] Invalid JSON in en.json: {exc}")
        return 1

    en_strings: dict[str, str] = en_data.get("strings", {})
    en_lists: dict[str, list[str]] = en_data.get("lists", {})
    if not en_strings or not en_lists:
        print("[FAIL] en.json must contain non-empty 'strings' and 'lists' objects.")
        return 1

    # Check if caller requested specific files only.
    requested = {a.strip().lower() for a in sys.argv[1:] if a.strip()}
    files = sorted(locales_dir.glob("*.json"))
    if requested:
        files = [f for f in files if f.stem.lower() in requested or f.name.lower() in requested]
        if not files:
            print(f"[FAIL] No matching locale files for arguments: {sys.argv[1:]}")
            return 1

    errors: list[str] = []
    meta_entries: list[tuple[str, str, str]] = []

    for path in files:
        label = path.name
        try:
            raw = path.read_bytes()
            if raw.startswith(b"\xef\xbb\xbf"):
                errors.append(f"{label}: contains UTF-8 BOM (save without BOM).")
            data = json.loads(raw.decode("utf-8"))
        except (OSError, UnicodeDecodeError, json.JSONDecodeError) as exc:
            errors.append(f"{label}: invalid UTF-8 JSON: {exc}")
            continue

        if not isinstance(data, dict):
            errors.append(f"{label}: root JSON value must be an object.")
            continue

        for section in ("meta", "strings", "lists"):
            if not isinstance(data.get(section), dict):
                errors.append(f"{label}: missing or non-object section '{section}'.")
        if not isinstance(data.get("meta"), dict) or not isinstance(data.get("strings"), dict) or not isinstance(data.get("lists"), dict):
            continue

        meta = data["meta"]
        for k in REQUIRED_META:
            v = meta.get(k)
            if not isinstance(v, str) or not v.strip():
                errors.append(f"{label}: meta.{k} must be a non-empty string.")
        if meta.get("code") != path.stem:
            errors.append(f"{label}: meta.code '{meta.get('code')}' does not match filename stem '{path.stem}'.")
        meta_entries.append((str(meta.get("name", "")), str(meta.get("native_name", "")), str(meta.get("code", ""))))

        strings = data["strings"]
        missing_s = sorted(set(en_strings) - set(strings))
        extra_s = sorted(set(strings) - set(en_strings))
        if missing_s:
            errors.append(f"{label}: missing {len(missing_s)} string key(s): {missing_s[:10]}")
        if extra_s:
            errors.append(f"{label}: extra {len(extra_s)} string key(s): {extra_s[:10]}")
        for k, en_val in en_strings.items():
            if k not in strings:
                continue
            val = strings[k]
            if not isinstance(val, str) or not val.strip():
                errors.append(f"{label}: strings.{k} must be a non-empty string.")
                continue
            en_ph = extract_placeholders(en_val)
            val_ph = extract_placeholders(val)
            if en_ph != val_ph:
                errors.append(f"{label}: strings.{k} placeholders mismatch (expected {sorted(en_ph)}, got {sorted(val_ph)}).")
            if path.stem == "es":
                m = ES_FORBIDDEN_RE.search(val)
                if m:
                    errors.append(f"{label}: non-neutral Spanish word '{m.group(0)}' in strings.{k}")

        lists = data["lists"]
        missing_l = sorted(set(en_lists) - set(lists))
        extra_l = sorted(set(lists) - set(en_lists))
        if missing_l:
            errors.append(f"{label}: missing {len(missing_l)} list key(s): {missing_l[:10]}")
        if extra_l:
            errors.append(f"{label}: extra {len(extra_l)} list key(s): {extra_l[:10]}")
        for k, en_arr in en_lists.items():
            if k not in lists:
                continue
            arr = lists[k]
            if not isinstance(arr, list) or len(arr) != len(en_arr):
                errors.append(f"{label}: lists.{k} must be a list of length {len(en_arr)}.")
                continue
            for idx, (en_item, val_item) in enumerate(zip(en_arr, arr)):
                if not isinstance(val_item, str) or not val_item.strip():
                    errors.append(f"{label}: lists.{k}[{idx}] must be a non-empty string.")
                    continue
                en_ph = extract_placeholders(en_item)
                val_ph = extract_placeholders(val_item)
                if en_ph != val_ph:
                    errors.append(f"{label}: lists.{k}[{idx}] placeholders mismatch (expected {sorted(en_ph)}, got {sorted(val_ph)}).")
                if path.stem == "es":
                    m = ES_FORBIDDEN_RE.search(val_item)
                    if m:
                        errors.append(f"{label}: non-neutral Spanish word '{m.group(0)}' in lists.{k}[{idx}]")

    if errors:
        print(f"[FAIL] Found {len(errors)} validation error(s):")
        for e in errors[:40]:
            print(f"  - {e}")
        if len(errors) > 40:
            print(f"  ... and {len(errors) - 40} more.")
        return 1

    meta_entries.sort(key=lambda item: item[0].lower())
    print(f"[PASS] Validated {len(files)} locale(s) with 0 errors ({len(en_strings)} strings, {len(en_lists)} lists).")
    print("Alphabetical order:")
    for name, native, code in meta_entries:
        disp = name if name == native else f"{name} - {native}"
        print(f"  - {disp} ({code})")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
