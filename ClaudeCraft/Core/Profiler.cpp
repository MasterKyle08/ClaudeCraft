#include "Profiler.h"
#include <iostream>
#include <iomanip>

namespace Engine {
    Profiler* Profiler::s_instance = nullptr;

    Profiler::Profiler() {
        s_instance = this;
    }

    Profiler* Profiler::Get() {
        if (!s_instance) {
            s_instance = new Profiler();
        }
        return s_instance;
    }

    void Profiler::BeginProfile(const std::string& name) {
        std::lock_guard<std::mutex> lock(m_mutex);
        if (m_profiles.find(name) == m_profiles.end()) {
            m_profiles[name] = ProfileData();
        }
    }

    void Profiler::EndProfile(const std::string& name, double time) {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_profiles[name].AddSample(time);
    }

    void Profiler::Reset() {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_profiles.clear();
    }

    void Profiler::PrintResults() {
        std::lock_guard<std::mutex> lock(m_mutex);

        std::cout << "\n=== Performance Profile ===\n";
        std::cout << std::left << std::setw(30) << "Name"
            << std::setw(12) << "Calls"
            << std::setw(12) << "Total(ms)"
            << std::setw(12) << "Avg(ms)"
            << std::setw(12) << "Min(ms)"
            << std::setw(12) << "Max(ms)" << "\n";
        std::cout << std::string(90, '-') << "\n";

        for (const auto& pair : m_profiles) {
            const ProfileData& data = pair.second;
            std::cout << std::left << std::setw(30) << pair.first
                << std::setw(12) << data.callCount
                << std::setw(12) << std::fixed << std::setprecision(3) << data.totalTime
                << std::setw(12) << data.GetAverage()
                << std::setw(12) << data.minTime
                << std::setw(12) << data.maxTime << "\n";
        }
        std::cout << "\n";
    }
}