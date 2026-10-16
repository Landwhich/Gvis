#pragma once

#include <chrono>

namespace GVIS {

// dedicated service locator class for timestamps and delta time
class Time {
  private:
    const static inline auto startTime = std::chrono::high_resolution_clock::now(); 
    
  public:
    Time() = delete;
    Time(const Time&) = delete;
    Time& operator=(const Time&) = delete;
    ~Time() = delete;
    
    const static float DeltaTime() {
        auto high_resolution_time_delta = std::chrono::high_resolution_clock::now() - startTime;  
        return std::chrono::duration<float, std::chrono::seconds::period>(high_resolution_time_delta).count();
    }
};

} // GVIS
