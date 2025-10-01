#pragma once

#include <chrono>
#include <string>
#include <unordered_map>
#include <mutex>

namespace Engine {
    struct ProfileData {
        double totalTime;
        uint64_t callCount;
        double minTime;
        double maxTime;

        ProfileData() : totalTime(0.0), callCount(0), minTime(1e9), maxTime(0.0) {}

        void AddSample(double time) {
            totalTime += time;
            callCount++;
            if (time < minTime) minTime = time;
            if (time > maxTime) maxTime = time;
        }

        double GetAverage() const {
            return callCount > 0 ? totalTime / callCount : 0.0;
        }
    };

    class Profiler {
    private:
        std::unordered_map<std::string, ProfileData> m_profiles;
        std::mutex m_mutex;

        static Profiler* s_instance;

    public:
        Profiler();

        static Profiler* Get();

        void BeginProfile(const std::string& name);
        void EndProfile(const std::string& name, double time);

        const std::unordered_map<std::string, ProfileData>& GetProfiles() const { return m_profiles; }
        void Reset();
        void PrintResults();
    };

    class ScopedProfile {
    private:
        std::string m_name;
        std::chrono::high_resolution_clock::time_point m_start;

    public:
        ScopedProfile(const std::string& name) : m_name(name) {
            m_start = std::chrono::high_resolution_clock::now();
        }

        ~ScopedProfile() {
            auto end = std::chrono::high_resolution_clock::now();
            double elapsed = std::chrono::duration<double, std::milli>(end - m_start).count();
            Profiler::Get()->EndProfile(m_name, elapsed);
        }
    };
}

#define PROFILE_SCOPE(name) Engine::ScopedProfile __profile##__LINE__(name)