# Publicar la LCD-2 en GitHub

El firmware de esta beta consulta **pabloarrieta2022/ESP32-mmdvm-Waveshare-LCD-2**. Usá ese repositorio para que la actualización en línea encuentre los Releases. El instalador se sirve desde `docs/` y lleva su propia copia del firmware y de ESP Web Tools.

## Subir el código con GitHub Desktop

1. Extraé todo el ZIP antes de abrir GitHub Desktop. La carpeta **ESP32-mmdvm-Waveshare-LCD-2** es el proyecto. Dentro deben verse `README.md`, `src/`, `docs/` y `platformio.ini`.
2. Si el repositorio aún existe, clonalo con **File → Clone repository** y copiá el contenido de la carpeta del proyecto a la raíz del clon. Revisá y confirmá los cambios en la rama `main`. Cuando decidas publicarlos, usá **Push origin**.
3. Si el repositorio fue borrado y el nombre está disponible, creá un repositorio local con el nombre **ESP32-mmdvm-Waveshare-LCD-2**, copiá el contenido del proyecto en su raíz y confirmá los cambios en `main`. Cuando decidas publicarlo, usá **Publish repository** y desmarcá **Keep this code private**.

GitHub Desktop sube el commit completo, incluidos los archivos de `src/` y `docs/.nojekyll`. No hace falta usar **Upload files** ni subir un ZIP como sustituto de las carpetas.

## Habilitar el instalador

1. Con el código en la rama `main`, abrí **Settings → Pages**.
2. En **Build and deployment → Source**, elegí **Deploy from a branch**. Seleccioná la rama **main** y la carpeta **/docs**, y pulsá **Save**.
3. Cuando el despliegue termine, usá **Visit site**. El enlace previsto es [Instalador Waveshare LCD-2](https://pabloarrieta2022.github.io/ESP32-mmdvm-Waveshare-LCD-2/).
4. Si aparece un 404, comprobá que el archivo `docs/index.html` esté en `main` y revisá la última ejecución de **Pages build and deployment** en **Actions**. El instalador y ambos binarios se sirven por rutas relativas a `/ESP32-mmdvm-Waveshare-LCD-2/`.

[Documentación de GitHub Pages](https://docs.github.com/es/pages/getting-started-with-github-pages/configuring-a-publishing-source-for-your-github-pages-site)

## Preparar el Release

1. Abrí **Releases → Draft a new release**.
2. Seleccioná o creá el tag `v2026.12.25.4-beta` sobre el commit de `main` que contiene este código.
3. Usá el título **Waveshare LCD-2 · v2026.12.25.4-beta**. Pegá la descripción de `NOTAS-DEL-RELEASE.md`, incluida en la carpeta **Release-v2026.12.25.4-beta** del paquete.
4. Adjuntá `waveshare-lcd2-app.bin`, `waveshare-lcd2-factory.bin` y `SHA256SUMS.txt`. El actualizador del hotspot busca el nombre exacto `waveshare-lcd2-app.bin`.
5. Marcá **This is a pre-release**. Podés dejarlo en **Save draft** hasta que quieras anunciarlo. Solo después de publicarlo aparecerá en el canal **Beta** del hotspot.

[Documentación de GitHub Releases](https://docs.github.com/es/repositories/releasing-projects-on-github/managing-releases-in-a-repository)

## Mantener las versiones

Para la siguiente versión, compilá con `CE_VERSION` igual al nuevo tag. Actualizá ambos binarios, el enlace y la versión de la portada, el parámetro `v` del manifiesto y el ZIP de fuentes. Conservá el nombre del binario de actualización para que el hotspot lo detecte. Las versiones estables van con un tag sin `-beta` y se publican como Releases normales.
