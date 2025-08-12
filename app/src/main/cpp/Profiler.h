#ifndef SIGNALLOST_PROFILER_H
#define SIGNALLOST_PROFILER_H

class Profiler {
public:
    static Profiler& getInstance();
    
private:
    Profiler() = default;
    ~Profiler() = default;
    
    static std::unique_ptr<Profiler> instance;
};

#endif // SIGNALLOST_PROFILER_H
