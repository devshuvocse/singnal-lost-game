#include <jni.h>

#include "AndroidOut.h"
#include "Renderer.h"
#include "GameInstance.h"

#include <game-activity/GameActivity.cpp>
#include <game-text-input/gametextinput.cpp>

extern "C" {

#include <game-activity/native_app_glue/android_native_app_glue.c>

// Global game instance
static GameInstance* g_gameInstance = nullptr;
static Renderer* g_renderer = nullptr;

/*!
 * Handles commands sent to this Android application
 * @param pApp the app the commands are coming from
 * @param cmd the command to handle
 */
void handle_cmd(android_app *pApp, int32_t cmd) {
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            // Initialize the game instance and renderer
            if (!g_gameInstance) {
                g_gameInstance = &GameInstance::getInstance();
                aout << "Signal Lost Game Instance initialized" << std::endl;
            }
            
            if (!g_renderer) {
                g_renderer = new Renderer(pApp);
                aout << "Signal Lost Renderer initialized" << std::endl;
            }
            
            pApp->userData = g_renderer;
            break;
            
        case APP_CMD_TERM_WINDOW:
            // Clean up renderer
            if (pApp->userData) {
                auto *pRenderer = reinterpret_cast<Renderer *>(pApp->userData);
                pApp->userData = nullptr;
                delete pRenderer;
                g_renderer = nullptr;
            }
            break;
            
        case APP_CMD_PAUSE:
            // Pause the game
            if (g_gameInstance) {
                // Pause game systems
                aout << "Signal Lost paused" << std::endl;
            }
            break;
            
        case APP_CMD_RESUME:
            // Resume the game
            if (g_gameInstance) {
                // Resume game systems
                aout << "Signal Lost resumed" << std::endl;
            }
            break;
            
        case APP_CMD_LOST_FOCUS:
            // Game lost focus
            if (g_gameInstance) {
                // Handle focus loss
                aout << "Signal Lost lost focus" << std::endl;
            }
            break;
            
        case APP_CMD_GAINED_FOCUS:
            // Game gained focus
            if (g_gameInstance) {
                // Handle focus gain
                aout << "Signal Lost gained focus" << std::endl;
            }
            break;
            
        default:
            break;
    }
}

/*!
 * Enable the motion events you want to handle; not handled events are
 * passed back to OS for further processing. For this example case,
 * only pointer and joystick devices are enabled.
 *
 * @param motionEvent the newly arrived GameActivityMotionEvent.
 * @return true if the event is from a pointer or joystick device,
 *         false for all other input devices.
 */
bool motion_event_filter_func(const GameActivityMotionEvent *motionEvent) {
    auto sourceClass = motionEvent->source & AINPUT_SOURCE_CLASS_MASK;
    return (sourceClass == AINPUT_SOURCE_CLASS_POINTER ||
            sourceClass == AINPUT_SOURCE_CLASS_JOYSTICK);
}

/*!
 * Handle input events for Signal Lost
 */
void handle_input_event(const GameActivityMotionEvent* motionEvent) {
    if (!g_gameInstance) return;
    
    auto action = motionEvent->action;
    auto pointerIndex = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    
    switch (action & AMOTION_EVENT_ACTION_MASK) {
        case AMOTION_EVENT_ACTION_DOWN:
        case AMOTION_EVENT_ACTION_POINTER_DOWN: {
            // Handle touch down
            float x = GameActivityMotionEvent_getX(motionEvent, pointerIndex);
            float y = GameActivityMotionEvent_getY(motionEvent, pointerIndex);
            float pressure = GameActivityMotionEvent_getPressure(motionEvent, pointerIndex);
            
            // Convert to game coordinates and send to player
            if (auto player = g_gameInstance->getPlayer()) {
                // Convert screen coordinates to world coordinates
                // This would depend on your camera/viewport setup
                FVector4 worldPos(x, y, 0);
                // player->handleTouchDown(worldPos, pressure);
            }
            break;
        }
        
        case AMOTION_EVENT_ACTION_MOVE: {
            // Handle touch move
            for (int i = 0; i < motionEvent->pointerCount; ++i) {
                float x = GameActivityMotionEvent_getX(motionEvent, i);
                float y = GameActivityMotionEvent_getY(motionEvent, i);
                float pressure = GameActivityMotionEvent_getPressure(motionEvent, i);
                
                // Convert to movement input
                if (auto player = g_gameInstance->getPlayer()) {
                    // Calculate movement vector from touch position
                    // This is a simplified version - you'd want proper joystick-like input
                    FVector4 movement(x - 0.5f, y - 0.5f, 0); // Center at 0.5, 0.5
                    player->setMovementInput(movement);
                }
            }
            break;
        }
        
        case AMOTION_EVENT_ACTION_UP:
        case AMOTION_EVENT_ACTION_POINTER_UP: {
            // Handle touch up
            float x = GameActivityMotionEvent_getX(motionEvent, pointerIndex);
            float y = GameActivityMotionEvent_getY(motionEvent, pointerIndex);
            
            if (auto player = g_gameInstance->getPlayer()) {
                // Stop movement or handle tap
                player->setMovementInput(FVector4());
            }
            break;
        }
    }
}

