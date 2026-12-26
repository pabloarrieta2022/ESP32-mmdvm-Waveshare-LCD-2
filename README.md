# ESP32 MMDVM Hotspot CE para Waveshare LCD‑2

Adaptación para la **Waveshare ESP32-S3-Touch-LCD-2** de 2 pulgadas (también comercializada con carcasa como LCD-2-C). Usa el ESP32-S3R8 con 16 MB de flash y 8 MB de PSRAM, el ST7789 horizontal de **320 × 240** y el táctil capacitivo CST816D.

Parte de [ESP32 MMDVM Hotspot Community Edition](https://github.com/fernandofatech/esp32-mmdvm-hotspot-ce) de Fernando Fatech (PU2TQF), revisión `e29fb00d86df1f9e716eb52ebdb2722116610487`. El firmware original es de [PD2EMC y PD8JO](https://github.com/javastraat/esp32_mmdvm_hotspot). Aplican la [licencia original](LICENSE) y los [avisos de terceros](THIRD_PARTY_NOTICES.md).

## Instalar o actualizar

| Tu placa | Qué usar |
| --- | --- |
| Primera instalación | [Instalador web por USB](https://pabloarrieta2022.github.io/ESP32-mmdvm-Waveshare-LCD-2/) en Chrome o Edge de escritorio. |
| LCD-2 ya configurada con esta adaptación | Cargá `waveshare-lcd2-app.bin` desde **System → Firmware → Other update options → Upload File**. Esta vía conserva la configuración. |

La primera instalación con GitHub Pages carga `v1.00`. El instalador web usa Web Serial y funciona desde HTTPS. Para actualizar desde el panel, el binario está en [firmware/waveshare-lcd2-app.bin](firmware/waveshare-lcd2-app.bin) y en [GitHub Releases](https://github.com/pabloarrieta2022/ESP32-mmdvm-Waveshare-LCD-2/releases) cuando se publica la versión.

[Guía para publicar el repositorio y el instalador](PUBLICAR-EN-GITHUB.md).

### Probar Update 1.01

Instalá primero **1.00**. En **System → Firmware**, elegí el canal **Pruebas** y pulsá **Check now**. Cuando aparezca **v1.01**, usá **Install the update and restart**. Si ya estás en una compilación antigua con la fecha en el número de versión, cargá 1.00 una vez con **Upload File** para adoptar la numeración nueva y conservar los ajustes.

## Pantalla y controles

La interfaz es horizontal. Las pantallas del hotspot usan la zona superior de 320 × 170 y los 70 píxeles inferiores se dedican a controles táctiles grandes. El menú mantiene el acceso a Wi-Fi, modos, reflectores, talkgroups, perfiles, brillo, orientación e idioma. Las pantallas de llamadas, mapa, estado y actividad de la versión base usan el mismo área de contenido.

| Control | Acción |
| --- | --- |
| **‹ / ›** | Cambiar de página o mover la selección. Mantener para repetir. |
| **OK** | Seleccionar. Mantener para volver. |
| **MENÚ / Atrás** | Abrir el menú desde cualquier página o retroceder un nivel. |
| Tocar una fila del menú | Enfocar la fila visible. Confirmar con **OK** o tocar la fila seleccionada. |
| Deslizar horizontalmente sobre una página | Cambiar de página. |
| Deslizar hacia arriba o abajo en un menú | Avanzar o retroceder en la selección. |
| Girar el encoder externo | Mover selección o cambiar de página. |
| Pulsar el encoder externo | Seleccionar. Mantener aproximadamente un segundo para volver. |

El teclado en LCD se opera con las flechas y **OK** para elegir caracteres. La primera interacción con la pantalla apagada solo la despierta. Para cambiar de idioma, abrí **MENU → Language → Español**. El panel web conserva sus controles y la captura de la zona superior de la pantalla.

Las flechas junto a la batería muestran actividad de la interfaz Wi-Fi. La flecha verde sube con datos enviados y la roja baja con datos recibidos, tanto al usar una red guardada como al configurar por el punto de acceso del hotspot. Podés probarlas abriendo el panel web con la radio en reposo. La indicación **TX/RX** sigue mostrando la dirección de la llamada.

## Actualizaciones en línea

En **System → Firmware**, el origen figura como **Waveshare LCD-2 GitHub Releases**. El canal **Estable** muestra la última versión estable compatible. **Pruebas** incluye las actualizaciones de prueba y las versiones estables. El historial permite elegir una versión compatible anterior.

El firmware consulta el catálogo de [GitHub Releases](https://github.com/pabloarrieta2022/ESP32-mmdvm-Waveshare-LCD-2/releases). Para que aparezca una versión, el Release debe ser público y llevar el archivo `waveshare-lcd2-app.bin` como adjunto. La versión compilada debe coincidir con el tag, por ejemplo `v1.00` para el Release estable y `v1.01` para Update 1.01 en el canal Pruebas. El archivo `waveshare-lcd2-factory.bin` se usa para la primera carga. Si todavía no hay Releases públicos compatibles, podés seguir cargando el binario de aplicación desde **Upload File**.

## Sensores integrados

La página **Sensores** del LCD muestra la tensión **VBAT** y el acelerómetro y giroscopio del **QMI8658**, con los ejes X/Y/Z en **g** y **°/s**. En **Sistema → Hardware**, las tarjetas **Batería**, **Sensor de movimiento** y **Diagnóstico** muestran las lecturas, la señal Wi-Fi y la memoria libre. La API de lectura es `GET /api/lcd2-sensors`.

La medición usa GPIO5 y el divisor resistivo de 200 kΩ / 100 kΩ de la placa. La pantalla principal muestra arriba a la derecha el porcentaje estimado según la tensión. **Sensores** muestra tensión y porcentaje junto con el acelerómetro y giroscopio. El QMI8658 comparte el bus I²C del táctil en GPIO48/GPIO47. El porcentaje es orientativo y puede variar durante la carga o con cambios de consumo.

### Calibrar batería

1. Usá la LCD-2 alimentada por la batería, con USB desconectado y el módem sin transmitir.
2. Medí con un multímetro la tensión en los bornes de la batería conectada y abrí **Menú → Calibrar batería**.
3. Ajustá **Referencia** al valor medido con las flechas y pulsá **OK**. El ajuste se guarda en la placa y se aplica también al voltaje del panel web. El margen de calibración es de ±0,25 V y cada paso es de 0,01 V.

Desde el navegador, abrí **Sistema → Hardware → Batería → Calibrar batería**, ingresá el valor del multímetro y pulsá **Guardar calibración**. El ajuste es el mismo que usa el menú del LCD. Desconectá el USB antes de medir, incluso si lo usás con un cargador de pared.

### Bandera del operador

La pantalla principal reserva un espacio bajo el talkgroup o reflector para la bandera del operador. Se obtiene del país asociado a la llamada o del prefijo del indicativo cuando el país no está en la base. La bandera acompaña la llamada activa y al último operador escuchado. Si el indicativo o el país no se pueden identificar, ese espacio queda libre.

### Wi-Fi desde el celular

- **Menú → Wi-Fi con el celular** abre la red temporal de configuración. Usá el primer QR para unirte y la flecha derecha para ver el QR de la página. La red queda activa durante 10 minutos y se extiende de a un minuto mientras haya un equipo conectado. También podés cerrarla con la tercera opción.
- Si el hotspot ya está configurado, el portal abre la página Wi-Fi. **Connect now** prueba una red sin reiniciar y guarda los datos cuando se conecta. **Save and leave setup** guarda y cierra la red de configuración para que el hotspot pruebe sus redes guardadas. Sirve si después vas a activar el punto de acceso del mismo celular.
- En la configuración inicial, el asistente permite buscar redes, elegir el SSID y guardar la contraseña. El reinicio aplica el resto de la configuración inicial y las credenciales de Wi-Fi.

## Cableado

![Waveshare LCD-2 vista de atrás con los cuatro pines para el MMDVM](docs/Waveshare-LCD2-pines-MMDVM.png)

Usá un MMDVM_HS/JumboSPOT con UART de **3,3 V**. Los números de la tabla corresponden a GPIO de la Waveshare y las señales TX y RX se cruzan.

| Waveshare LCD‑2 | Conectar a | Uso |
| --- | --- | --- |
| GPIO44 (RX del ESP32) | TX del MMDVM | UART, 115200 por defecto |
| GPIO43 (TX del ESP32) | RX del MMDVM | UART |
| GND | GND del MMDVM | Masa común, también con fuente externa |
| Alimentación de 3,3 V adecuada al módem | VCC de 3,3 V del MMDVM | Confirmar tensión y consumo del módulo. Si usás fuente externa, uní las masas. |
| GPIO6 | A o CLK del encoder | Opcional |
| GPIO7 | B o DT del encoder | Opcional |
| GPIO4 | SW del encoder | Opcional, pulsador a GND |
| GND | Común del encoder | Opcional. En un módulo activo usar 3,3 V. |
| GPIO16 | STM32 BOOT0 | Opcional. Habilitar junto con RESET desde Modem Settings. |
| GPIO21 | STM32 NRST/RESET | Opcional. Habilitar junto con BOOT0 desde Modem Settings. |

![Vista trasera de la Waveshare LCD-2 con las conexiones del encoder](docs/Waveshare-LCD2-pines-Encoder.png)

Con cuatro hilos seleccioná **Waveshare LCD-2 + MMDVM HS (UART)**. BOOT0 y RESET solo se usan con el segundo perfil y el cableado correspondiente. La cámara debe quedar desconectada si se usa el encoder o las líneas de control del módem, porque su conector comparte esos GPIO.

El USB-C se usa para flashear y para el monitor serie. El firmware deja GPIO0 como BOOT del ESP32. La pantalla se inicializa por software siguiendo el ejemplo de Waveshare, porque su línea física LCD_RST está asociada a BOOT en el esquema.

| Periférico integrado | Señales |
| --- | --- |
| ST7789 | SCK 39, MOSI 38, DC 42, CS 45, luz de fondo 1 |
| CST816D | SDA 48, SCL 47, dirección I²C 0x15 |
| microSD | Comparte SCK y MOSI con el LCD, MISO 40 y CS 41 |
| USB nativo | GPIO19 y GPIO20 |

Fuente de pines, esquemas V1/V2 y demos: [Waveshare Resources](https://docs.waveshare.com/ESP32-S3-Touch-LCD-2/Resources-And-Documents).

## Compilar y cargar en Windows

Instalá Python y Git para Windows. Abrí PowerShell dentro de la carpeta que contiene `platformio.ini`:

```powershell
py -m pip install -U platformio
$env:PLATFORMIO_SETTING_ENABLE_TELEMETRY = "false"
py -m platformio run -e waveshare-lcd2
py -m platformio device list
py -m platformio run -e waveshare-lcd2 -t upload --upload-port COM20
py -m platformio device monitor --port COM20 --baud 115200
```

Reemplazá `COM20` por el puerto que corresponda. La primera instalación por USB escribe también la tabla de particiones de este perfil. Si no aparece un puerto de descarga, mantené **BOOT** presionado, pulsá **RESET**, soltá **BOOT** y volvé a listar los puertos. Guardá la configuración anterior antes de instalar si la placa tenía otro firmware.

### Usar el binario incluido

Para instalar por primera vez sin compilar, grabá la imagen completa por USB en `0x0`. Esta imagen reemplaza los datos de configuración del área NVS. Hacé una copia antes de usarla sobre una placa ya configurada.

```powershell
py -m pip install -U esptool
py -m esptool --chip esp32s3 --port COM20 write-flash 0x0 .\docs\firmware\waveshare-lcd2-factory.bin
```

Para actualizar esta adaptación desde su panel web, usá `firmware/waveshare-lcd2-app.bin` en **System → Firmware → Other update options → Upload File**. Si compilás el proyecto, el binario de aplicación queda en `.pio/build/waveshare-lcd2/firmware.bin`. La carga manual web verifica la marca de esta placa. El actualizador en línea busca el archivo `waveshare-lcd2-app.bin` si se publica una versión compatible.

## Comprobación en el equipo

Se verificaron la compilación ESP32-S3, las pruebas del proyecto en PC y el catálogo de actualizaciones con datos simulados. La actividad Wi-Fi en pantalla y la descarga de un Release público quedan pendientes de probar en la placa.

1. Arrancar por USB y confirmar imagen completa, colores, barras y respuesta en las cuatro esquinas. Probar también **Rotate 180°**.
2. Abrir el menú, recorrer Wi-Fi y un directorio de reflectores, y comprobar retorno y selección con el táctil y, si está instalado, con el encoder.
3. Conectar el módem y verificar que el panel web o el monitor serie muestran su versión. Probar enlace y audio DMR y YSF y verificar la bandera debajo del talkgroup o reflector con indicativos de dos países.
4. Alimentar desde batería. Desde **Hardware → Batería → Calibrar batería**, comparar el voltaje con el multímetro, guardar la calibración, reiniciar y confirmar en la web y en el LCD que se conserva. Verificar que los seis ejes del IMU responden y que el panel web conserva sus lecturas.
5. Con Wi-Fi conectado, abrir **Wi-Fi con el celular**, escanear ambos QR y verificar que el hotspot mantiene la conexión original mientras el teléfono abre el panel. Probar **Connect now** con una contraseña incorrecta y luego con una válida, y verificar el cierre manual del AP.
6. Si usás microSD, comprobar montaje y acceso a archivos mientras se navega por la pantalla.

El perfil usa Wi-Fi y microSD. Las estadísticas del hotspot quedan desactivadas en instalaciones nuevas y se pueden activar desde el menú. La cámara queda fuera de esta adaptación. El proyecto conserva los avisos, créditos y funciones de radio de la Community Edition.
