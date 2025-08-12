#include <jni.h>
#include <android/log.h>
#include <GLES3/gl3.h>
#include <EGL/egl.h>
#include <android/native_window.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>

// Simple game state
struct GameState {
    float playerX = 0.0f;
    float playerY = 0.0f;
    float playerSpeed = 0.1f;
    bool isRunning = true;
    uint64_t frameCount = 0;
};

static GameState gameState;

// Simple vertex shader
const char* vertexShaderSource = R"(
#version 300 es
layout(location = 0) in vec3 position;
layout(location = 1) in vec3 color;
out vec3 fragmentColor;
void main() {
    gl_Position = vec4(position, 1.0);
    fragmentColor = color;
}
)";

// Simple fragment shader
const char* fragmentShaderSource = R"(
#version 300 es
precision mediump float;
in vec3 fragmentColor;
out vec4 fragColor;
void main() {
    fragColor = vec4(fragmentColor, 1.0);
}
)";

// Compile shader
GLuint compileShader(GLenum type, const char* source) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        __android_log_print(ANDROID_LOG_ERROR, "SignalLost", "Shader compilation failed: %s", infoLog);
    }
    
    return shader;
}

// Create shader program
GLuint createShaderProgram() {
    GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
    GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
    
    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);
    
    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        GLchar infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        __android_log_print(ANDROID_LOG_ERROR, "SignalLost", "Program linking failed: %s", infoLog);
    }
    
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);
    
    return program;
}

// Initialize OpenGL
void initGL(ANativeWindow* window) {
    // Initialize EGL
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    eglInitialize(display, nullptr, nullptr);
    
    const EGLint configAttribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RED_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_BLUE_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24,
        EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    
    EGLConfig config;
    EGLint numConfigs;
    eglChooseConfig(display, configAttribs, &config, 1, &numConfigs);
    
    EGLSurface surface = eglCreateWindowSurface(display, config, window, nullptr);
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, nullptr);
    
    eglMakeCurrent(display, surface, surface, context);
    
    // Set viewport
    int width, height;
    eglQuerySurface(display, surface, EGL_WIDTH, &width);
    eglQuerySurface(display, surface, EGL_HEIGHT, &height);
    glViewport(0, 0, width, height);
    
    // Enable depth testing
    glEnable(GL_DEPTH_TEST);
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "OpenGL initialized successfully");
}

// Render frame
void renderFrame(GLuint shaderProgram) {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glClearColor(0.1f, 0.1f, 0.2f, 1.0f);
    
    glUseProgram(shaderProgram);
    
    // Simple triangle for player
    float vertices[] = {
        gameState.playerX, gameState.playerY + 0.1f, 0.0f,  1.0f, 0.0f, 0.0f,  // Top
        gameState.playerX - 0.05f, gameState.playerY - 0.1f, 0.0f,  0.0f, 1.0f, 0.0f,  // Bottom left
        gameState.playerX + 0.05f, gameState.playerY - 0.1f, 0.0f,  0.0f, 0.0f, 1.0f   // Bottom right
    };
    
    GLuint VBO, VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);
    
    glDrawArrays(GL_TRIANGLES, 0, 3);
    
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

// Handle input
void handleInput(AInputEvent* event) {
    if (AInputEvent_getType(event) == AINPUT_EVENT_TYPE_MOTION) {
        int32_t action = AMotionEvent_getAction(event);
        size_t pointerCount = AMotionEvent_getPointerCount(event);
        
        if (action == AMOTION_EVENT_ACTION_MOVE && pointerCount > 0) {
            float x = AMotionEvent_getX(event, 0);
            float y = AMotionEvent_getY(event, 0);
            
            // Convert screen coordinates to world coordinates
            gameState.playerX = (x - 0.5f) * 2.0f;
            gameState.playerY = (0.5f - y) * 2.0f;
        }
    }
}

// Main game loop
void gameLoop(android_app* app) {
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Starting Signal Lost game loop");
    
    // Initialize OpenGL
    initGL(app->window);
    GLuint shaderProgram = createShaderProgram();
    
    // Game loop
    while (gameState.isRunning) {
        // Process events
        int events;
        android_poll_source* source;
        while (ALooper_pollOnce(0, nullptr, &events, (void**)&source) >= 0) {
            if (source != nullptr) {
                source->process(app, source);
            }
            
            if (app->destroyRequested != 0) {
                gameState.isRunning = false;
                break;
            }
        }
        
        if (!gameState.isRunning) break;
        
        // Update game state
        gameState.frameCount++;
        
        // Render frame
        renderFrame(shaderProgram);
        
        // Swap buffers
        eglSwapBuffers(eglGetDisplay(EGL_DEFAULT_DISPLAY), 
                      eglGetCurrentSurface(EGL_DRAW));
        
        // Simple frame rate limiting
        struct timespec ts;
        ts.tv_sec = 0;
        ts.tv_nsec = 16666667; // ~60 FPS
        nanosleep(&ts, nullptr);
    }
    
    glDeleteProgram(shaderProgram);
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Game loop ended");
}

// Android app command handler
void handleAppCmd(android_app* app, int32_t cmd) {
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Window initialized");
            break;
        case APP_CMD_TERM_WINDOW:
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Window terminated");
            break;
        case APP_CMD_PAUSE:
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", "App paused");
            break;
        case APP_CMD_RESUME:
            __android_log_print(ANDROID_LOG_INFO, "SignalLost", "App resumed");
            break;
    }
}

// Android input event handler
int32_t handleInputEvent(android_app* app, AInputEvent* event) {
    handleInput(event);
    return 1;
}

// Main entry point
void android_main(android_app* app) {
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Signal Lost - High-Performance C++ Android Game");
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Initializing game systems...");
    
    // Set up event handlers
    app->onAppCmd = handleAppCmd;
    
    // Start game loop
    gameLoop(app);
    
    __android_log_print(ANDROID_LOG_INFO, "SignalLost", "Game shutdown complete");
}
