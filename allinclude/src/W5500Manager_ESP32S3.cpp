#include "W5500Manager_ESP32S3.h"

// ╔════════════════════════════════════════════════════════════╗
// ║           W5500 ETHERNET MANAGER (ESP32-S3) - IMPL         ║
// ║     Implementación completa del gestor W5500 integrado     ║
// ╚════════════════════════════════════════════════════════════╝

// Constructor
W5500Manager::W5500Manager(byte* mac, IPAddress ip, IPAddress gateway, IPAddress subnet, IPAddress dns, uint8_t cs, uint8_t rst, uint8_t intPin) {
    mac_address = mac;
    device_ip = ip;
    gateway_ip = gateway;
    subnet_mask = subnet;
    dns_ip = dns;
    cs_pin = cs;
    rst_pin = rst;
    int_pin = intPin;
    is_initialized = false;
    is_connected = false;
}

// Inicializar W5500 completamente
bool W5500Manager::begin() {
    Serial.println("🔧 Inicializando W5500 en ESP32-S3...");
    
    // Reset hardware W5500
    resetW5500();
    
    // Configurar SPI
    if (!initializeSPI()) {
        Serial.println("❌ Error configurando SPI");
        return false;
    }
    
    // Configurar pin CS
    setupCSPin();
    
    // Inicializar Ethernet
    if (!initializeEthernet()) {
        Serial.println("❌ Error inicializando Ethernet");
        return false;
    }
    
    // Verificar hardware
    if (!verifyHardware()) {
        Serial.println("❌ Error verificando hardware W5500");
        return false;
    }
    
    is_initialized = true;
    is_connected = (getLinkStatus() == LinkON);
    
    Serial.println("✅ W5500 inicializado correctamente");
    printNetworkInfo();
    
    return true;
}

// Reset hardware W5500
void W5500Manager::resetW5500() {
    Serial.println("  🔄 Realizando reset del W5500...");
    pinMode(rst_pin, OUTPUT);
    digitalWrite(rst_pin, HIGH);
    delay(100);
    digitalWrite(rst_pin, LOW);
    delay(100);
    digitalWrite(rst_pin, HIGH);
    delay(200);  // Esperar a que el chip se estabilice
    Serial.println("  ✅ Reset completado");
}

// Verificar si está listo para usar
bool W5500Manager::isReady() {
    return is_initialized && (getHardwareStatus() == EthernetW5500);
}

// Verificar conexión de cable
bool W5500Manager::isLinkUp() {
    return (getLinkStatus() == LinkON);
}

// Configurar SPI
bool W5500Manager::initializeSPI() {
    Serial.println("  ⚙️  Configurando SPI para ESP32-S3...");
    Serial.println("  📋 Pines SPI ESP32-S3:");
    Serial.print("     - MOSI: GPIO ");
    Serial.println(W5500_MOSI_PIN);
    Serial.print("     - MISO: GPIO ");
    Serial.println(W5500_MISO_PIN);
    Serial.print("     - SCK:  GPIO ");
    Serial.println(W5500_SCLK_PIN);
    Serial.print("     - CS:   GPIO ");
    Serial.println(cs_pin);
    Serial.print("     - RST:  GPIO ");
    Serial.println(rst_pin);
    Serial.print("     - INT:  GPIO ");
    Serial.println(int_pin);
    
    // Inicializar el bus SPI específico para ESP32-S3
    SPI.begin(W5500_SCLK_PIN, W5500_MISO_PIN, W5500_MOSI_PIN);
    Serial.println("  ✅ SPI configurado");
    return true;
}

// Configurar pin CS
void W5500Manager::setupCSPin() {
    pinMode(cs_pin, OUTPUT);
    digitalWrite(cs_pin, HIGH);  // CS inactivo inicialmente
    Serial.print("  📌 Pin CS (GPIO ");
    Serial.print(cs_pin);
    Serial.println(") configurado como OUTPUT");
    delay(100);
}

// Configurar pin RST (Reset)
void W5500Manager::setupRSTPin() {
    pinMode(rst_pin, OUTPUT);
    digitalWrite(rst_pin, HIGH);  // Reset inactivo inicialmente
    Serial.print("  📌 Pin RST (GPIO ");
    Serial.print(rst_pin);
    Serial.println(") configurado como OUTPUT");
    delay(100);
}

// Inicializar Ethernet
bool W5500Manager::initializeEthernet() {
    Serial.println("  ⚙️  Inicializando Ethernet...");
    Ethernet.init(cs_pin);
    Serial.println("  ✅ Ethernet.init() completado");
    
    Serial.print("🌐 Configurando red: ");
    Serial.print(device_ip);
    Serial.print(" Gateway: ");
    Serial.println(gateway_ip);
    
    Serial.println("  ⚙️  Inicializando Ethernet (librería estándar)...");
    Serial.print("  🌐 Configurando IP: ");
    Serial.println(device_ip);
    
    // Inicialización directa - más estable que EthernetENC
    Ethernet.begin(mac_address, device_ip, dns_ip, gateway_ip, subnet_mask);
    Serial.println("  ✅ Ethernet.begin() ejecutado");
    
    return true;
}

