#pragma once

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace fa {

struct LocaleInfo {
    std::string code;
    std::string name;         // English international name (used for A-Z sorting)
    std::string nativeName;
    std::string displayLabel; // "English" or "Portuguese (Brazil) - Português (Brasil)"
    std::string author;
    std::string readmeFile;
};

class LocaleManager {
public:
    static LocaleManager& instance();

    void clear();
    bool loadFromDir(const std::string& dir);
    bool loadDefaultDirs();

    const std::vector<LocaleInfo>& locales() const { return locales_; }
    bool hasLocale(const std::string& code) const;
    std::string displayName(const std::string& code) const;
    std::string readmeFile(const std::string& code) const;
    std::string nextLocale(const std::string& curCode, int delta) const;

    std::string tr(const std::string& lang, const char* key, const char* fallback = "") const;
    std::string trf(const std::string& lang,
                    const char* key,
                    const std::vector<std::pair<std::string, std::string>>& args,
                    const char* fallback = "") const;
    std::vector<std::string> trList(const std::string& lang, const char* key) const;

    static std::string formatArgs(const std::string& tmpl,
                                  const std::vector<std::pair<std::string, std::string>>& args);

private:
    LocaleManager() = default;

    struct LocaleData {
        LocaleInfo info;
        std::unordered_map<std::string, std::string> strings;
        std::unordered_map<std::string, std::vector<std::string>> lists;
    };

    bool loadSingleFile(const std::wstring& fullPath, const std::string& stemCode);
    const LocaleData* findData(const std::string& code) const;

    std::vector<LocaleInfo> locales_;
    std::unordered_map<std::string, LocaleData> data_;
};

// Convenience localization helpers backed by LocaleManager::instance().
std::string tr(const std::string& lang, const char* key, const char* fallback = "");
std::string trf(const std::string& lang,
                const char* key,
                const std::vector<std::pair<std::string, std::string>>& args,
                const char* fallback = "");
std::vector<std::string> trList(const std::string& lang, const char* key);

} // namespace fa
