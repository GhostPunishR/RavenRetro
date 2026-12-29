plugins {
    alias(libs.plugins.android)
    alias(libs.plugins.kotlin)
    alias(libs.plugins.composeCompiler)
}

android {
    namespace = "io.github.ghostpunishr.ravenretro"
    compileSdk = 36
    buildFeatures {
        buildConfig = true
        compose = true
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }
    ndkVersion = "28.2.13676358"
    buildToolsVersion = "35.0.0"
    defaultConfig {
        applicationId = namespace
        testInstrumentationRunner = "androidx.test.runner.AndroidJUnitRunner"
        minSdk = 27
        targetSdk = 36
        versionCode = 4
        versionName = "0.2.0-dev.1"
        ndk { abiFilters += "arm64-v8a" }
    }
    sourceSets["main"].java.srcDirs(
        "../android/bridge", "../android/navigation", "../android/lifecycle",
        "../android/design-system", "../android/preferences",
        "../features/home", "../features/emulation", "../features/settings",
    )
    externalNativeBuild {
        cmake {
            path = file("../native/CMakeLists.txt")
            version = "3.22.1"
        }
    }
}

dependencies {
    implementation(libs.activity)
    implementation(libs.compose.ui)
    implementation(libs.material)
    implementation(libs.adaptive)
    implementation(libs.navigation)
    implementation(libs.lifecycle.compose)
    implementation(libs.lifecycle.vm)
    implementation(libs.datastore)
    implementation(libs.coroutines.android)
    testImplementation(libs.coroutines.test)
    testImplementation(libs.junit)
    androidTestImplementation(libs.android.runner)
    androidTestImplementation(libs.compose.test)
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
