# Contributing Translations / Contribuir con Traducciones

[English](#english) | [Español](#español)

---

## English

FNAF Access for Windows uses simple UTF-8 JSON files inside the [`locales/`](locales/) folder. You do not need to recompile the game mod or the installer to add or test a translation—any `.json` file placed in `locales/` is automatically detected and sorted alphabetically (A–Z by `meta.name`) in both the installer and **Options → Language**.

### Supported Languages (Alphabetical)

1. Arabic (`ar`) — العربية
2. Chinese (Simplified) (`zh-CN`) — 中文 (简体)
3. English (`en`) — **Default**
4. French (`fr`) — Français
5. German (`de`) — Deutsch
6. Italian (`it`) — Italiano
7. Polish (`pl`) — Polski
8. Portuguese (Brazil) (`pt-BR`) — Português (Brasil)
9. Russian (`ru`) — Русский
10. Serbian (`sr`) — Srpski
11. Spanish (`es`) — Español (neutro)
12. Vietnamese (`vi`) — Tiếng Việt

### How to Add a New Language

1. Copy [`locales/en.json`](locales/en.json) to `locales/<code>.json` (use a standard BCP-47 code such as `ja.json`, `ko.json`, `tr.json`, `uk.json`, etc.).
2. Update the `meta` block at the top of the file:
   ```json
   "meta": {
     "code": "ja",
     "name": "Japanese",
     "native_name": "日本語",
     "author": "Your Name",
     "readme_file": "README_EN.txt"
   }
   ```
   - `code`: matches the filename without `.json`.
   - `name`: English international name (used for A–Z sorting).
   - `native_name`: name in the language itself (shown alongside `name` if different).
   - `author`: credit shown for your translation.
   - `readme_file`: `"LEEME.txt"` for Spanish, `"README_EN.txt"` for English, or `"guides/README_<code>.txt"` for translated guides bundled in `dist/guides/`. You can also add a translated GitHub README at `docs/README.<code>.md` and list it inside the `<details>` language selector at the top of `README.md`.
3. Translate every value inside `"strings"` and `"lists"`:
   - **Do NOT rename or delete keys.**
   - **Keep `{placeholder}` tokens exact** (for example `{level}`, `{percent}`, `{name}`, `{left}`, `{right}`, `{dir}`, `{err}`).
   - **Keep list lengths exact** inside `"lists"`.
   - **Stay faithful to original *Five Nights at Freddy's (1)* texts and proper nouns** (Freddy Fazbear, Bonnie, Chica, Foxy, Golden Freddy, Pirate Cove, etc.).
   - Save the file as **UTF-8 without BOM**.
4. Validate your file with the built-in validator (Python 3 standard library only):
   ```bat
   python tools\validate_locales.py
   ```
   It checks JSON syntax, UTF-8 without BOM, `meta` fields, exact key & list-length parity with `en.json`, `{placeholder}` parity, and non-empty strings.
5. Submit your translation via a **Pull Request** or attach the validated JSON file in a **GitHub Issue**.

---

## Español

FNAF Access para Windows utiliza archivos JSON en UTF-8 dentro de la carpeta [`locales/`](locales/). No necesitas recompilar el mod ni el instalador para agregar o probar una traducción: cualquier archivo `.json` dentro de `locales/` se detecta automáticamente y se ordena alfabéticamente (A–Z según `meta.name`) tanto en el instalador como en **Opciones → Idioma**.

### Idiomas incluidos (orden alfabético)

1. Árabe (`ar`) — العربية
2. Chino (simplificado) (`zh-CN`) — 中文 (简体)
3. Inglés (`en`) — **Predeterminado**
4. Francés (`fr`) — Français
5. Alemán (`de`) — Deutsch
6. Italiano (`it`) — Italiano
7. Polaco (`pl`) — Polski
8. Portugués (Brasil) (`pt-BR`) — Português (Brasil)
9. Ruso (`ru`) — Русский
10. Serbio (`sr`) — Srpski
11. Español (`es`) — Español (neutro)
12. Vietnamita (`vi`) — Tiếng Việt

### Cómo agregar un idioma nuevo

1. Copia [`locales/en.json`](locales/en.json) como `locales/<codigo>.json` (usa un código estándar BCP-47, por ejemplo `ja.json`, `ko.json`, `tr.json`, `uk.json`, etc.).
2. Actualiza el bloque `meta` al inicio del archivo:
   ```json
   "meta": {
     "code": "ja",
     "name": "Japanese",
     "native_name": "日本語",
     "author": "Tu nombre",
     "readme_file": "README_EN.txt"
   }
   ```
   - `code`: debe coincidir con el nombre del archivo sin `.json`.
   - `name`: nombre internacional en inglés (se usa para ordenar de la A a la Z).
   - `native_name`: nombre en el propio idioma (se muestra junto a `name` si es distinto).
   - `author`: crédito de quien realizó la traducción.
   - `readme_file`: `"LEEME.txt"` para español, `"README_EN.txt"` para inglés o `"guides/README_<code>.txt"` para guías traducidas en `dist/guides/`. También puedes agregar un README traducido para GitHub en `docs/README.<code>.md` y enlazarlo en el menú desplegable `<details>` al inicio de `README.md`.
3. Traduce todos los valores dentro de `"strings"` y `"lists"`:
   - **NO cambies ni borres claves.**
   - **Mantén intactos los marcadores `{placeholder}`** (por ejemplo `{level}`, `{percent}`, `{name}`, `{left}`, `{right}`, `{dir}`, `{err}`).
   - **Mantén la misma cantidad de elementos** en cada lista dentro de `"lists"`.
   - **Respeta los textos y nombres propios originales de *Five Nights at Freddy's (1)*** (Freddy Fazbear, Bonnie, Chica, Foxy, Golden Freddy, Pirate Cove, etc.).
   - Si mejoras `locales/es.json`, mantén un **español neutro** sin modismos regionales.
   - Guarda el archivo en **UTF-8 sin BOM**.
4. Valida tu archivo con la herramienta incluida (solo usa la biblioteca estándar de Python 3):
   ```bat
   python tools\validate_locales.py
   ```
   Revisa sintaxis JSON, UTF-8 sin BOM, bloque `meta`, coincidencia exacta de claves y listas con `en.json`, marcadores `{placeholder}` y textos vacíos.
5. Envía tu traducción mediante un **Pull Request** o adjunta el archivo JSON validado en un **Issue de GitHub**.