// Verificar hardware W5500
bool W5500Manager::verifyHardware() {
    Serial.println("  🔍 Verificando estado...");
    uint8_t hwStatus = Ethernet.hardwareStatus();
    Serial.print("  🔧 Hardware: ");
    
    if (hwStatus == EthernetW5500) {
        Serial.println("W5500 ✅");
        return true;
    } else if (hwStatus == EthernetNoHardware) {
        Serial.println("❌ No detectado");
        Serial.println("  🔧 Verificar conexiones SPI:");
        Serial.print("     - CS: GPIO ");
        Serial.print(cs_pin);
        Serial.println(" → W5500 CS");
        Serial.print("     - SCK: GPIO ");
        Serial.print(W5500_SCLK_PIN);
        Serial.println(" → W5500 SCK");  
        Serial.print("     - MISO: GPIO ");
        Serial.print(W5500_MISO_PIN);
        Serial.println(" → W5500 MISO");
        Serial.print("     - MOSI: GPIO ");
        Serial.print(W5500_MOSI_PIN);
        Serial.println(" → W5500 MOSI");
        Serial.println("     - 3.3V y AMBOS GND conectados");
        return false;
    } else {
        Serial.print("Estado desconocido: ");
        Serial.println(hwStatus);
        return false;
    }
}

// Mostrar información completa de red
void W5500Manager::printNetworkInfo() {
    Serial.println("🌐 Configuración de red:");
    Serial.print("   IP: "); Serial.println(Ethernet.localIP());
    Serial.print("   Gateway: "); Serial.println(Ethernet.gatewayIP());
    Serial.print("   Subnet: "); Serial.println(Ethernet.subnetMask());
    Serial.print("   DNS: "); Serial.println(Ethernet.dnsServerIP());
    
    printHardwareStatus();
    printLinkStatus();
}

// Estado del hardware
void W5500Manager::printHardwareStatus() {
    Serial.print("   Hardware: ");
    if (Ethernet.hardwareStatus() == EthernetW5500) {
        Serial.println("W5500 ✅");
    } else {
        Serial.println("Desconocido ⚠️");
    }
}

// Estado del cable
void W5500Manager::printLinkStatus() {
    Serial.println("  🔍 Verificando cable de red...");
    uint8_t linkStatus = Ethernet.linkStatus();
    Serial.print("  📋 Cable: ");
    
    if (linkStatus == LinkON) {
        Serial.println("Conectado ✅");
        is_connected = true;
    } else {
        Serial.println("❌ Desconectado");
        Serial.println("  🔍 Verificar cable UTP entre W5500 y PM5340");
        Serial.println("  ℹ️  Continuando sin cable (para pruebas)");
        is_connected = false;
    }
}

// Configuración SPI detallada
void W5500Manager::printSPIConfiguration() {
    Serial.println("📋 Configuración SPI:");
    Serial.print("   CS Pin: GPIO ");
    Serial.println(cs_pin);
    Serial.print("   RST Pin: GPIO ");
    Serial.println(rst_pin);
    Serial.print("   INT Pin: GPIO ");
    Serial.println(int_pin);
    Serial.print("   MOSI Pin: GPIO ");
    Serial.println(W5500_MOSI_PIN);
    Serial.print("   MISO Pin: GPIO ");
    Serial.println(W5500_MISO_PIN);
    Serial.print("   SCK Pin: GPIO ");
    Serial.println(W5500_SCLK_PIN);
    Serial.println("   Frecuencia: Por defecto");
    Serial.println("   Modo: SPI_MODE0");
}

// Prueba básica de conectividad
bool W5500Manager::testConnection() {
    Serial.println("🧪 PRUEBA BÁSICA W5500");
    
    if (!isReady()) {
        Serial.println("❌ W5500 no está listo");
        return false;
    }
    
    Serial.println("✅ Hardware W5500 detectado");
    
    if (isLinkUp()) {
        Serial.println("✅ Cable Ethernet conectado");
    } else {
        Serial.println("⚠️  Cable Ethernet desconectado");
    }
    
    Serial.print("✅ IP asignada: ");
    Serial.println(getLocalIP());
    
    return true;
}

// Getters
IPAddress W5500Manager::getLocalIP() {
    return Ethernet.localIP();
}

IPAddress W5500Manager::getGatewayIP() {
    return Ethernet.gatewayIP();
}

IPAddress W5500Manager::getSubnetMask() {
    return Ethernet.subnetMask();
}

IPAddress W5500Manager::getDNS() {
    return Ethernet.dnsServerIP();
}

uint8_t W5500Manager::getHardwareStatus() {
    return Ethernet.hardwareStatus();
}

uint8_t W5500Manager::getLinkStatus() {
    return Ethernet.linkStatus();
}
