plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.android)
}

android {
    namespace = "com.example.signallost"
    compileSdk = 35

    defaultConfig {
        applicationId = "com.example.signallost"
        minSdk = 30  // Required for AImageDecoder APIs
        targetSdk = 35
        versionCode = 1
        versionName = "1.0"

        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        
        // C++ optimization flags for maximum performance
        externalNativeBuild {
            cmake {
                arguments("-DANDROID_STL=c++_shared",
                         "-DANDROID_PLATFORM=android-24",
                         "-DCMAKE_BUILD_TYPE=Release")
                cppFlags("-std=c++20",
                        "-O3",
                        "-DNDEBUG",
                        "-march=armv8-a",
                        "-mtune=cortex-a77",
                        "-flto",
                        "-ffast-math",
                        "-funroll-loops",
                        "-fvectorize",
                        "-finline-functions",
                        "-fomit-frame-pointer",
                        "-fno-exceptions",
                        "-fno-rtti")
            }
        }
        
        ndk {
            abiFilters += listOf("arm64-v8a", "armeabi-v7a")
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(
                getDefaultProguardFile("proguard-android-optimize.txt"),
                "proguard-rules.pro"
            )
            
            // Release optimization flags
            externalNativeBuild {
                cmake {
                    arguments("-DCMAKE_BUILD_TYPE=Release")
                }
            }
        }
        
        debug {
            // Debug flags for development
            externalNativeBuild {
                cmake {
                    arguments("-DCMAKE_BUILD_TYPE=Debug")
                    cppFlags("-g", "-O0", "-DDEBUG")
                }
            }
        }
    }
    
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_11
        targetCompatibility = JavaVersion.VERSION_11
    }
    
    kotlinOptions {
        jvmTarget = "11"
    }
    
    buildFeatures {
        prefab = true
    }
    
    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }
    
    // Optimize APK size
    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
    }
}

dependencies {
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.appcompat)
    implementation(libs.material)
    implementation(libs.androidx.games.activity)
    
    // Performance monitoring
    implementation("androidx.work:work-runtime-ktx:2.8.1")
    
    testImplementation(libs.junit)
    androidTestImplementation(libs.androidx.junit)
    androidTestImplementation(libs.androidx.espresso.core)
}