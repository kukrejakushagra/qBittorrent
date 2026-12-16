plugins {
    alias(libs.plugins.android.application)
    alias(libs.plugins.kotlin.compose)
    alias(libs.plugins.roborazzi)
}

// The Android app has the same version as the desktop app.
val storrentVersion: String = run {
    val header = rootProject.file("../src/gui/minimal/storrentversion.h").readText()
    Regex("""#define STORRENT_VERSION "([0-9.]+)"""").find(header)?.groupValues?.get(1) ?: "0.0.0"
}
val storrentVersionCode: Int = storrentVersion.split('.').map { it.toInt() }
    .let { (major, minor, patch) -> (major * 10000) + (minor * 100) + patch }

android {
    namespace = "io.github.kukrejakushagra.storrent"
    compileSdk {
        version = release(37) {
            minorApiLevel = 2
        }
    }

    defaultConfig {
        applicationId = "io.github.kukrejakushagra.storrent"
        minSdk = 28
        targetSdk = 37
        versionCode = storrentVersionCode
        versionName = storrentVersion
    }

    buildFeatures {
        compose = true
        buildConfig = true
    }

    splits {
        abi {
            isEnable = true
            reset()
            include("arm64-v8a", "armeabi-v7a", "x86_64")
            isUniversalApk = true
        }
    }

    testOptions {
        unitTests {
            isIncludeAndroidResources = true
        }
    }

    val releaseKeystore = providers.environmentVariable("STORRENT_KEYSTORE").orNull
    signingConfigs {
        if (releaseKeystore != null) {
            create("release") {
                storeFile = file(releaseKeystore)
                storePassword = providers.environmentVariable("STORRENT_KEYSTORE_PASSWORD").get()
                keyAlias = providers.environmentVariable("STORRENT_KEY_ALIAS").get()
                keyPassword = providers.environmentVariable("STORRENT_KEY_PASSWORD").get()
            }
        }
    }

    buildTypes {
        release {
            isMinifyEnabled = true
            isShrinkResources = true
            proguardFiles(getDefaultProguardFile("proguard-android-optimize.txt"), "proguard-rules.pro")
            // Without a release key (for example in a local build) the release APK is signed with the debug key.
            signingConfig = if (releaseKeystore != null) signingConfigs.getByName("release") else signingConfigs.getByName("debug")
        }
    }

    packaging {
        jniLibs {
            useLegacyPackaging = false
        }
    }
}

kotlin {
    jvmToolchain(21)
}

dependencies {
    implementation(libs.androidx.core.ktx)
    implementation(libs.androidx.activity.compose)
    implementation(platform(libs.compose.bom))
    implementation(libs.compose.ui)
    implementation(libs.compose.material3)
    implementation(libs.compose.ui.tooling.preview)
    implementation(libs.libtorrent4j)
    implementation(libs.libtorrent4j.arm)
    implementation(libs.libtorrent4j.arm64)
    implementation(libs.libtorrent4j.x64)

    testImplementation(libs.junit)
    testImplementation(libs.androidx.test.junit)
    testImplementation(libs.robolectric)
    // The desktop build of the engine, so engine tests run on the JVM (Linux x86_64).
    testImplementation(libs.libtorrent4j.linux)
    testImplementation(platform(libs.compose.bom))
    testImplementation(libs.compose.ui.test.junit4)
    testImplementation(libs.roborazzi)
    testImplementation(libs.roborazzi.compose)
    testImplementation(libs.roborazzi.junit.rule)
    debugImplementation(libs.compose.ui.test.manifest)
}

roborazzi {
    outputDir.set(file("src/test/screenshots"))
}
