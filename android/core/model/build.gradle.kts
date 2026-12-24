plugins {
    alias(libs.plugins.android.library)
}
android {
    namespace = "app.nanogram.messenger.core.model"
    compileSdk = 37
    compileSdkMinor = 2
    defaultConfig { minSdk = 31 }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_21
        targetCompatibility = JavaVersion.VERSION_21
    }
}
dependencies {
    implementation(libs.kotlinx.coroutines)
}
