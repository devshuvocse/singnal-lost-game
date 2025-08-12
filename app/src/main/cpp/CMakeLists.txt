# Signal Lost - High-Performance C++ Android Game
# CMake configuration for maximum mobile optimization

cmake_minimum_required(VERSION 3.22.1)

project("signallost" VERSION 1.0.0 LANGUAGES CXX)

# Set C++ standard
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Performance optimization flags
if(CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS_RELEASE 
        "-O3 -DNDEBUG -march=armv8-a -mtune=cortex-a77 
         -flto -ffast-math -funroll-loops -fvectorize 
         -finline-functions -fomit-frame-pointer
         -fno-exceptions -fno-rtti")
    
    # Link-time optimization
    set(CMAKE_EXE_LINKER_FLAGS 
        "-flto -Wl,--gc-sections -Wl,--strip-all")
endif()

# Enable SIMD optimizations for ARM
if(ANDROID_ABI STREQUAL "arm64-v8a")
    # ARM64 has NEON by default
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
    # ARM32 needs explicit NEON flags
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -mfpu=neon -mfloat-abi=hard")
endif()

# Find required packages
find_package(game-activity REQUIRED CONFIG)

# Source files for Signal Lost game
set(SIGNALLOST_SOURCES
    main.cpp
    AndroidOut.cpp
    Renderer.cpp
    Shader.cpp
    TextureAsset.cpp
    Utility.cpp
    GameInstance.cpp
    PlayerCharacter.cpp
    SignalRadar.cpp
    DroneAI.cpp
    WirePuzzle.cpp
    FrequencyTuner.cpp
    PerformanceManager.cpp
    MemoryManager.cpp
    ThreadManager.cpp
    Profiler.cpp
    LevelStreaming.cpp
    Physics2D.cpp
    AudioManager.cpp
    PowerManager.cpp
)

# Create the main game library
add_library(signallost SHARED ${SIGNALLOST_SOURCES})

# Set target properties for optimization
set_target_properties(signallost PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    POSITION_INDEPENDENT_CODE ON
)

# Include directories
target_include_directories(signallost PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link libraries
target_link_libraries(signallost
    # Game activity
    game-activity::game-activity
    
    # Graphics and rendering
    EGL
    GLESv3
    jnigraphics
    
    # Android system
    android
    log
    
    # Math libraries
    m
    
    # Threading
    pthread
    
    # SIMD optimizations
    # ${CMAKE_CURRENT_SOURCE_DIR}/libs/neon_math.a
)

# Compiler-specific optimizations
if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    target_compile_options(signallost PRIVATE
        -fvectorize
        -fslp-vectorize
        -fno-stack-protector
    )
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(signallost PRIVATE
        -fauto-inc-dec
        -fbranch-count-reg
        -fcombine-stack-adjustments
        -fcompare-elim
        -fcprop-registers
        -fdce
        -fdefer-pop
        -fdelayed-branch
        -fdse
        -fguess-branch-probability
        -fif-conversion
        -fif-conversion2
        -finline-functions-called-once
        -fipa-profile
        -fipa-pure-const
        -fipa-reference
        -fmerge-constants
        -fmove-loop-invariants
        -fomit-frame-pointer
        -freorder-blocks
        -fshrink-wrap
        -fshrink-wrap-separate
        -fsplit-wide-types
        -ftree-bit-ccp
        -ftree-ccp
        -ftree-ch
        -ftree-coalesce-vars
        -ftree-copy-prop
        -ftree-dce
        -ftree-dominator-opts
        -ftree-dse
        -ftree-forwprop
        -ftree-fre
        -ftree-phiprop
        -ftree-pta
        -ftree-scev-cprop
        -ftree-sink
        -ftree-slsr
        -ftree-sra
        -ftree-ter
        -funit-at-a-time
    )
endif()

# Install rules
install(TARGETS signallost
    LIBRARY DESTINATION lib/${ANDROID_ABI}
    RUNTIME DESTINATION bin/${ANDROID_ABI}
)

# Performance testing target (development only)
# Uncomment when test files are available
# if(CMAKE_BUILD_TYPE STREQUAL "Debug")
#     add_executable(perf_test
#         tests/PerformanceTest.cpp
#         GameInstance.cpp
#         PlayerCharacter.cpp
#         SignalRadar.cpp
#     )
#     
#     target_link_libraries(perf_test
#         signallost
#         pthread
#         m
#     )
# endif()