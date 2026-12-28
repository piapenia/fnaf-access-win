#include "locale.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <string>
#include <unordered_map>
#include <vector>

namespace fa {

namespace {

static std::wstring utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), out.data(), needed);
    return out;
}

static std::string wideToUtf8(const std::wstring& ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

static std::string toLowerAscii(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

static void appendUtf8Codepoint(std::string& out, uint32_t cp) {
    if (cp <= 0x7F) {
        out.push_back(static_cast<char>(cp));
    } else if (cp <= 0x7FF) {
        out.push_back(static_cast<char>(0xC0 | ((cp >> 6) & 0x1F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0xFFFF) {
        out.push_back(static_cast<char>(0xE0 | ((cp >> 12) & 0x0F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp <= 0x10FFFF) {
        out.push_back(static_cast<char>(0xF0 | ((cp >> 18) & 0x07)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

struct JsonValue {
    enum class Type { Null, Bool, Number, String, Array, Object };
    Type type = Type::Null;
    std::string str;
    std::vector<JsonValue> arr;
    std::unordered_map<std::string, JsonValue> obj;
};

class JsonParser {
public:
    explicit JsonParser(const std::string& input) : s_(input) {
        if (s_.size() >= 3 &&
            static_cast<unsigned char>(s_[0]) == 0xEF &&
            static_cast<unsigned char>(s_[1]) == 0xBB &&
            static_cast<unsigned char>(s_[2]) == 0xBF) {
            pos_ = 3;
        }
    }

    bool parse(JsonValue& out) {
        skipWs();
        if (!parseValue(out)) return false;
        skipWs();
        return pos_ == s_.size();
    }

private:
    void skipWs() {
        while (pos_ < s_.size()) {
            unsigned char c = static_cast<unsigned char>(s_[pos_]);
            if (c == ' ' || c == '\t' || c == '\r' || c == '\n') pos_++;
            else break;
        }
    }

    bool parseHex4(uint32_t& val) {
        if (pos_ + 4 > s_.size()) return false;
        val = 0;
        for (int i = 0; i < 4; ++i) {
            char c = s_[pos_++];
            val <<= 4;
            if (c >= '0' && c <= '9') val |= static_cast<uint32_t>(c - '0');
            else if (c >= 'a' && c <= 'f') val |= static_cast<uint32_t>(c - 'a' + 10);
            else if (c >= 'A' && c <= 'F') val |= static_cast<uint32_t>(c - 'A' + 10);
            else return false;
        }
        return true;
    }

    bool parseString(std::string& out) {
        if (pos_ >= s_.size() || s_[pos_] != '"') return false;
        pos_++;
        out.clear();
        while (pos_ < s_.size()) {
            char c = s_[pos_++];
            if (c == '"') return true;
            if (c == '\\') {
                if (pos_ >= s_.size()) return false;
                char esc = s_[pos_++];
                switch (esc) {
                case '"':  out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/':  out.push_back('/'); break;
                case 'b':  out.push_back('\b'); break;
                case 'f':  out.push_back('\f'); break;
                case 'n':  out.push_back('\n'); break;
                case 'r':  out.push_back('\r'); break;
                case 't':  out.push_back('\t'); break;
                case 'u': {
                    uint32_t cp = 0;
                    if (!parseHex4(cp)) return false;
                    if (cp >= 0xD800 && cp <= 0xDBFF) {
                        if (pos_ + 2 <= s_.size() && s_[pos_] == '\\' && s_[pos_ + 1] == 'u') {
                            pos_ += 2;
                            uint32_t low = 0;
                            if (!parseHex4(low) || low < 0xDC00 || low > 0xDFFF) return false;
                            cp = 0x10000 + (((cp - 0xD800) << 10) | (low - 0xDC00));
                        } else {
                            return false;
                        }
                    }
                    appendUtf8Codepoint(out, cp);
                    break;
                }
                default:
                    return false;
                }
            } else {
                out.push_back(c);
            }
        }
        return false;
    }

    bool parseArray(JsonValue& out) {
        if (pos_ >= s_.size() || s_[pos_] != '[') return false;
        pos_++;
        out.type = JsonValue::Type::Array;
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == ']') {
            pos_++;
            return true;
        }
        while (pos_ < s_.size()) {
            JsonValue elem;
            skipWs();
            if (!parseValue(elem)) return false;
            out.arr.push_back(std::move(elem));
            skipWs();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == ']') {
                pos_++;
                return true;
            }
            if (s_[pos_] != ',') return false;
            pos_++;
        }
        return false;
    }

    bool parseObject(JsonValue& out) {
        if (pos_ >= s_.size() || s_[pos_] != '{') return false;
        pos_++;
        out.type = JsonValue::Type::Object;
        skipWs();
        if (pos_ < s_.size() && s_[pos_] == '}') {
            pos_++;
            return true;
        }
        while (pos_ < s_.size()) {
            skipWs();
            std::string key;
            if (!parseString(key)) return false;
            skipWs();
            if (pos_ >= s_.size() || s_[pos_] != ':') return false;
            pos_++;
            skipWs();
            JsonValue val;
            if (!parseValue(val)) return false;
            out.obj[std::move(key)] = std::move(val);
            skipWs();
            if (pos_ >= s_.size()) return false;
            if (s_[pos_] == '}') {
                pos_++;
                return true;
            }
            if (s_[pos_] != ',') return false;
            pos_++;
        }
        return false;
    }

    bool parseLiteral(const char* lit, size_t len) {
        if (pos_ + len > s_.size()) return false;
        if (s_.compare(pos_, len, lit, len) != 0) return false;
        pos_ += len;
        return true;
    }

    bool parseNumber() {
        size_t start = pos_;
        if (pos_ < s_.size() && s_[pos_] == '-') pos_++;
        while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) pos_++;
        if (pos_ < s_.size() && s_[pos_] == '.') {
            pos_++;
            while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) pos_++;
        }
        if (pos_ < s_.size() && (s_[pos_] == 'e' || s_[pos_] == 'E')) {
            pos_++;
            if (pos_ < s_.size() && (s_[pos_] == '+' || s_[pos_] == '-')) pos_++;
            while (pos_ < s_.size() && std::isdigit(static_cast<unsigned char>(s_[pos_]))) pos_++;
        }
        return pos_ > start;
    }

    bool parseValue(JsonValue& out) {
        skipWs();
        if (pos_ >= s_.size()) return false;
        char c = s_[pos_];
        if (c == '"') {
            out.type = JsonValue::Type::String;
            return parseString(out.str);
        }
        if (c == '{') return parseObject(out);
        if (c == '[') return parseArray(out);
        if (c == 't') {
            out.type = JsonValue::Type::Bool;
            return parseLiteral("true", 4);
        }
        if (c == 'f') {
            out.type = JsonValue::Type::Bool;
            return parseLiteral("false", 5);
        }
        if (c == 'n') {
            out.type = JsonValue::Type::Null;
            return parseLiteral("null", 4);
        }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) {
            out.type = JsonValue::Type::Number;
            return parseNumber();
        }
        return false;
    }

    const std::string& s_;
    size_t pos_ = 0;
};

static std::string getExeDirUtf8() {
    wchar_t buf[MAX_PATH] = {};
    DWORD len = GetModuleFileNameW(nullptr, buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return ".";
    std::wstring w(buf, len);
    size_t pos = w.find_last_of(L"\\/");
    if (pos != std::wstring::npos) w = w.substr(0, pos);
    return wideToUtf8(w);
}

static bool readFileBytesW(const std::wstring& path, std::string& out) {
    HANDLE hf = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hf == INVALID_HANDLE_VALUE) return false;
    DWORD sz = GetFileSize(hf, nullptr);
    if (sz == INVALID_FILE_SIZE || sz > 8u * 1024u * 1024u) {
        CloseHandle(hf);
        return false;
    }
    out.resize(sz);
    DWORD got = 0;
    BOOL ok = (sz == 0) ? TRUE : ReadFile(hf, out.data(), sz, &got, nullptr);
    CloseHandle(hf);
    return ok && got == sz;
}

} // namespace

LocaleManager& LocaleManager::instance() {
    static LocaleManager mgr;
    return mgr;
}

void LocaleManager::clear() {
    locales_.clear();
    data_.clear();
}

bool LocaleManager::loadSingleFile(const std::wstring& fullPath, const std::string& stemCode) {
    std::string raw;
    if (!readFileBytesW(fullPath, raw) || raw.empty()) return false;

    JsonValue root;
    JsonParser parser(raw);
    if (!parser.parse(root) || root.type != JsonValue::Type::Object) return false;

    LocaleData ld;
    ld.info.code = stemCode;
    ld.info.name = stemCode;
    ld.info.nativeName = stemCode;
    ld.info.readmeFile = "README_EN.txt";

    auto itMeta = root.obj.find("meta");
    if (itMeta != root.obj.end() && itMeta->second.type == JsonValue::Type::Object) {
        const auto& m = itMeta->second.obj;
        auto getStr = [&](const char* k, std::string& dst) {
            auto it = m.find(k);
            if (it != m.end() && it->second.type == JsonValue::Type::String && !it->second.str.empty()) {
                dst = it->second.str;
            }
        };
        getStr("code", ld.info.code);
        getStr("name", ld.info.name);
        getStr("native_name", ld.info.nativeName);
        getStr("author", ld.info.author);
        getStr("readme_file", ld.info.readmeFile);
    }

    if (ld.info.name == ld.info.nativeName) {
        ld.info.displayLabel = ld.info.name;
    } else {
        ld.info.displayLabel = ld.info.name + " - " + ld.info.nativeName;
    }

    auto itStrings = root.obj.find("strings");
    if (itStrings != root.obj.end() && itStrings->second.type == JsonValue::Type::Object) {
        for (const auto& kv : itStrings->second.obj) {
            if (kv.second.type == JsonValue::Type::String) {
                ld.strings[kv.first] = kv.second.str;
            }
        }
    }

    auto itLists = root.obj.find("lists");
    if (itLists != root.obj.end() && itLists->second.type == JsonValue::Type::Object) {
        for (const auto& kv : itLists->second.obj) {
            if (kv.second.type == JsonValue::Type::Array) {
                std::vector<std::string> vec;
                vec.reserve(kv.second.arr.size());
                for (const auto& item : kv.second.arr) {
                    if (item.type == JsonValue::Type::String) {
                        vec.push_back(item.str);
                    }
                }
                ld.lists[kv.first] = std::move(vec);
            }
        }
    }

    std::string code = ld.info.code;
    data_[code] = std::move(ld);
    return true;
}

bool LocaleManager::loadFromDir(const std::string& dir) {
    if (dir.empty()) return false;
    std::wstring wDir = utf8ToWide(dir);
    if (wDir.empty()) return false;
    while (!wDir.empty() && (wDir.back() == L'\\' || wDir.back() == L'/')) wDir.pop_back();
    std::wstring pattern = wDir + L"\\*.json";

    WIN32_FIND_DATAW fd{};
    HANDLE hFind = FindFirstFileW(pattern.c_str(), &fd);
    if (hFind == INVALID_HANDLE_VALUE) return false;

    int loadedCount = 0;
    do {
        if ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) continue;
        std::wstring fname(fd.cFileName);
        if (fname.size() <= 5) continue;
        std::wstring stemW = fname.substr(0, fname.size() - 5);
        std::wstring full = wDir + L"\\" + fname;
        if (loadSingleFile(full, wideToUtf8(stemW))) {
            loadedCount++;
        }
    } while (FindNextFileW(hFind, &fd));
    FindClose(hFind);

    locales_.clear();
    locales_.reserve(data_.size());
    for (const auto& kv : data_) {
        locales_.push_back(kv.second.info);
    }
    std::sort(locales_.begin(), locales_.end(), [](const LocaleInfo& a, const LocaleInfo& b) {
        std::string la = toLowerAscii(a.name);
        std::string lb = toLowerAscii(b.name);
        if (la != lb) return la < lb;
        return a.code < b.code;
    });

    return loadedCount > 0;
}

bool LocaleManager::loadDefaultDirs() {
    clear();
    std::string exeDir = getExeDirUtf8();
    const std::string candidates[] = {
        exeDir + "\\locales",
        exeDir + "\\..\\locales",
        "locales",
    };
    for (const std::string& cand : candidates) {
        if (loadFromDir(cand) && !locales_.empty()) {
            return true;
        }
    }
    return false;
}

const LocaleManager::LocaleData* LocaleManager::findData(const std::string& code) const {
    auto it = data_.find(code);
    if (it != data_.end()) return &it->second;
    return nullptr;
}

bool LocaleManager::hasLocale(const std::string& code) const {
    return data_.find(code) != data_.end();
}

std::string LocaleManager::displayName(const std::string& code) const {
    const LocaleData* d = findData(code);
    if (d) return d->info.displayLabel;
    const LocaleData* en = findData("en");
    if (en) return en->info.displayLabel;
    return code.empty() ? "English" : code;
}

std::string LocaleManager::readmeFile(const std::string& code) const {
    const LocaleData* d = findData(code);
    if (d && !d->info.readmeFile.empty()) return d->info.readmeFile;
    return "README_EN.txt";
}

std::string LocaleManager::nextLocale(const std::string& curCode, int delta) const {
    if (locales_.empty()) return "en";
    int idx = 0;
    for (size_t i = 0; i < locales_.size(); ++i) {
        if (locales_[i].code == curCode) {
            idx = static_cast<int>(i);
            break;
        }
    }
    int n = static_cast<int>(locales_.size());
    int next = (idx + delta) % n;
    if (next < 0) next += n;
    return locales_[static_cast<size_t>(next)].code;
}

std::string LocaleManager::tr(const std::string& lang, const char* key, const char* fallback) const {
    if (!key) return fallback ? fallback : "";
    if (const LocaleData* d = findData(lang)) {
        auto it = d->strings.find(key);
        if (it != d->strings.end() && !it->second.empty()) return it->second;
    }
    if (lang != "en") {
        if (const LocaleData* en = findData("en")) {
            auto it = en->strings.find(key);
            if (it != en->strings.end() && !it->second.empty()) return it->second;
        }
    }
    if (fallback && fallback[0] != '\0') return fallback;
    return key;
}

std::string LocaleManager::formatArgs(const std::string& tmpl,
                                      const std::vector<std::pair<std::string, std::string>>& args) {
    if (args.empty() || tmpl.find('{') == std::string::npos) return tmpl;
    std::string out;
    out.reserve(tmpl.size() + 32);
    size_t i = 0;
    while (i < tmpl.size()) {
        if (tmpl[i] == '{') {
            size_t close = tmpl.find('}', i + 1);
            if (close != std::string::npos) {
                std::string name = tmpl.substr(i + 1, close - i - 1);
                bool replaced = false;
                for (const auto& kv : args) {
                    if (kv.first == name) {
                        out += kv.second;
                        replaced = true;
                        break;
                    }
                }
                if (replaced) {
                    i = close + 1;
                    continue;
                }
            }
        }
        out.push_back(tmpl[i++]);
    }
    return out;
}

std::string LocaleManager::trf(const std::string& lang,
                               const char* key,
                               const std::vector<std::pair<std::string, std::string>>& args,
                               const char* fallback) const {
    return formatArgs(tr(lang, key, fallback), args);
}

std::vector<std::string> LocaleManager::trList(const std::string& lang, const char* key) const {
    if (!key) return {};
    if (const LocaleData* d = findData(lang)) {
        auto it = d->lists.find(key);
        if (it != d->lists.end() && !it->second.empty()) return it->second;
    }
    if (lang != "en") {
        if (const LocaleData* en = findData("en")) {
            auto it = en->lists.find(key);
            if (it != en->lists.end() && !it->second.empty()) return it->second;
        }
    }
    return {};
}

std::string tr(const std::string& lang, const char* key, const char* fallback) {
    return LocaleManager::instance().tr(lang, key, fallback);
}

std::string trf(const std::string& lang,
                const char* key,
                const std::vector<std::pair<std::string, std::string>>& args,
                const char* fallback) {
    return LocaleManager::instance().trf(lang, key, args, fallback);
}

std::vector<std::string> trList(const std::string& lang, const char* key) {
    return LocaleManager::instance().trList(lang, key);
}

} // namespace fa
