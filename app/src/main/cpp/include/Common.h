#ifndef SIGNALLOST_COMMON_H
#define SIGNALLOST_COMMON_H

#include <cstdint>
#include <cstddef>
#include <memory>
#include <vector>
#include <array>
#include <atomic>
#include <chrono>
#include <thread>
#include <mutex>
#include <algorithm>
#include <cmath>

// Include types after basic includes
#include "Types.h"

// Performance optimization macros
#define FORCEINLINE __attribute__((always_inline)) inline
#define ALIGN16 __attribute__((aligned(16)))
#define ALIGN32 __attribute__((aligned(32)))

// SIMD optimization macros
#ifdef __ARM_NEON
#include <arm_neon.h>
#define SIMD_AVAILABLE 1
#else
#define SIMD_AVAILABLE 0
#endif

// Platform-specific includes
#ifdef __ANDROID__
#include <android/log.h>
#include <sys/sysinfo.h>
#include <sys/statvfs.h>
#endif

// Common type definitions
using uint8 = uint8_t;
using uint16 = uint16_t;
using uint32 = uint32_t;
using uint64 = uint64_t;
using int8 = int8_t;
using int16 = int16_t;
using int32 = int32_t;
using int64 = int64_t;

// Performance constants
constexpr float TARGET_FRAME_TIME = 1.0f / 60.0f;  // 60 FPS target
constexpr float MAX_FRAME_TIME = 1.0f / 30.0f;     // 30 FPS minimum
constexpr size_t MAX_ENTITIES = 1024;
constexpr size_t MAX_PARTICLES = 2048;

// Memory alignment helpers
template<typename T>
FORCEINLINE T* aligned_alloc(size_t alignment, size_t size) {
    void* ptr = nullptr;
    posix_memalign(&ptr, alignment, size);
    return static_cast<T*>(ptr);
}

template<typename T>
FORCEINLINE void aligned_free(T* ptr) {
    free(ptr);
}

// Performance profiling macros
#define PROFILE_SCOPE(name) auto _prof_##name = Profiler::getInstance().beginScope(#name)
#define PROFILE_FUNCTION() PROFILE_SCOPE(__FUNCTION__)
#define PROFILE_FRAME() auto _prof_frame = Profiler::getInstance().beginFrame()

// Debug logging macros
#ifdef __ANDROID__
#define LOG_INFO(tag, ...) __android_log_print(ANDROID_LOG_INFO, tag, __VA_ARGS__)
#define LOG_ERROR(tag, ...) __android_log_print(ANDROID_LOG_ERROR, tag, __VA_ARGS__)
#define LOG_DEBUG(tag, ...) __android_log_print(ANDROID_LOG_DEBUG, tag, __VA_ARGS__)
#else
#define LOG_INFO(tag, ...) printf("[INFO] " tag ": " __VA_ARGS__)
#define LOG_ERROR(tag, ...) printf("[ERROR] " tag ": " __VA_ARGS__)
#define LOG_DEBUG(tag, ...) printf("[DEBUG] " tag ": " __VA_ARGS__)
#endif

// Assertion macro
#ifdef NDEBUG
#define ASSERT(condition) ((void)0)
#else
#define ASSERT(condition) \
    do { \
        if (!(condition)) { \
            LOG_ERROR("ASSERT", "Assertion failed: %s at %s:%d", #condition, __FILE__, __LINE__); \
            __builtin_trap(); \
        } \
    } while(0)
#endif

// Utility functions
template<typename T>
FORCEINLINE T clamp(T value, T min, T max) {
    return std::max(min, std::min(max, value));
}

template<typename T>
FORCEINLINE T lerp(T a, T b, float t) {
    return a + (b - a) * t;
}

FORCEINLINE float degToRad(float degrees) {
    return degrees * M_PI / 180.0f;
}

FORCEINLINE float radToDeg(float radians) {
    return radians * 180.0f / M_PI;
}

// SIMD utility functions
namespace SIMD {
    FORCEINLINE float32x4_t loadVector(const float* data) {
        return vld1q_f32(data);
    }
    
    FORCEINLINE void storeVector(float* data, float32x4_t vec) {
        vst1q_f32(data, vec);
    }
}

#endif // SIGNALLOST_COMMON_H
