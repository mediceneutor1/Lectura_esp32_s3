#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>    // Librería estándar más estable
#include <ModbusMaster.h> // Librería similar a pymodbus
#include <ArduinoJson.h>  // Para estructuras de datos
#include "config_ESP32S3.h" // Configuración específica para ESP32-S3
#include "W5500Manager_ESP32S3.h"  
#include <WiFi.h>
#include <PubSubClient.h>

// Variables globales para 
bool mqtt_success = false;
const unsigned long reconnectInterval = 10000; // Intervalo para reconexión (10 segundos)
unsigned long lastReconnectAttempt = 0;

// Variable para almacenar el ID de cliente MQTT único
String mqttClientId = "";

// Configuración de red fija para W5500
byte mac[] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };
IPAddress ip(192, 168, 1, 100);      // IP del ESP32-S3
IPAddress gateway(192, 168, 1, 1);   // Gateway
IPAddress subnet(255, 255, 255, 0);  // Máscara de subred
IPAddress dns_server(8, 8, 8, 8);    // DNS

// Configuración WiFi y MQTT
#define MQTT_SERVER   "broker.emqx.io"                        // Broker público EMQX
#define MQTT_PORT     1883                                    // Puerto estándar (no SSL)
#define MQTT_TOPIC    "pm5340/data"                           // Tópico para enviar las mediciones
#define MQTT_STATUS_TOPIC "pm5340/status"                     // Tópico para status
// Ya no usamos un ID fijo, lo generaremos dinámicamente con el MAC WiFi
#define MQTT_USER     ""                                      // Sin usuario
#define MQTT_PASS     ""                                      // Sin contraseña
#define MQTT_KEEP_ALIVE 60                                    // Keep alive 60 segundos

// Cliente WiFi estándar (sin SSL)
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

// Gestor W5500 adaptado para ESP32-S3
W5500Manager w5500(mac, ip, gateway, subnet, dns_server, W5500_CS_PIN, W5500_RST_PIN, W5500_INT_PIN);

// Cliente Modbus TCP (similar a pymodbus.client)
class ModbusTCPClient {
public:
  EthernetClient ethClient;
  IPAddress server_ip;
  uint16_t server_port;
  uint8_t slave_id;
  uint16_t transaction_id;
 
  ModbusTCPClient(IPAddress ip, uint16_t port, uint8_t id = 1) {
    server_ip = ip;
    server_port = port;
    slave_id = id;
    transaction_id = 1;
  }
 
  bool connect() {
    if (ethClient.connected()) {
      ethClient.stop();
      delay(100);
    }
   
    Serial.print("🔌 Conectando a ");
    Serial.print(server_ip);
    Serial.print(":");
    Serial.print(server_port);
    Serial.print("...");
   
    if (ethClient.connect(server_ip, server_port)) {
      ethClient.setTimeout(10000);  // Aumentado a 10 segundos timeout
      Serial.println(" ✅");
      return true;
    }
    Serial.println(" ❌");
    return false;
  }
 
  void close() {
    if (ethClient.connected()) {
      ethClient.stop();
    }
  }
 
  // Similar a pymodbus read_holding_registers() - USA conexión existente
  bool read_holding_registers(uint16_t address, uint16_t count, uint16_t* result) {
    // SOLO verifica que esté conectado, NO reconecta automáticamente
    if (!ethClient.connected()) {
      Serial.print("⚠️ TCP desconectado durante lectura ");
      return false;
    }
   
    // Construir request Modbus TCP
    uint8_t request[12];
    request[0] = (transaction_id >> 8) & 0xFF;
    request[1] = transaction_id & 0xFF;
    request[2] = 0x00; // Protocol ID
    request[3] = 0x00;
    request[4] = 0x00; // Length
    request[5] = 0x06;
    request[6] = slave_id; // Unit ID
    request[7] = 0x03; // Function code
    request[8] = (address >> 8) & 0xFF;
    request[9] = address & 0xFF;
    request[10] = (count >> 8) & 0xFF;
    request[11] = count & 0xFF;
   
    transaction_id++;
   
    // Enviar request
    if (ethClient.write(request, 12) != 12) {
      return false;
    }
    ethClient.flush();
   
    // Esperar respuesta con timeout más largo
    unsigned long startTime = millis();
    while (ethClient.available() < 9 && (millis() - startTime) < 10000) { // Aumentado a 10 segundos
      delay(10); // Aumentado a 10ms para dar más tiempo entre checks
    }
   
    if (ethClient.available() < 9) {
      Serial.println(" ⚠️ Timeout esperando respuesta");
      return false;
    }
   
    // Leer respuesta
    uint8_t response[9];
    ethClient.readBytes(response, 9);
   
    // Verificar respuesta
    if (response[6] != slave_id || response[7] != 0x03) {
      return false;
    }
   
    uint8_t byte_count = response[8];
    if (byte_count != count * 2) {
      return false;
    }
   
    // Leer valores
    for (int i = 0; i < count; i++) {
      uint8_t msb, lsb;
      ethClient.readBytes(&msb, 1);
      ethClient.readBytes(&lsb, 1);
      result[i] = (msb << 8) | lsb;
    }
   
    return true;
  }
};

