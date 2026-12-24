pluginManagement {
    repositories {
        google()
        mavenCentral()
        gradlePluginPortal()
    }
}
dependencyResolutionManagement {
    repositoriesMode.set(RepositoriesMode.FAIL_ON_PROJECT_REPOS)
    repositories {
        google()
        mavenCentral()
    }
}
rootProject.name = "nanogram"
include(
    ":app",
    ":core:model",
    ":core:database",
    ":core:network",
    ":core:data",
    ":core:designsystem",
    ":core:testing",
    ":feature:auth",
    ":feature:chatlist",
    ":feature:chat",
    ":feature:compose",
    ":feature:profile",
    ":feature:search",
    ":feature:settings",
)
