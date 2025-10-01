#include "Config.h"
#include <algorithm>

namespace Engine {
    Config* Config::s_instance = nullptr;

    Config::Config() {
        s_instance = this;
    }

    Config* Config::Get() {
        if (!s_instance) {
            s_instance = new Config();
        }
        return s_instance;
    }

    bool Config::LoadFromFile(const std::string& filename) {
        std::ifstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        std::string line;
        while (std::getline(file, line)) {
            line.erase(0, line.find_first_not_of(" \t\r\n"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);

            if (line.empty() || line[0] == '#') {
                continue;
            }

            size_t pos = line.find('=');
            if (pos != std::string::npos) {
                std::string key = line.substr(0, pos);
                std::string value = line.substr(pos + 1);

                key.erase(0, key.find_first_not_of(" \t"));
                key.erase(key.find_last_not_of(" \t") + 1);
                value.erase(0, value.find_first_not_of(" \t"));
                value.erase(value.find_last_not_of(" \t") + 1);

                m_values[key] = value;
            }
        }

        file.close();
        return true;
    }

    bool Config::SaveToFile(const std::string& filename) {
        std::ofstream file(filename);
        if (!file.is_open()) {
            return false;
        }

        for (const auto& pair : m_values) {
            file << pair.first << " = " << pair.second << "\n";
        }

        file.close();
        return true;
    }

    void Config::SetInt(const std::string& key, int value) {
        m_values[key] = std::to_string(value);
    }

    void Config::SetFloat(const std::string& key, float value) {
        m_values[key] = std::to_string(value);
    }

    void Config::SetBool(const std::string& key, bool value) {
        m_values[key] = value ? "true" : "false";
    }

    void Config::SetString(const std::string& key, const std::string& value) {
        m_values[key] = value;
    }

    int Config::GetInt(const std::string& key, int defaultValue) {
        auto it = m_values.find(key);
        if (it != m_values.end()) {
            return std::stoi(it->second);
        }
        return defaultValue;
    }

    float Config::GetFloat(const std::string& key, float defaultValue) {
        auto it = m_values.find(key);
        if (it != m_values.end()) {
            return std::stof(it->second);
        }
        return defaultValue;
    }

    bool Config::GetBool(const std::string& key, bool defaultValue) {
        auto it = m_values.find(key);
        if (it != m_values.end()) {
            std::string value = it->second;
            std::transform(value.begin(), value.end(), value.begin(), ::tolower);
            return value == "true" || value == "1" || value == "yes";
        }
        return defaultValue;
    }

    std::string Config::GetString(const std::string& key, const std::string& defaultValue) {
        auto it = m_values.find(key);
        if (it != m_values.end()) {
            return it->second;
        }
        return defaultValue;
    }
}