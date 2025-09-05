#ifndef CONFIG_ESP32S3_H
#define CONFIG_ESP32S3_H

// ╔════════════════════════════════════════════════════════════╗
// ║       CONFIGURACIÓN PM5340 READER (ESP32-S3 + W5500)       ║
// ╚════════════════════════════════════════════════════════════╝

// Configuración de comunicación
#define SERIAL_BAUD 115200

// CAMBIAR ESTAS CONFIGURACIONES:
// WiFi (cambiar por tus datos reales)
#define WIFI_SSID "SmartLab"      // ⚠️  CAMBIAR: Nombre de tu WiFi
#define WIFI_PASSWORD "58486191"   // ⚠️  CAMBIAR: Contraseña de tu WiFi

// PM5340 (cambiar por la IP real de tu medidor)
#define PM5340_IP 192, 168, 1, 5     // ⚠️  CAMBIAR: IP de tu PM5340
#define PM5340_PORT 502               // Puerto Modbus TCP estándar
#define PM5340_SLAVE_ID 255           // ID del dispositivo esclavo

// Configuración de lecturas
#define READ_INTERVAL 30000           // Intervalo entre lecturas (30 segundos)

// ╔════════════════════════════════════════════════════════════╗
// ║                REGISTROS PM5340 CORREGIDOS                 ║
// ║  IMPORTANTE: Direcciones físicas = Documentación - 1       ║
// ╚════════════════════════════════════════════════════════════╝

// ⚡ TENSIONES - Línea a Neutro
#define REG_VOLTAGE_A_N  3027     // Doc: 3028 → Física: 3027
#define REG_VOLTAGE_B_N  3029     // Doc: 3030 → Física: 3029  
#define REG_VOLTAGE_C_N  3031     // Doc: 3032 → Física: 3031

// ⚡ TENSIONES - Línea a Línea
#define REG_VOLTAGE_A_B  3019     // Doc: 3020 → Física: 3019
#define REG_VOLTAGE_B_C  3021     // Doc: 3022 → Física: 3021
#define REG_VOLTAGE_C_A  3023     // Doc: 3024 → Física: 3023

// 🔌 CORRIENTES
#define REG_CURRENT_A    2999     // Doc: 3000 → Física: 2999
#define REG_CURRENT_B    3001     // Doc: 3002 → Física: 3001
#define REG_CURRENT_C    3003     // Doc: 3004 → Física: 3003
#define REG_CURRENT_N    3005     // Doc: 3006 → Física: 3005
#define REG_CURRENT_G    3007     // Doc: 3008 → Física: 3007
#define REG_CURRENT_AVG  3009     // Doc: 3010 → Física: 3009

// ⚙️  POTENCIA
#define REG_POWER_ACTIVE_TOTAL    3059    // Doc: 3060 → Física: 3059
#define REG_POWER_REACTIVE_TOTAL  3067    // Doc: 3068 → Física: 3067
#define REG_POWER_APPARENT_TOTAL  3075    // Doc: 3076 → Física: 3075

// 📊 FACTOR DE POTENCIA
#define REG_POWER_FACTOR_TOTAL    3083    // Doc: 3084 → Física: 3083
#define REG_POWER_FACTOR_A        3085    // Doc: 3086 → Física: 3085
#define REG_POWER_FACTOR_B        3087    // Doc: 3088 → Física: 3087
#define REG_POWER_FACTOR_C        3089    // Doc: 3090 → Física: 3089

// 🌊 FRECUENCIA
#define REG_FREQUENCY             3109    // Doc: 3110 → Física: 3109

// ⚡ ENERGÍAS (si se necesitan)
#define REG_ENERGY_ACTIVE_IMPORT   45067  // Doc: 45068 → Física: 45067
#define REG_ENERGY_ACTIVE_EXPORT   45075  // Doc: 45076 → Física: 45075
#define REG_ENERGY_REACTIVE_IMPORT 45083  // Doc: 45084 → Física: 45083
#define REG_ENERGY_REACTIVE_EXPORT 45091  // Doc: 45092 → Física: 45091

// 📈 THD - Tensiones (si se necesitan)
#define REG_THD_VOLTAGE_A         3129    // Doc: 3130 → Física: 3129
#define REG_THD_VOLTAGE_B         3131    // Doc: 3132 → Física: 3131
#define REG_THD_VOLTAGE_C         3133    // Doc: 3134 → Física: 3133

// 📈 THD - Corrientes (si se necesitan)  
#define REG_THD_CURRENT_A         3135    // Doc: 3136 → Física: 3135
#define REG_THD_CURRENT_B         3137    // Doc: 3138 → Física: 3137
#define REG_THD_CURRENT_C         3139    // Doc: 3140 → Física: 3139

// 📊 Energia suministrada
#define REG_ENERGY_ACT_SUPPLIED       2699  // Doc: 2700 → Física: 2699
#define REG_ENERGY_REACT_SUPPLIED     2707  // Doc: 2707 → Física: 2708

// 📊 Energía acumulada (según tabla)
#define REG_ENERGY_DELIVERED_INTO_LOAD      2699 // Active Energy Delivered (Into Load)
#define REG_ENERGY_RECEIVED_OUT_LOAD        2702 // Active Energy Received (Out of Load)
#define REG_ENERGY_DELIVERED_PLUS_RECEIVED  2703 // Active Energy Delivered + Received
#define REG_ENERGY_DELIVERED_MINUS_RECEIVED 2705 // Active Energy Delivered - Received
#define REG_ENERGY_REACTIVE_DELIVERED       2707 // Reactive Energy Delivered

// Hardware pins SPI para ESP32-S3 ETH (Waveshare)
#define W5500_MISO_PIN    12   // GPIO12 en ESP32-S3
#define W5500_MOSI_PIN    11   // GPIO11 en ESP32-S3
#define W5500_SCLK_PIN    13   // GPIO13 en ESP32-S3
#define W5500_CS_PIN      14   // GPIO14 en ESP32-S3
#define W5500_RST_PIN     9    // GPIO9 en ESP32-S3
#define W5500_INT_PIN     10   // GPIO10 en ESP32-S3

// LED Status
#define STATUS_LED_PIN    47   // LED en la placa ESP32-S3 ETH

#endif // CONFIG_ESP32S3_H
