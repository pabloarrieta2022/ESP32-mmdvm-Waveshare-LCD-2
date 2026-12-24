# Publicar con GitHub Pages

El repositorio usa GitHub Pages con la rama `main` y la carpeta `/docs`. El instalador vive en `docs/index.html` y se abre por HTTPS en Chrome o Edge de escritorio.

Si Pages no se publica, revisá **Settings → Pages**, la rama y la carpeta de origen. En **Actions** podés consultar el resultado del despliegue.

## Archivos

| Ruta | Uso |
| --- | --- |
| `platformio.ini`, `src/`, `boards/` | Compilación del firmware Waveshare LCD-2 |
| `docs/index.html` | Instalador público |
| `docs/manifest.json` | Imagen para ESP32-S3 y dirección de escritura `0x0` |
| `docs/firmware/waveshare-lcd2-factory.bin` | Primera instalación por USB |
| `firmware/waveshare-lcd2-app.bin` | Actualización por el panel web del hotspot |
| `docs/codigo-fuente.zip` | Descarga de fuentes desde el instalador |
| `docs/Waveshare-LCD2-pines-MMDVM.png` | Imagen de cableado |

Para futuras versiones, actualizá juntos la imagen completa, el binario de aplicación, la versión del manifiesto y el ZIP de fuentes. Los pasos para compilar están en el README. El instalador solo necesita HTTPS y un navegador compatible con Web Serial.

[Documentación oficial de GitHub Pages](https://docs.github.com/es/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site)
