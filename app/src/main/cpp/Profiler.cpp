#include "Profiler.h"

std::unique_ptr<Profiler> Profiler::instance = nullptr;

Profiler& Profiler::getInstance() {
    if (!instance) {
        instance = std::make_unique<Profiler>();
    }
    return *instance;
}
