plugins {
    id("com.android.application")
    kotlin("android")
}

android {
    namespace = "com.doomsdaysurvivor.mobile"
    compileSdk = 34

    defaultConfig {
        applicationId = "com.doomsdaysurvivor.mobile"
        minSdk = 24
        targetSdk = 34
        versionCode = 200
        versionName = "2.0.0"
    }

    buildTypes {
        release {
            isMinifyEnabled = false
        }
    }

    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_17
        targetCompatibility = JavaVersion.VERSION_17
    }

    kotlinOptions {
        jvmTarget = "17"
    }

    androidResources {
        noCompress += listOf("jpg", "png", "txt", "json")
    }
}

dependencies {
    implementation(project(":core"))
}
