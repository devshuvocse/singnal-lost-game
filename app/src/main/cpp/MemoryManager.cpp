#include "MemoryManager.h"
#include <sys/sysinfo.h>

std::unique_ptr<MemoryManager> MemoryManager::instance = nullptr;

MemoryManager& MemoryManager::getInstance() {
    if (!instance) {
        instance = std::make_unique<MemoryManager>();
    }
    return *instance;
}

FORCEINLINE void* MemoryManager::allocate(size_t size) {
    return malloc(size);
}

FORCEINLINE void MemoryManager::deallocate(void* ptr) {
    free(ptr);
}

FORCEINLINE float MemoryManager::getMemoryUsageMB() const {
    struct sysinfo info;
    if (sysinfo(&info) == 0) {
        size_t used = (info.totalram - info.freeram) * info.mem_unit;
        return static_cast<float>(used) / (1024.0f * 1024.0f);
    }
    return 0.0f;
}
