pluginManagement {
    repositories {
        maven { url = uri("https://repo1.maven.org/maven2") }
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

rootProject.name = "DoomsdaySurvivorMobile"
include(":core")
include(":app")
