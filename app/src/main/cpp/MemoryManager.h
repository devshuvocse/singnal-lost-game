#ifndef SIGNALLOST_MEMORYMANAGER_H
#define SIGNALLOST_MEMORYMANAGER_H

#include <cstddef>
#include <memory>

class MemoryManager {
public:
    static MemoryManager& getInstance();
    
    FORCEINLINE void* allocate(size_t size);
    FORCEINLINE void deallocate(void* ptr);
    FORCEINLINE float getMemoryUsageMB() const;
    
private:
    MemoryManager() = default;
    ~MemoryManager() = default;
    
    static std::unique_ptr<MemoryManager> instance;
};

#endif // SIGNALLOST_MEMORYMANAGER_H
