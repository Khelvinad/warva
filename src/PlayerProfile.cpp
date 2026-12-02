#include "PlayerProfile.h"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>

namespace warva {
namespace {

constexpr int kMaxExp = 9999999;

std::filesystem::path profilePath() {
#ifdef _WIN32
    const wchar_t* data = _wgetenv(L"LOCALAPPDATA");
    if (data && *data) return std::filesystem::path(data) / L"WARVA" / L"profile.txt";
#else
    const char* data = std::getenv("XDG_DATA_HOME");
    if (data && *data) return std::filesystem::path(data) / "warva" / "profile.txt";
    const char* home = std::getenv("HOME");
    if (home && *home) return std::filesystem::path(home) / ".local/share/warva/profile.txt";
#endif
    return {};
}

} // namespace

bool PlayerProfile::acceptsNameCharacter(unsigned int character) {
    return (character >= 'A' && character <= 'Z') ||
           (character >= 'a' && character <= 'z') ||
           (character >= '0' && character <= '9') ||
           character == ' ' || character == '-' || character == '_' || character == '\'';
}

std::string PlayerProfile::trimName(const std::string& name) {
    const auto first = name.find_first_not_of(' ');
    if (first == std::string::npos) return {};
    return name.substr(first, name.find_last_not_of(' ') - first + 1);
}

void PlayerProfile::addExp(int amount) {
    totalExp = std::min(kMaxExp, totalExp + amount);
}

void PlayerProfile::load() {
    const auto path = profilePath();
    if (path.empty()) return;

    std::ifstream file(path);
    std::string savedName;
    int savedExp = 0;
    if (!std::getline(file, savedName) || !(file >> savedExp)) return;
    savedName = trimName(savedName);
    if (savedName.empty() || savedName.size() > maxNameLength ||
        !std::all_of(savedName.begin(), savedName.end(), acceptsNameCharacter)) return;

    name = savedName;
    totalExp = std::clamp(savedExp, 0, kMaxExp);
}

void PlayerProfile::save() const {
    const auto path = profilePath();
    if (name.empty() || path.empty()) return;

    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) return;

    auto temporaryPath = path;
    temporaryPath += ".tmp";
    std::ofstream file(temporaryPath);
    file << name << '\n' << totalExp << '\n';
    file.close();
    if (file) std::filesystem::rename(temporaryPath, path, error);
}

int PlayerProfile::loadVolume() {
    const auto path = profilePath();
    if (path.empty()) return 65;
    std::ifstream file(path.parent_path() / "audio-volume.txt");
    int volume = 65;
    return file >> volume ? std::clamp(volume, 0, 100) : 65;
}

void PlayerProfile::saveVolume(int volume) {
    const auto path = profilePath();
    if (path.empty()) return;
    std::error_code error;
    std::filesystem::create_directories(path.parent_path(), error);
    if (error) return;
    std::ofstream file(path.parent_path() / "audio-volume.txt");
    file << std::clamp(volume, 0, 100) << '\n';
}

} // namespace warva
