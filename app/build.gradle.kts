plugins {
    alias(libs.plugins.android)
    alias(libs.plugins.kotlin)
    alias(libs.plugins.composeCompiler)
}

val withCorvusCore = providers.gradleProperty("withCorvusCore").orElse("true").get().toBooleanStrict()

android {
    namespace = "io.github.corvussoftware.corvusretro"
    compileSdk = 36
    buildFeatures {
        buildConfig = true
        compose = true
        prefab = withCorvusCore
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
        buildConfigField("boolean", "HAS_CGB", withCorvusCore.toString())
        externalNativeBuild.cmake.arguments += "-DCR_CORVUSCORE=${if (withCorvusCore) "ON" else "OFF"}"
        if (withCorvusCore) externalNativeBuild.cmake.arguments += "-DANDROID_STL=c++_shared"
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
    if (withCorvusCore) implementation(libs.oboe)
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
    inputs.file(hostJni.map { it.file("libcorvusretro.so") })
    jvmArgs("-Xcheck:jni", "-Djava.library.path=${hostJni.get().asFile}")
}
