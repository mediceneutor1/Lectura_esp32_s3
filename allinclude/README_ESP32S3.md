# Adaptación para ESP32-S3 ETH Waveshare con W5500

Este proyecto es una adaptación del código original "NODO UNICO" para la placa ESP32-S3 ETH de Waveshare que integra un chip Ethernet W5500.

## Características de la placa ESP32-S3 ETH

- **Procesador**: ESP32-S3R8 con procesador dual core Xtensa 32-bit LX7, capaz de funcionar a 240 MHz
- **Memoria**: 512KB SRAM, 384KB ROM, 8MB PSRAM y 16MB Flash
- **Comunicación inalámbrica**: WiFi 2.4GHz y Bluetooth 5 (LE)
- **Ethernet**: Chip W5500 con puerto de red 10/100Mbps mediante interfaz SPI
- **Otras características**: Ranura para tarjeta TF, puerto USB Type-C, interfaz para cámara

## Archivos adaptados

1. **`W5500Manager_ESP32S3.h` y `W5500Manager_ESP32S3.cpp`**:
   - Gestor del módulo W5500 adaptado para la ESP32-S3
   - Configuración de pines específica para la placa Waveshare
   - Funciones de inicialización y control del Ethernet

2. **`config_ESP32S3.h`**:
   - Configuración específica para la ESP32-S3
   - Definición de pines para el W5500
   - Registros Modbus para comunicación con PM5340

3. **`main_ESP32S3.cpp`**:
   - Programa principal adaptado para ESP32-S3
   - Soporte para comunicación Ethernet con W5500
   - Fallback a WiFi si Ethernet falla
   - Lectura de mediciones del medidor PM5340 por Modbus TCP
   - Envío de datos por MQTT

4. **`platformio_ESP32S3.ini`**:
   - Configuración de PlatformIO para ESP32-S3
   - Deshabilitación de LTO para evitar problemas de compilación
   - Configuración USB CDC para comunicación serial

## Conexiones de hardware W5500

En la placa ESP32-S3 ETH de Waveshare, el chip W5500 está conectado de la siguiente manera:

| Función | Pin ESP32-S3 |
|---------|--------------|
| MISO    | GPIO12       |
| MOSI    | GPIO11       |
| SCLK    | GPIO13       |
| CS      | GPIO14       |
| RST     | GPIO9        |
| INT     | GPIO10       |

## Cómo usar este código

1. Renombra `platformio_ESP32S3.ini` a `platformio.ini` para usar la configuración de ESP32-S3

2. Compila y carga el código en tu ESP32-S3 ETH:
   ```
   pio run -t upload
   ```

3. Abre el monitor serial para ver los mensajes de depuración:
   ```
   pio device monitor
   ```

## Características principales

- Inicialización automática del W5500 usando los pines correctos para ESP32-S3
- Lectura de mediciones del medidor PM5340 por Modbus TCP
- Envío de datos a través de MQTT
- Capacidad de fallback a WiFi si la conexión Ethernet falla
- LED de estado para indicar el estado de la conexión

## Solución de problemas

- Si el W5500 no se inicializa correctamente, verifica las conexiones físicas
- Verifica que los pines definidos en `config_ESP32S3.h` coincidan con tu placa
- Si hay errores de compilación, prueba añadir `-fno-lto` a las banderas de compilación
- Para problemas de comunicación con el PM5340, revisa la configuración IP y los registros Modbus