// Dirección IP del medidor PM5340
IPAddress pm5340_ip(PM5340_IP);

// Cliente Modbus
ModbusTCPClient modbus_client(pm5340_ip, PM5340_PORT, PM5340_SLAVE_ID);

// Estructura de datos para mediciones
struct MeasureData {
  // Tensiones Fase-Neutro
  float voltage_a_n;
  float voltage_b_n;
  float voltage_c_n;
  
  // Tensiones Fase-Fase
  float voltage_a_b;
  float voltage_b_c;
  float voltage_c_a;
  
  // Corrientes
  float current_a;
  float current_b;
  float current_c;
  float current_n;
  float current_avg;
  
  // Potencias
  float power_active;
  float power_reactive;
  float power_apparent;
  
  // Factores de potencia
  float pf_total;
  float pf_a;
  float pf_b;
  float pf_c;
  
  // Frecuencia
  float frequency;
  
  // Energía
  float energy_active_delivered;
  float energy_active_received;
  
  // Timestamp (opcional)
  unsigned long timestamp;
};

MeasureData currentData;

// Callback para mensajes MQTT recibidos
void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  Serial.print("📩 Mensaje recibido [");
  Serial.print(topic);
  Serial.print("] ");
  for (int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
}

void setup_wifi() {
  // Si ya estamos conectados, no hacer nada
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("📶 WiFi ya conectado");
    Serial.print("  - SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("  - IP: ");
    Serial.println(WiFi.localIP());
    Serial.print("  - Señal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    return;
  }
  
  delay(10);
  Serial.println();
  Serial.print("📶 Conectando a WiFi: ");
  Serial.println(WIFI_SSID);
  
  // Desconectar primero si estaba intentando conectar antes
  WiFi.disconnect();
  delay(500);
  
  // Configurar modo estación
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  // Esperar hasta 20 segundos para la conexión
  unsigned long startAttemptTime = millis();
  int dots = 0;
  Serial.print("  - Esperando conexión");
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 20000) {
    delay(500);
    Serial.print(".");
    dots++;
    if (dots >= 40) {
      Serial.println();
      Serial.print("  - Aún intentando");
      dots = 0;
    }
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println();
    Serial.println("  - WiFi conectado ✅");
    Serial.print("  - SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("  - IP asignada: ");
    Serial.println(WiFi.localIP());
    Serial.print("  - Fuerza de señal: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    
    // Generar un ID de cliente MQTT único basado en la MAC de WiFi
    uint8_t mac[6];
    WiFi.macAddress(mac);
    mqttClientId = "pm5340_";
    for (int i = 0; i < 6; i++) {
      char buf[3];
      sprintf(buf, "%02X", mac[i]);
      mqttClientId += buf;
    }
    Serial.print("  - ID de cliente MQTT único: ");
    Serial.println(mqttClientId);
  } else {
    Serial.println();
    Serial.println("❌ Falló conexión WiFi");
    
    // Mostrar el estado de error
    switch (WiFi.status()) {
      case WL_IDLE_STATUS:
        Serial.println("  - Estado: IDLE");
        break;
      case WL_NO_SSID_AVAIL:
        Serial.println("  - Error: SSID no disponible");
        break;
      case WL_SCAN_COMPLETED:
        Serial.println("  - Estado: Escaneo completado");
        break;
      case WL_CONNECT_FAILED:
        Serial.println("  - Error: Conexión fallida");
        break;
      case WL_CONNECTION_LOST:
        Serial.println("  - Error: Conexión perdida");
        break;
      case WL_DISCONNECTED:
        Serial.println("  - Estado: Desconectado");
        break;
      default:
        Serial.println("  - Error desconocido");
    }
  }
}

void reconnect_mqtt() {
  // Si ya estamos conectados, no hacer nada
  if (mqttClient.connected()) {
    Serial.println("📡 Ya conectado al broker MQTT");
    return;
  }
  
  // Verificar que la conexión WiFi esté activa
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("❌ No hay conexión WiFi. Imposible conectar a MQTT.");
    return;
  }
  
  int intentos = 0;
  while (!mqttClient.connected() && intentos < 3) {
    Serial.print("📡 Conectando a MQTT ");
    Serial.print(MQTT_SERVER);
    Serial.print(":");
    Serial.print(MQTT_PORT);
    Serial.print(" ... ");
    
    // Crear mensaje de estado - Siempre usar WiFi para MQTT
    StaticJsonDocument<1024> statusDoc;
     statusDoc["device"] = mqttClientId;
    statusDoc["status"] = "connecting";
    statusDoc["ip"] = WiFi.localIP().toString(); // Siempre usamos WiFi para MQTT
    statusDoc["connection"] = "wifi";  // MQTT siempre va por WiFi
    if (WiFi.status() == WL_CONNECTED) {
      statusDoc["rssi"] = WiFi.RSSI();
    }
    
    String statusMsg;
    serializeJson(statusDoc, statusMsg);

    // Configurar opciones de conexión: keep alive 60s y clean session
    mqttClient.setKeepAlive(MQTT_KEEP_ALIVE);
    
    // Conectar con Clean Start = true, según la configuración
    if (mqttClient.connect(mqttClientId.c_str(), MQTT_USER, MQTT_PASS, MQTT_STATUS_TOPIC, 0, true, statusMsg.c_str())) {
      Serial.println(" ✅ Conectado!");
      
      // Actualizar estado a connected
      statusDoc["status"] = "connected";
      statusMsg = "";
      serializeJson(statusDoc, statusMsg);
      mqttClient.publish(MQTT_STATUS_TOPIC, statusMsg.c_str(), true);
      
      // Suscribirse a tópicos de control si es necesario
      // mqttClient.subscribe("pm5340/control");
      
      digitalWrite(STATUS_LED_PIN, HIGH); // LED encendido = conectado
      mqtt_success = true;
      return;
    } else {
      intentos++;
      Serial.print(" ❌ Error, rc=");
      Serial.print(mqttClient.state());
      Serial.print(" (");
      switch (mqttClient.state()) {
        case -4: Serial.print("MQTT_CONNECTION_TIMEOUT"); break;
        case -3: Serial.print("MQTT_CONNECTION_LOST"); break;
        case -2: Serial.print("MQTT_CONNECT_FAILED"); break;
        case -1: Serial.print("MQTT_DISCONNECTED"); break;
        case 0: Serial.print("MQTT_CONNECTED"); break;
        case 1: Serial.print("MQTT_CONNECT_BAD_PROTOCOL"); break;
        case 2: Serial.print("MQTT_CONNECT_BAD_CLIENT_ID"); break;
        case 3: Serial.print("MQTT_CONNECT_UNAVAILABLE"); break;
        case 4: Serial.print("MQTT_CONNECT_BAD_CREDENTIALS"); break;
        case 5: Serial.print("MQTT_CONNECT_UNAUTHORIZED"); break;
        default: Serial.print("UNKNOWN"); break;
      }
      Serial.println(")");
      
      if (intentos < 3) {
        Serial.print("🔄 Reintentando en 2s (intento ");
        Serial.print(intentos);
        Serial.println("/3)");
        digitalWrite(STATUS_LED_PIN, LOW);
        delay(2000);
      }
    }
  }
  
  if (intentos >= 3) {
    Serial.println("❌ No se pudo conectar al broker MQTT después de 3 intentos");
    // Parpadear LED para indicar error
    for(int i = 0; i < 5; i++) {
      digitalWrite(STATUS_LED_PIN, HIGH);
      delay(100);
      digitalWrite(STATUS_LED_PIN, LOW);
      delay(100);
    }
    mqtt_success = false;
  }
}

// Convertir float32 desde dos registros Modbus (32 bits IEEE-754)
float convertToFloat32(uint16_t reg1, uint16_t reg2) {
  uint32_t combined = ((uint32_t)reg1 << 16) | reg2;
  float result;
  memcpy(&result, &combined, 4);
  return result;
}

// Leer registros PM5340 y actualizar datos
bool readPM5340Data() {
  // Verificar conectividad Ethernet
  if (!w5500.isReady() || !w5500.isLinkUp()) {
    Serial.println("⚠️ W5500 no está listo o cable desconectado");
    return false;
  }

  // Conectar al cliente Modbus
  if (!modbus_client.connect()) {
    Serial.println("⚠️ No se pudo conectar al cliente Modbus");
    return false;
  }

  Serial.println("📊 Leyendo datos del PM5340...");

  // Intentar leer tensiones fase-neutro
  uint16_t voltage_registers[6];
  if (modbus_client.read_holding_registers(REG_VOLTAGE_A_N, 6, voltage_registers)) {
    currentData.voltage_a_n = convertToFloat32(voltage_registers[0], voltage_registers[1]);
    currentData.voltage_b_n = convertToFloat32(voltage_registers[2], voltage_registers[3]);
    currentData.voltage_c_n = convertToFloat32(voltage_registers[4], voltage_registers[5]);
    Serial.println("✅ Tensiones F-N leídas correctamente");
      // Leer tensiones entre fases (AB, BC, CA)
      uint16_t voltage_phase_registers[6];
      if (modbus_client.read_holding_registers(REG_VOLTAGE_A_B, 6, voltage_phase_registers)) {
        currentData.voltage_a_b = convertToFloat32(voltage_phase_registers[0], voltage_phase_registers[1]);
        currentData.voltage_b_c = convertToFloat32(voltage_phase_registers[2], voltage_phase_registers[3]);
        currentData.voltage_c_a = convertToFloat32(voltage_phase_registers[4], voltage_phase_registers[5]);
        Serial.println("✅ Tensiones entre fases leídas correctamente");
      } else {
        Serial.println("⚠️ Error leyendo tensiones entre fases");
        return false;
      }
  } else {
    Serial.println("⚠️ Error leyendo tensiones F-N");
    return false;
  }

  // Leer corrientes
  uint16_t current_registers[10];
  if (modbus_client.read_holding_registers(REG_CURRENT_A, 10, current_registers)) {
    currentData.current_a = convertToFloat32(current_registers[0], current_registers[1]);
    currentData.current_b = convertToFloat32(current_registers[2], current_registers[3]);
    currentData.current_c = convertToFloat32(current_registers[4], current_registers[5]);
    currentData.current_n = convertToFloat32(current_registers[6], current_registers[7]);
    currentData.current_avg = convertToFloat32(current_registers[8], current_registers[9]);
    Serial.println("✅ Corrientes leídas correctamente");
  } else {
    Serial.println("⚠️ Error leyendo corrientes");
    return false;
  }

  // Leer potencias
  uint16_t power_registers[6];
  if (modbus_client.read_holding_registers(REG_POWER_ACTIVE_TOTAL, 6, power_registers)) {
    currentData.power_active = convertToFloat32(power_registers[0], power_registers[1]);
    currentData.power_reactive = convertToFloat32(power_registers[2], power_registers[3]);
    currentData.power_apparent = convertToFloat32(power_registers[4], power_registers[5]);
    Serial.println("✅ Potencias leídas correctamente");
  } else {
    Serial.println("⚠️ Error leyendo potencias");
    return false;
  }
  
  // Leer factores de potencia
  uint16_t pf_registers[8];
  if (modbus_client.read_holding_registers(REG_POWER_FACTOR_TOTAL, 8, pf_registers)) {
    currentData.pf_total = convertToFloat32(pf_registers[0], pf_registers[1]);
    currentData.pf_a = convertToFloat32(pf_registers[2], pf_registers[3]);
    currentData.pf_b = convertToFloat32(pf_registers[4], pf_registers[5]);
    currentData.pf_c = convertToFloat32(pf_registers[6], pf_registers[7]);
    Serial.println("✅ Factores de potencia leídos correctamente");
  } else {
    Serial.println("⚠️ Error leyendo factores de potencia");
    return false;
  }
  
  // Leer frecuencia
  uint16_t freq_registers[2];
  if (modbus_client.read_holding_registers(REG_FREQUENCY, 2, freq_registers)) {
    currentData.frequency = convertToFloat32(freq_registers[0], freq_registers[1]);
    Serial.println("✅ Frecuencia leída correctamente");
  } else {
    Serial.println("⚠️ Error leyendo frecuencia");
    return false;
  }

  // Leer energías
  uint16_t energy_registers[4];
  if (modbus_client.read_holding_registers(REG_ENERGY_DELIVERED_INTO_LOAD, 4, energy_registers)) {
    currentData.energy_active_delivered = convertToFloat32(energy_registers[0], energy_registers[1]);
    currentData.energy_active_received = convertToFloat32(energy_registers[2], energy_registers[3]);
    Serial.println("✅ Energías leídas correctamente");
  } else {
    Serial.println("⚠️ Error leyendo energías");
    return false;
  }

  // Agregar timestamp
  currentData.timestamp = millis();

  // Cerrar conexión Modbus
  modbus_client.close();

  return true;
}

// Enviar datos por MQTT
void sendDataMQTT() {
  if (!mqttClient.connected()) {
    Serial.println("⚠️ MQTT desconectado, no se pueden enviar datos");
    return;
  }
  
  // Crear JSON con los datos - Formato simplificado según el ejemplo de la imagen
  StaticJsonDocument<2048> jsonDoc;  // Aumentamos el tamaño del buffer
  
  // Datos de tensiones (L1, L2, L3 = fases A, B, C)
  jsonDoc["L1"] = currentData.voltage_a_n;  // Tensión fase A
  jsonDoc["L2"] = currentData.voltage_b_n;  // Tensión fase B
  jsonDoc["L3"] = currentData.voltage_c_n;  // Tensión fase C
  
  // Datos de tensión entre fases
  jsonDoc["v12"] = currentData.voltage_a_b;
  jsonDoc["v13"] = currentData.voltage_c_a;  // Corregido de a_c a c_a
  jsonDoc["v23"] = currentData.voltage_b_c;
  
  // Corrientes
  jsonDoc["c1"] = currentData.current_a;
  jsonDoc["c2"] = currentData.current_b;
  jsonDoc["c3"] = currentData.current_c;
  
  // Potencias y factores
  jsonDoc["pa1"] = currentData.power_active;  // Potencia activa
  jsonDoc["pa2"] = 0;  // Valores secundarios (si no los tienes, envía 0)
  jsonDoc["pa3"] = 0;
  jsonDoc["pr1"] = currentData.power_reactive;  // Potencia reactiva
  jsonDoc["pr2"] = 0;
  jsonDoc["pr3"] = 0;
  jsonDoc["pf"] = currentData.pf_total;  // Factor de potencia
  
  // Energía y datos de medición
  jsonDoc["ea_sap"] = currentData.energy_active_delivered;  // Energía activa suministrada
  
  // Agregar fecha y hora
  char fecha[20];
  char hora[20];
  // Formato "DD-M-YY", "HH:MM"
  sprintf(fecha, "%d-%d-%d", 2, 9, 25);  // 2 de septiembre de 2025
  sprintf(hora, "%d:%d", 15, 41);  // Hora actual (aproximada)
  
  jsonDoc["fecha"] = fecha;
  jsonDoc["hora"] = hora;
  
  // Serializar y enviar
  char jsonBuffer[2048];  // Aumentamos el tamaño del buffer
  size_t jsonLength = serializeJson(jsonDoc, jsonBuffer);  // Obtenemos la longitud del JSON
  
  Serial.print("📤 Enviando datos MQTT al tópico ");
  Serial.print(MQTT_TOPIC);
  Serial.print(": ");
  Serial.println(jsonBuffer);
  Serial.print("   Longitud JSON: ");
  Serial.print(jsonLength);
  Serial.println(" bytes");
  
  // Publicar con QoS 0 (como se ve en la imagen) y especificando la longitud
  if (mqttClient.publish(MQTT_TOPIC, (uint8_t*)jsonBuffer, jsonLength, false)) {
    Serial.println("✅ Datos enviados correctamente al broker");
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(50);
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(50);
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(50);
    digitalWrite(STATUS_LED_PIN, LOW);
  } else {
    Serial.println("❌ Error enviando datos MQTT, configura la longitud del json enviado");
  }
}

// Mostrar datos en el serial
void printMeasurements() {
  Serial.println("╔═══════════════════════════════════════════╗");
  Serial.println("║          DATOS ACTUALES PM5340            ║");
  Serial.println("╚═══════════════════════════════════════════╝");

  Serial.print("⚡ Tensiones Fase neutro (V) - AN: "); Serial.print(currentData.voltage_a_n, 1);
  Serial.print(" | BN: "); Serial.print(currentData.voltage_b_n, 1);
  Serial.print(" | CN: "); Serial.println(currentData.voltage_c_n, 1);
  
  Serial.print("⚡ Tensiones entre fases (V) - AB: "); Serial.print(currentData.voltage_a_b, 1);
  Serial.print(" | BC: "); Serial.print(currentData.voltage_b_c, 1);
  Serial.print(" | CA: "); Serial.println(currentData.voltage_c_a, 1);

  Serial.print("🔌 Corrientes (A) - A: "); Serial.print(currentData.current_a, 3);
  Serial.print(" | B: "); Serial.print(currentData.current_b, 3);
  Serial.print(" | C: "); Serial.print(currentData.current_c, 3);
  Serial.print(" | N: "); Serial.println(currentData.current_n, 3);
  
  Serial.print("⚙️ Potencias - P: "); Serial.print(currentData.power_active, 1);
  Serial.print("W | Q: "); Serial.print(currentData.power_reactive, 1);
  Serial.print("VAr | S: "); Serial.print(currentData.power_apparent, 1);
  Serial.println("VA");
  
  Serial.print("📊 FP Total: "); Serial.println(currentData.pf_total, 3);
  
  Serial.print("🌊 Frecuencia: "); Serial.print(currentData.frequency, 2);
  Serial.println("Hz");
  
  Serial.print("⚡ Energía Activa suministrada: "); Serial.print(currentData.energy_active_delivered, 1);
  Serial.println("kWh");
  
  Serial.println("═══════════════════════════════════════════");
}

void setup() {
  // Inicializar monitor serial
  Serial.begin(SERIAL_BAUD);
  delay(1000);
  
  Serial.println();
  Serial.println("╔═══════════════════════════════════════════╗");
  Serial.println("║     ESP32-S3 ETH - PM5340 READER v1.1     ║");
  Serial.println("║         OPTIMIZADO PARA LECTURAS          ║");
  Serial.println("╚═══════════════════════════════════════════╝");
  
  // Inicializar LED de estado
  pinMode(STATUS_LED_PIN, OUTPUT);
  digitalWrite(STATUS_LED_PIN, LOW);
  
  // Parpadear LED para indicar inicio
  for(int i = 0; i < 3; i++) {
    digitalWrite(STATUS_LED_PIN, HIGH);
    delay(100);
    digitalWrite(STATUS_LED_PIN, LOW);
    delay(100);
  }
  // La inicialización de la SD ha sido removida

  // Inicializar W5500 - Solo configuración, no conexión aún
  Serial.println("Inicializando módulo Ethernet W5500...");
  if (!w5500.begin()) {
    Serial.println("❌ Falló inicialización W5500");
  } else {
    Serial.println("✅ W5500 inicializado correctamente");
    w5500.printNetworkInfo();
  }
  
  // Configurar MQTT (solo configuración, no conectamos aún)
  Serial.println("Configurando cliente MQTT...");
  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqtt_callback);
  mqttClient.setBufferSize(2048);  // Aumentar el tamaño del buffer para mensajes más grandes
  Serial.println("✅ Cliente MQTT configurado correctamente");
  
  Serial.println("▶️ Inicialización completa");
  Serial.println("▶️ Comenzando ciclo de lecturas...");
  
  // Encender LED brevemente para indicar que estamos listos
  digitalWrite(STATUS_LED_PIN, HIGH);
  delay(1000);
  digitalWrite(STATUS_LED_PIN, LOW);
}

