plugins {
    alias(libs.plugins.android.library)
}
android {
    namespace = "app.nanogram.messenger.core.network"
    compileSdk = 37
    compileSdkMinor = 2
    defaultConfig {
        minSdk = 31
        buildConfigField("String", "BASE_URL", "\"${project.findProperty("nanogram.baseUrl") ?: "http://10.0.2.2:8080"}\"")
    }
    compileOptions {
        sourceCompatibility = JavaVersion.VERSION_21
        targetCompatibility = JavaVersion.VERSION_21
    }
    buildFeatures { buildConfig = true }
}
kotlin { compilerOptions { jvmTarget.set(org.jetbrains.kotlin.gradle.dsl.JvmTarget.JVM_21) } }
dependencies {
    implementation(project(":core:model"))
    implementation(libs.okhttp)
    implementation(libs.kotlinx.coroutines)
}
