# Lou Music para Android

## Probar el APK

Instala `build/lou-android-debug.apk` desde la raíz del proyecto. Requiere Android 8.0 o posterior. En Lou, entra en **Biblioteca** o **Ajustes** para elegir archivos de audio o conceder acceso a la biblioteca del dispositivo.

La versión de prueba incluye búsqueda local, favoritos, creación de playlists, reproducción aleatoria desde una playlist y controles de reproducción en segundo plano. Las herramientas de conversión y descarga del escritorio todavía no están disponibles en Android.

El APK inicial no incluye el SDK de Discord. Su pantalla de ajustes lo indica.

## Compilar sin Discord

Abre esta carpeta en Android Studio o usa el wrapper con JDK 21, Android SDK Platform 35 y Build Tools 35.

```sh
cd apps/android
./gradlew assembleDebug
```

También se puede ejecutar `tools/build_android.sh` desde la raíz con `ANDROID_HOME` configurado. Este script genera el APK de prueba firmado con una clave de depuración local.

## Habilitar Discord

1. En el [portal de Discord](https://discord.com/developers/applications), crea o selecciona tu aplicación y habilita el Social SDK siguiendo la [guía oficial](https://docs.discord.com/developers/discord-social-sdk/getting-started/using-c%2B%2B).
2. Descarga el SDK oficial para C++ versión 1.10 o posterior. Coloca su AAR en `apps/android/libs/discord_partner_sdk.aar`.
3. Instala NDK y CMake 3.22.1 desde Android Studio. Compila con `./gradlew assembleDebug -PdiscordSdk=true` desde `apps/android`. Esta variante apunta a dispositivos ARM64.
4. Instala el APK de `build/outputs/apk/debug/`, abre Discord con tu cuenta iniciada y configura el Application ID en **Ajustes** de Lou.

Discord documenta la presencia sin vinculación de cuenta en Android con el Social SDK 1.10+. La app de Discord debe estar instalada y tener sesión iniciada. Consulta la [guía de presencia](https://docs.discord.com/developers/discord-social-sdk/development-guides/setting-rich-presence#rich-presence-without-authentication).

El puente nativo está preparado en `discord/` y `DiscordBridge.java`. La compilación con el SDK oficial y la presencia real quedan pendientes de verificar con el AAR de tu aplicación y un dispositivo Android.
