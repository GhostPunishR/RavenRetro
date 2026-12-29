plugins {
    alias(libs.plugins.android)
    alias(libs.plugins.kotlin)
}

android {
    namespace = "io.github.ghostpunishr.ravenretro"
    compileSdk = 36
    buildFeatures { buildConfig = true }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    ndkVersion = "28.2.13676358"
    buildToolsVersion = "35.0.0"
    defaultConfig {
        applicationId = namespace
        minSdk = 27
        targetSdk = 36
        versionCode = 2
        versionName = "0.0.0-dev.2"
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets["main"].java.srcDir("../android/bridge")
    externalNativeBuild {
        cmake {
            path = file("../native/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

dependencies {
    testImplementation(libs.junit)
}

kotlin {
    compilerOptions.jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_17)
}

// Bibliothèque Linux chargée par la JVM de test uniquement, hors des sources de l'APK.
val hostJni = layout.buildDirectory.dir("test-jni")
val ndkDirectory = androidComponents.sdkComponents.ndkDirectory
val buildTestBridge by tasks.registering(Exec::class) {
    workingDir(rootDir)
    commandLine(
        "tools/build-test-bridge.sh",
        ndkDirectory.get().asFile,
        System.getProperty("java.home"),
        hostJni.get().asFile,
    )
}

tasks.withType<Test>().configureEach {
    dependsOn(buildTestBridge)
    inputs.file(hostJni.map { it.file("libraven.so") })
    jvmArgs("-Xcheck:jni", "-Djava.library.path=${hostJni.get().asFile}")
}