/*!
 * This the main entry point for a native activity
 */
void android_main(struct android_app *pApp) {
    // Initialize Signal Lost
    aout << "Welcome to Signal Lost - High-Performance C++ Android Game" << std::endl;
    aout << "Initializing game systems..." << std::endl;

    // Register an event handler for Android events
    pApp->onAppCmd = handle_cmd;

    // Set input event filters
    android_app_set_motion_event_filter(pApp, motion_event_filter_func);

    // Performance tracking
    auto lastFrameTime = std::chrono::high_resolution_clock::now();
    float frameTimeAccumulator = 0.0f;
    uint32_t frameCount = 0;
    
    // Target frame rate
    const float targetFrameTime = 1.0f / 60.0f; // 60 FPS
    
    // Main game loop
    do {
        // Process all pending events before running game logic.
        bool done = false;
        while (!done) {
            // 0 is non-blocking.
            int timeout = 0;
            int events;
            android_poll_source *pSource;
            int result = ALooper_pollOnce(timeout, nullptr, &events,
                                          reinterpret_cast<void**>(&pSource));
            switch (result) {
                case ALOOPER_POLL_TIMEOUT:
                    [[clang::fallthrough]];
                case ALOOPER_POLL_WAKE:
                    // No events occurred before the timeout or explicit wake. Stop checking for events.
                    done = true;
                    break;
                case ALOOPER_EVENT_ERROR:
                    aout << "ALooper_pollOnce returned an error" << std::endl;
                    break;
                case ALOOPER_POLL_CALLBACK:
                    break;
                default:
                    if (pSource) {
                        pSource->process(pApp, pSource);
                    }
            }
        }

        // Calculate frame time
        auto currentTime = std::chrono::high_resolution_clock::now();
        float deltaTime = std::chrono::duration<float>(currentTime - lastFrameTime).count();
        lastFrameTime = currentTime;
        
        // Clamp delta time to prevent spiral of death
        deltaTime = std::min(deltaTime, 1.0f / 30.0f); // Max 30 FPS equivalent
        
        // Update frame time accumulator for performance monitoring
        frameTimeAccumulator += deltaTime;
        frameCount++;
        
        // Log performance every second
        if (frameTimeAccumulator >= 1.0f) {
            float avgFrameTime = frameTimeAccumulator / frameCount;
            float fps = 1.0f / avgFrameTime;
            
            aout << "Signal Lost Performance: " << fps << " FPS, " 
                 << (avgFrameTime * 1000.0f) << "ms frame time" << std::endl;
            
            // Log memory usage if available
            if (g_gameInstance) {
                float memoryUsage = g_gameInstance->getMemoryUsageMB();
                aout << "Memory Usage: " << memoryUsage << " MB" << std::endl;
                
                // Log performance status
                if (g_gameInstance->isPerformanceAcceptable()) {
                    aout << "Performance: ACCEPTABLE" << std::endl;
                } else {
                    aout << "Performance: DEGRADED" << std::endl;
                }
            }
            
            frameTimeAccumulator = 0.0f;
            frameCount = 0;
        }

        // Check if game systems are initialized
        if (g_gameInstance && g_renderer) {
            // Update game systems
            g_gameInstance->update(deltaTime);
            
            // Handle input
            g_gameInstance->handleInput();
            
            // Render the frame
            g_renderer->render();
            
            // Render game-specific content
            g_gameInstance->render();
        }
        
        // Frame rate limiting (optional, for battery optimization)
        auto frameEndTime = std::chrono::high_resolution_clock::now();
        float frameDuration = std::chrono::duration<float>(frameEndTime - currentTime).count();
        
        if (frameDuration < targetFrameTime) {
            auto sleepTime = std::chrono::duration<float>(targetFrameTime - frameDuration);
            std::this_thread::sleep_for(sleepTime);
        }
        
    } while (!pApp->destroyRequested);
    
    // Cleanup
    aout << "Signal Lost shutting down..." << std::endl;
    
    if (g_gameInstance) {
        // Game instance cleanup is handled by singleton destructor
        g_gameInstance = nullptr;
    }
    
    aout << "Signal Lost shutdown complete" << std::endl;
}

} // extern "C"