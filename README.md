# Lou Music

Reproductor de escritorio en C++20, Qt 6 Quick y QML. La aplicación está compilada y probada en Kali Linux.

## Funciones disponibles

- Interfaz roja y negra con el emblema proporcionado y el icono secundario `<$`.
- Reproducción mediante Qt Multimedia, cola, aleatorio, repetición, volumen, posición y selección de salida.
- Recuperación de la última canción y posición local.
- Biblioteca SQLite con importación de archivos y carpetas en segundo plano.
- Metadatos y portadas incrustadas mediante TagLib 2. Detección de copias de archivos por contenido.
- Búsqueda, filtros de artista y álbum, y orden por fecha, nombre o duración.
- Playlists editables con creación, cambio de nombre, eliminación, orden y favoritos.
- Historial persistente y recomendaciones diarias mediante rotación de la biblioteca local.
- MediaImporter guarda enlaces y descarga archivos directos. También admite vídeos individuales de YouTube mediante `yt-dlp`, con selección de formato y carpeta. Los enlaces de canciones de Spotify se resuelven mediante sus metadatos públicos y buscan una versión coincidente en YouTube. La grabación puede diferir de la de Spotify. Usa FFmpeg para convertir audio y combinar vídeo. La biblioteca recibe automáticamente los formatos de audio.
- Lou busca `yt-dlp` en `build/yt-dlp-env/bin` o en el PATH. Para YouTube se necesita una versión compatible de `yt-dlp`, FFmpeg y un entorno JavaScript compatible. La instalación local de desarrollo se puede crear con los comandos siguientes. Desde **Importar medio → Convertir archivo local** se puede extraer audio de un vídeo autorizado o convertir a un formato elegido. El audio resultante se añade a la biblioteca.
- Discord Rich Presence opcional. Se configura en **Configuración** con el Application ID y, opcionalmente, una clave de imagen registrada en Discord. Requiere el cliente de Discord en ejecución. La presencia se activa únicamente al marcar la opción.

Las canciones y playlists iniciales de muestra se distinguen de los archivos locales. Las muestras visuales carecen de audio.

## Nube

El modelo PostgreSQL inicial está en `database/001_lou_cloud.sql`. La aplicación de escritorio aún no incluye la integración de cuentas ni la sincronización con Supabase. El SQL aplicado en el panel no activa esa integración automáticamente. Antes de usar cuentas reales quedan pendientes la integración y la configuración de acceso correspondiente.

Los archivos de audio permanecen en el dispositivo.

```sh
python3 -m venv build/yt-dlp-env
build/yt-dlp-env/bin/python -m pip install 'yt-dlp[default]'
```

## Compilar en Kali

Se necesitan CMake 3.21+, Ninja, un compilador C++20, Qt 6.4+ con Quick, Quick Controls 2, Multimedia, SQL, Network y Concurrent, y TagLib 2. Los módulos QML y los complementos SQLite y SVG deben estar disponibles al ejecutar. Google Test se requiere para las pruebas.

```sh
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/lou
```

Para generar el paquete Debian en Kali:

```sh
cd build
cpack -G DEB
```

El paquete se genera en el directorio de compilación. Las dependencias del paquete corresponden a la distribución donde se construye.

## Configurar Discord en Linux

1. Abre el [portal de desarrolladores de Discord](https://discord.com/developers/applications) y crea una aplicación llamada Lou Music.
2. Copia el **Application ID** de General Information. No necesitas el token del bot ni el Client Secret.
3. En Lou, abre **Configuración**, pega el ID, marca **Mostrar mi actividad en Discord** y guarda.
4. Reproduce un archivo de audio local con Discord abierto. Las muestras visuales no tienen audio.

Puedes subir el emblema a Rich Presence → Art Assets y escribir su clave en Lou. La prueba automatizada verifica el intercambio con un cliente local simulado. La presencia real depende de tu aplicación y cuenta de Discord.

## Android

El proyecto nativo está en [apps/android](apps/android/README.md). Se genera un APK de prueba para Android 8 o posterior. Incluye biblioteca de audio del dispositivo, importación de archivos, favoritos, playlists y reproducción en segundo plano. La versión móvil aún no incluye todas las herramientas de escritorio.

El APK de prueba `build/lou-android-debug.apk` se compila sin el SDK de Discord. Para habilitar Rich Presence móvil hay que incorporar el Social SDK oficial desde el portal de desarrolladores y recompilar. Los pasos están en la guía de Android.

## Windows

CMake admite la compilación con un kit Qt y MSVC compatibles. Se necesitan también TagLib 2 y Google Test para compilar las pruebas. La compilación y el instalador de Windows siguen pendientes de verificación en Windows.

## Pruebas y estructura

- `src/LibraryStore.*` administra SQLite y su versión de esquema.
- `src/AudioMetadata.*` lee etiquetas y portadas.
- `src/PlayerController.*` coordina la biblioteca y la reproducción.
- `src/MediaImporter.*` administra enlaces y descargas autorizadas.
- `src/DiscordPresence.*` comunica la actividad al cliente local de Discord.
- `ui` contiene las vistas QML y los recursos visuales.
- `tests` contiene pruebas de Google Test.
- `packaging` contiene la entrada del menú de aplicaciones y el icono de Linux.
- Las pruebas generan una melodía original en `build/test-fixtures`.

La presencia real de Discord y la instalación del paquete requieren pruebas con sus respectivos entornos.
