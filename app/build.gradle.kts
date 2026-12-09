plugins {
    id("com.android.application")
}

// The native engine sources (UE1, SDL2, OpenAL Soft) and all Android/KHG
// patches are committed directly under src/main/cpp. There is no download or
// codegen step — CMake builds the tree as-is. See docs/ARCHITECTURE.md.

val khgVersion = rootProject.file("app/src/main/cpp/VERSION").readText().trim()

android {
    namespace = "com.khg.android"
    compileSdk = 36

    tasks.withType<org.gradle.api.tasks.compile.JavaCompile>().configureEach {
        options.compilerArgs.addAll(listOf("-Xlint:none"))
    }

    buildFeatures {
        buildConfig = true
    }

    // namespace is com.khg.android: it is the Java/JNI package (native symbol names
    // like Java_com_khg_android_* depend on it). It matches the installed applicationId.
    defaultConfig {
        applicationId = "com.khg.android"
        minSdk = 23
        targetSdk = 36
        versionCode = 14
        versionName = khgVersion

        ndk {
            // Ship both ABIs: the proven 32-bit path plus arm64-v8a for modern devices.
            abiFilters += listOf("armeabi-v7a", "arm64-v8a")
        }

        externalNativeBuild {
            cmake {
                arguments += listOf(
                    "-DANDROID_STL=c++_shared",
                    "-DANDROID_PLATFORM=android-23",
                    "-DKHG_TARGET_ANDROID=ON",
                    "-DKHG_TARGET_LINUX=OFF",
                    "-DKHG_ENABLE_TOUCH=ON",
                    "-DKHG_ENABLE_ANDROID_JNI=ON",
                    "-DKHG_FFMPEG_ROOT=${projectDir}/src/main/cpp/thirdparty/ffmpeg"
                )
                cppFlags += listOf("-std=c++17", "-fexceptions", "-frtti")
            }
        }
    }

    ndkVersion = "29.0.14206865"

    externalNativeBuild {
        cmake {
            path = file("src/main/cpp/CMakeLists.txt")
            version = "3.22.1"
        }
    }

    sourceSets {
        getByName("main") {
            java.srcDirs(
                "src/main/java",
                "src/main/cpp/thirdparty/SDL2/android-project/app/src/main/java"
            )
            assets.srcDir("src/main/assets")
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = true
        }
        resources {
            excludes += setOf("/META-INF/{AL2.0,LGPL2.1}")
        }
    }
}
