# Sistema de Lectura de Medidor PM5340 con ESP32-S3 ETH

Este proyecto implementa un sistema para la lectura y monitoreo de un medidor de potencia PM5340 utilizando una placa ESP32-S3 ETH de Waveshare con módulo Ethernet W5500 integrado. El sistema recopila datos eléctricos del medidor a través de Modbus TCP y los envía a un broker MQTT para su monitorización remota.

## Características Principales

- **Comunicación dual**: Soporte para conexión Ethernet (principal) con fallback a WiFi (secundaria)
- **Lectura de medidor PM5340**: Adquisición de datos eléctricos mediante protocolo Modbus TCP
- **Transmisión MQTT**: Envío de datos en formato JSON a un broker MQTT
- **Autorecuperación**: Reintentos automáticos en caso de pérdida de conexión
- **Monitorización en tiempo real**: Visualización de datos en el monitor serial

## Parámetros Medidos

El sistema registra y transmite los siguientes parámetros eléctricos:

- **Tensiones**: Fase-Neutro y Fase-Fase
- **Corrientes**: Por fase, neutro y promedio
- **Potencias**: Activa, reactiva y aparente
- **Factor de Potencia**: Total y por fase
- **Frecuencia**: De la red eléctrica
- **Energía**: Activa entregada y recibida

## Estructura del Proyecto

### Archivos Principales

- **`main.cpp`**: Programa principal que gestiona la conexión, lecturas y envío de datos
- **`W5500Manager_ESP32S3.h/cpp`**: Clase para gestionar el módulo Ethernet W5500
- **`config_ESP32S3.h`**: Archivo de configuración con definiciones de pines y registros Modbus

### Hardware Compatible

- **Placa**: ESP32-S3 ETH de Waveshare (con ESP32-S3R8)
- **Ethernet**: Chip W5500 integrado en la placa
- **Medidor**: PM5340 accesible en la red local

## Configuración

### Configuración de Red

```cpp
// Ethernet
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 4, 100);      // IP del ESP32-S3
IPAddress gateway(192, 168, 4, 1);   // Gateway
IPAddress subnet(255, 255, 255, 0);  // Máscara de subred

// WiFi (como fallback)
#define WIFI_SSID "DINNLAB"
#define WIFI_PASSWORD "dinn1122"
```

### Configuración MQTT

```cpp
#define MQTT_SERVER   "broker.emqx.io"
#define MQTT_PORT     1883
#define MQTT_TOPIC    "pm5340/lora"
#define MQTT_STATUS_TOPIC "pm5340/status"
#define MQTT_CLIENT_ID "nodo_esp32s3_pm5340"
```

### Conexión al Medidor PM5340

```cpp
// Dirección IP del medidor
#define PM5340_IP 192, 168, 4, 30
#define PM5340_PORT 502
#define PM5340_SLAVE_ID 255
```

## Funcionamiento

1. **Inicialización**:
   - Se intenta conectar primero al W5500 (Ethernet)
   - Si falla, se intenta conectar por WiFi como respaldo
   - Configura la conexión MQTT

2. **Bucle Principal**:
   - Maneja reconexiones MQTT si es necesario
   - Lee datos del medidor PM5340 en intervalos regulares (por defecto cada 5 segundos)
   - Imprime los datos en el monitor serial
   - Envía los datos al broker MQTT si la conexión está activa

3. **Manejo de Errores**:
   - Reintentos automáticos de conexión MQTT
   - Monitoreo del estado de la conexión Ethernet
   - Indicación visual mediante LED de estado

## Formato de los Datos MQTT

Los datos se envían en formato JSON con la siguiente estructura:

```json
{
  "voltage": {
    "a_n": 220.5,
    "b_n": 221.3,
    "c_n": 219.8
  },
  "current": {
    "a": 10.23,
    "b": 11.05,
    "c": 9.87,
    "n": 0.54,
    "avg": 10.38
  },
  "power": {
    "active": 6750.5,
    "reactive": 1230.8,
    "apparent": 6890.3
  },
  "pf": {
    "total": 0.98,
    "a": 0.97,
    "b": 0.99,
    "c": 0.98
  },
  "frequency": 50.02,
  "energy": {
    "active_delivered": 12345.6,
    "active_received": 0.0
  },
  "device_id": "nodo_esp32s3_pm5340",
  "timestamp": 1234567890,
  "connection": "ethernet"
}
```

## Conexiones Hardware

### Pines del W5500 en ESP32-S3

| Función | Pin ESP32-S3 |
|---------|--------------|
| MISO    | GPIO12       |
| MOSI    | GPIO11       |
| SCLK    | GPIO13       |
| CS      | GPIO14       |
| RST     | GPIO9        |
| INT     | GPIO10       |
| LED     | GPIO47       |

## Configuración del Proyecto

El proyecto está configurado para la placa ESP32-S3-DevKitC-1 utilizando PlatformIO:

```ini
[env:esp32-s3-devkitc-1]
platform = espressif32@^5.4.0
board = esp32-s3-devkitc-1
framework = arduino
lib_deps =
  ModbusMaster
  bblanchon/ArduinoJson@^6.21.3
  knolleary/PubSubClient@^2.8
  arduino-libraries/Ethernet
monitor_speed = 115200
upload_speed = 921600
build_flags = 
  -DARDUINO_USB_MODE=1
  -DARDUINO_USB_CDC_ON_BOOT=1
board_build.partitions = huge_app.csv
build_unflags = -flto
```

## Personalización

Para adaptar este código a tus necesidades:

1. Modifica las credenciales WiFi en `config_ESP32S3.h`
2. Ajusta la configuración IP del dispositivo y del medidor PM5340
3. Cambia el servidor MQTT y los tópicos según tu infraestructura
4. Ajusta los intervalos de lectura y reconexión si es necesario

## Solución de Problemas

- **No se detecta el W5500**: Verifica las conexiones físicas y los pines definidos
- **No se conecta al medidor PM5340**: Comprueba la dirección IP y que el medidor esté en la misma red
- **Errores de compilación**: Si aparecen errores relacionados con LTO, asegúrate de que la línea `build_unflags = -flto` esté presente en platformio.ini
- **Errores de lectura Modbus**: Verifica que los registros estén correctamente definidos según tu modelo específico de PM5340

## Requisitos de Software

- PlatformIO o Arduino IDE con soporte para ESP32-S3
- Bibliotecas:
  - ModbusMaster
  - ArduinoJson
  - PubSubClient
  - Ethernet

## Notas Adicionales

Este proyecto está optimizado para la lectura continua y monitoreo remoto de parámetros eléctricos. Es ideal para sistemas de monitoreo energético, donde se requiere un seguimiento constante de los parámetros de la red eléctrica en tiempo real.
