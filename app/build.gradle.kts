plugins {
    alias(libs.plugins.android)
    alias(libs.plugins.kotlin)
    alias(libs.plugins.composeCompiler)
}

val withHybride = providers.gradleProperty("withHybride").orElse("true").get().toBooleanStrict()

android {
    namespace = "io.github.ghostpunishr.ravenretro"
    compileSdk = 36
    buildFeatures {
        buildConfig = true
        compose = true
        prefab = withHybride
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
        versionCode = 5
        versionName = "0.3.0-dev.1"
        ndk { abiFilters += "arm64-v8a" }
        buildConfigField("boolean", "HAS_CGB", withHybride.toString())
        externalNativeBuild.cmake.arguments += "-DRR_HYBRIDE=${if (withHybride) "ON" else "OFF"}"
        if (withHybride) externalNativeBuild.cmake.arguments += "-DANDROID_STL=c++_shared"
    }
    sourceSets["main"].java.srcDirs(
        "../android/bridge", "../android/navigation", "../android/lifecycle",
        "../android/design-system", "../android/preferences",
        "../android/input", "../android/storage",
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
    if (withHybride) implementation(libs.oboe)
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
