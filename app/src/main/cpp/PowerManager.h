#ifndef SIGNALLOST_POWERMANAGER_H
#define SIGNALLOST_POWERMANAGER_H

class PowerManager {
public:
    PowerManager() = default;
    ~PowerManager() = default;
    
    FORCEINLINE float getBatteryLevel() const;
    FORCEINLINE float getTemperature() const;
};

#endif // SIGNALLOST_POWERMANAGER_H
