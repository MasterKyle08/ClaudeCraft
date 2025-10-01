#pragma once

#include <string>
#include <unordered_map>
#include <fstream>
#include <sstream>

namespace Engine {
    class Config {
    private:
        std::unordered_map<std::string, std::string> m_values;
        static Config* s_instance;

    public:
        Config();

        static Config* Get();

        bool LoadFromFile(const std::string& filename);
        bool SaveToFile(const std::string& filename);

        void SetInt(const std::string& key, int value);
        void SetFloat(const std::string& key, float value);
        void SetBool(const std::string& key, bool value);
        void SetString(const std::string& key, const std::string& value);

        int GetInt(const std::string& key, int defaultValue = 0);
        float GetFloat(const std::string& key, float defaultValue = 0.0f);
        bool GetBool(const std::string& key, bool defaultValue = false);
        std::string GetString(const std::string& key, const std::string& defaultValue = "");
    };
}