#ifndef W5500_MANAGER_ESP32S3_H
#define W5500_MANAGER_ESP32S3_H

#include <Arduino.h>
#include <SPI.h>
#include <Ethernet.h>

// ╔════════════════════════════════════════════════════════════╗
// ║                W5500 ETHERNET MANAGER (ESP32-S3)           ║
// ║     Gestión completa del módulo Ethernet W5500 integrado   ║
// ╚════════════════════════════════════════════════════════════╝

// Configuración de pines para ESP32-S3 ETH de Waveshare
#define W5500_MISO_PIN    12   // GPIO12 en ESP32-S3
#define W5500_MOSI_PIN    11   // GPIO11 en ESP32-S3
#define W5500_SCLK_PIN    13   // GPIO13 en ESP32-S3
#define W5500_CS_PIN      14   // GPIO14 en ESP32-S3
#define W5500_RST_PIN     9    // GPIO9 en ESP32-S3
#define W5500_INT_PIN     10   // GPIO10 en ESP32-S3

class W5500Manager {
private:
    // Configuración de red
    byte* mac_address;
    IPAddress device_ip;
    IPAddress gateway_ip;
    IPAddress subnet_mask;
    IPAddress dns_ip;
    
    // Pin de control
    uint8_t cs_pin;
    uint8_t rst_pin;
    uint8_t int_pin;
    
    // Estado interno
    bool is_initialized;
    bool is_connected;
    
public:
    // Constructor
    W5500Manager(byte* mac, IPAddress ip, IPAddress gateway, IPAddress subnet, IPAddress dns, 
                uint8_t cs = W5500_CS_PIN, uint8_t rst = W5500_RST_PIN, uint8_t intPin = W5500_INT_PIN);
    
    // Métodos públicos principales
    bool begin();                           // Inicializar W5500
    bool isReady();                        // Verificar si está listo
    bool isLinkUp();                       // Verificar conexión de cable
    void printNetworkInfo();               // Mostrar información de red
    bool testConnection();                 // Prueba básica de conectividad
    
    // Métodos de diagnóstico
    void printHardwareStatus();            // Estado del hardware
    void printLinkStatus();                // Estado del cable
    void printSPIConfiguration();          // Configuración SPI
    
    // Getters
    IPAddress getLocalIP();
    IPAddress getGatewayIP();
    IPAddress getSubnetMask();
    IPAddress getDNS();
    uint8_t getHardwareStatus();
    uint8_t getLinkStatus();
    
private:
    // Métodos privados internos
    bool initializeSPI();                  // Configurar SPI
    bool initializeEthernet();             // Configurar Ethernet
    void setupCSPin();                     // Configurar pin CS
    void setupRSTPin();                    // Configurar pin RST
    bool verifyHardware();                 // Verificar hardware W5500
    void resetW5500();                     // Reset hardware W5500
};

#endif // W5500_MANAGER_ESP32S3_H