void loop() {
  unsigned long now = millis();
  
  // 1. Leer datos del medidor PM5340 cada 30 segundos y enviarlos al broker MQTT
  static unsigned long lastReadTime = 0;
  if (now - lastReadTime > READ_INTERVAL) {
    lastReadTime = now;
    
    // Mostrar tiempo restante para la próxima lectura
    Serial.print("⏱️ Próxima lectura en: ");
    Serial.print(READ_INTERVAL / 1000);
    Serial.println(" segundos");
    
    Serial.println("\n\n╔═══════════════════════════════════════════╗");
    Serial.println("║          CICLO DE LECTURA PM5340          ║");
    Serial.println("╚═══════════════════════════════════════════╝");
    
    // Paso 1: Leer datos
    Serial.println("\n1️⃣ PASO 1: Leyendo registros del PM5340...");
    bool readSuccess = readPM5340Data();
    
    if (readSuccess) {
      // Paso 2: Confirmar lectura exitosa
      Serial.println("\n2️⃣ PASO 2: Lectura de registros exitosa ✅");
      printMeasurements(); // Mostrar datos en el monitor serial
      
      // Paso 3: Confirmar/establecer conexión WiFi
      Serial.println("\n3️⃣ PASO 3: Verificando conexión a red...");
      
      // Verificar conexión Ethernet para lectura de datos del medidor
      if (!w5500.isReady() || !w5500.isLinkUp()) {
        Serial.println("  - No hay conexión Ethernet para lectura del medidor ⚠️");
      } else {
        Serial.println("  - Conexión Ethernet activa para lectura del medidor ✅");
        Serial.print("  - IP local Ethernet: ");
        Serial.println(w5500.getLocalIP());
      }
      
      // Verificar y establecer conexión WiFi para MQTT
      Serial.println("  - Verificando WiFi para conexión MQTT...");
      setup_wifi(); // Esto establece conexión WiFi para MQTT
      
      // Paso 4: Conectar al broker MQTT a través de WiFi
      Serial.println("\n4️⃣ PASO 4: Conectando al broker MQTT a través de WiFi...");
      if (!mqttClient.connected()) {
        Serial.println("  - No hay conexión MQTT, intentando conectar por WiFi...");
        reconnect_mqtt();
      } else {
        Serial.println("  - Conexión MQTT activa por WiFi ✅");
      }
      
      // Paso 5: Enviar datos si hay conexión MQTT
      if (mqttClient.connected()) {
        Serial.println("\n5️⃣ PASO 5: Enviando datos via MQTT...");
        sendDataMQTT();
      } else {
        Serial.println("\n5️⃣ PASO 5: No se pueden enviar datos (sin conexión MQTT) ❌");
      }
      
    } else {
      // Manejo de error si no se pudieron leer los datos
      Serial.println("\n❌ Error: No se pudieron leer los registros del PM5340");
      
      // Verificar estado de la conexión Ethernet para lectura de datos
      if (w5500.isReady()) {
        Serial.println("🔍 Verificando estado del W5500 para lectura de datos...");
        w5500.printNetworkInfo();
        
        if (!w5500.isLinkUp()) {
          Serial.println("⚠️ Cable Ethernet desconectado");
        }
      }
      
      // Siempre verificar conexión WiFi para MQTT independientemente del estado Ethernet
      Serial.println("  - Verificando conexión WiFi para MQTT...");
      setup_wifi();
    }
    
    // Mostrar cuando será la próxima lectura
    Serial.println("\n═══════════════════════════════════════════");
    Serial.print("⏱️ Próxima lectura y envío en ");
    Serial.print(READ_INTERVAL / 1000);
    Serial.println(" segundos");
    Serial.println("═══════════════════════════════════════════\n");
  }
  
  // Procesar mensajes MQTT entrantes (esto se ejecuta en cada ciclo)
  if (mqttClient.connected()) {
    mqttClient.loop();
  }
}
