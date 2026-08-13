// main.cpp - Transmitter with ALOHA Protocol
#include <Arduino.h>
#include <Wire.h>
#include <RadioLib.h>
#include <cstdint>
#include <inttypes.h>
#include <esp_log.h>
#include <esp_system.h>
#include <esp_random.h>
#include <esp_mac.h> // Header untuk esp_read_mac di ESP-IDF v5+
#include "save_data.h"
// --- USER INCLUDE ----
#include "EspHal.h" // Dipindah ke bawah Arduino.h untuk mengurangi konflik macro
#include "board_pins.h"
#include "esp32-hal.h"
#include "sensor/tb600_sensor.h"
#include "sensor/anemometer.h"

// LoRaPacket is already defined in save_data.h

struct __attribute__((packed)) AckPacket {
    uint8_t nodeId;
    uint8_t status;
};

// Wireless Stick Lite V3
EspHal* hal = new EspHal(9, 11, 10);  
SX1262 radio = new Module(hal, 8, 14, 12, 13);  

// --- SENSOR DATA VARIABLES ---
tb600b_combined_data_t h2s_data{};
tb600b_combined_data_t so2_data{};
anemometer_handle_t g_anemometer_handle = NULL;
anemometer_data_t anem_data{};

uint8_t MY_NODE_ID = 0;

#define RX2_PIN 41
#define TX2_PIN 42
String arah_angin = "unknown   ";
float wind_dir_val = 0.0f;

uint8_t getUniqueNodeId() {
    uint8_t mac[6];
    esp_read_mac(mac, ESP_MAC_WIFI_STA);
    return mac[5]; 
}

// --- TIMING ---
unsigned long lastSensorRead = 0;
const unsigned long sensorInterval = 2000; 

bool sendWithAloha(LoRaPacket* packet) {
    const int maxAttempts = 5;
    const uint32_t ackTimeout = 1500; 
    int attempts = 0;

    while (attempts < maxAttempts) {
        attempts++;
        printf("[ALOHA] Mengirim data (Node %d, Percobaan %d/%d)...\n", packet->nodeId, attempts, maxAttempts);
        
        int state = radio.transmit((uint8_t*)packet, sizeof(LoRaPacket));
        
        if (state == RADIOLIB_ERR_NONE) {
            radio.startReceive();
            unsigned long startWait = millis();
            bool gotAck = false;

            while (millis() - startWait < ackTimeout) {
                AckPacket ack;
                int rxState = radio.readData((uint8_t*)&ack, sizeof(AckPacket));
                
                if (rxState == RADIOLIB_ERR_NONE) {
                    if (ack.nodeId == packet->nodeId) {
                        printf("[ALOHA] ACK Diterima! Pengiriman Berhasil.\n");
                        gotAck = true;
                        break;
                    }
                }
                delay(10);
            }

            if (gotAck) return true;
            printf("[ALOHA] Timeout: Master tidak merespon ACK.\n");
        } else {
            printf("[ALOHA] Gagal Transmit, Error: %d\n", state);
        }

        if (attempts < maxAttempts) {
            uint32_t backoff = 500 + (esp_random() % 2000); 
            // Menggunakan %" PRIu32 " untuk menghindari error format uint32_t
            printf("[ALOHA] Tabrakan/Gagal, Backoff: %" PRIu32 " ms...\n", backoff);
            delay(backoff);
        }
    }

    printf("[ALOHA] Pengiriman Gagal setelah %d percobaan.\n", maxAttempts);
    return false;
}

void setup() {
    initArduino();
    initDataLogging();
    MY_NODE_ID = getUniqueNodeId();

    tb600b_init_uart(SENSOR_H2S_UART_PORT, PIN_SENSOR_H2S_TX, PIN_SENSOR_H2S_RX, SENSOR_H2S_TAG);
    tb600b_init_uart(SENSOR_SO2_UART_PORT, PIN_SENSOR_SO2_TX, PIN_SENSOR_SO2_RX, SENSOR_SO2_TAG);

    g_anemometer_handle = anemometer_create(PIN_SENSOR_ANEMOMETER_ADC, 5);
    if (g_anemometer_handle != NULL) {
        anemometer_begin(g_anemometer_handle);
    }

    Serial2.begin(9600, SERIAL_8N1, RX2_PIN, TX2_PIN);
    Serial2.setTimeout(100);
    printf("[WIND_DIR] Serial2 initialized on RX=%d TX=%d\n", RX2_PIN, TX2_PIN);

    printf("[SX1262-TX] Initializing Node ID: %d\n", MY_NODE_ID);
    hal->pinMode(12, OUTPUT);
    hal->digitalWrite(12, LOW);
    hal->delay(100);
    hal->digitalWrite(12, HIGH);
    hal->delay(100);

    int state = radio.begin();
    if (state != RADIOLIB_ERR_NONE) {
        printf("[SX1262-TX] Failed: %d\n", state);
        while (1);
    }

    radio.setFrequency(868.0);
    radio.setBandwidth(125.0);
    radio.setSpreadingFactor(9);
    radio.setCodingRate(7);
    radio.setOutputPower(17);
    radio.setPreambleLength(8);
    radio.setCRC(2);

    printf("[SX1262-TX] Initialized successfully!\n");
}

void loop() {
    unsigned long now = millis();

    if (now - lastSensorRead >= sensorInterval) {
        lastSensorRead = now;

        tb600b_read_combined_data(SENSOR_H2S_UART_PORT, CMD_GET_COMBINED_DATA, sizeof(CMD_GET_COMBINED_DATA), &h2s_data);
        tb600b_read_combined_data(SENSOR_SO2_UART_PORT, CMD_GET_COMBINED_DATA, sizeof(CMD_GET_COMBINED_DATA), &so2_data);
        
        if (g_anemometer_handle != NULL) {
            anemometer_read_speed(g_anemometer_handle, &anem_data);
        }

        if (Serial2.available()) {
            String data = Serial2.readString();
            int a = data.indexOf("*");
            int b = data.indexOf("#");
            if (a >= 0 && b > a) {
                String s_angin = data.substring(a + 1, b);
                if (s_angin == "1") {
                    arah_angin = "utara     ";
                    wind_dir_val = 1.0f;
                } else if (s_angin == "2") {
                    arah_angin = "timur laut";
                    wind_dir_val = 2.0f;
                } else if (s_angin == "3") {
                    arah_angin = "timur     ";
                    wind_dir_val = 3.0f;
                } else if (s_angin == "4") {
                    arah_angin = "tenggara  ";
                    wind_dir_val = 4.0f;
                } else if (s_angin == "5") {
                    arah_angin = "selatan   ";
                    wind_dir_val = 5.0f;
                } else if (s_angin == "6") {
                    arah_angin = "barat daya";
                    wind_dir_val = 6.0f;
                } else if (s_angin == "7") {
                    arah_angin = "barat     ";
                    wind_dir_val = 7.0f;
                } else if (s_angin == "8") {
                    arah_angin = "barat laut";
                    wind_dir_val = 8.0f;
                }
                printf("[WIND_DIR] Received: %s -> %s\n", data.c_str(), arah_angin.c_str());
            }
        }

        LoRaPacket packet;
        packet.nodeId      = MY_NODE_ID;
        packet.param1      = so2_data.gas_ugm3;
        packet.param2      = h2s_data.gas_ugm3;
        packet.param3      = h2s_data.temperature_c;
        packet.param4      = h2s_data.humidity_perc;
        packet.param5      = anem_data.wind_speed_kph;
        packet.param6      = wind_dir_val;
        packet.param7      = 0.00f;
        packet.param8      = 0.00f;

        // === PRINT DATA TX KE SERIAL MONITOR ===
        printf("\n===== [TX] DATA YANG AKAN DIKIRIM =====\n");
        printf("Node ID          : %u\n", packet.nodeId);
        printf("Param 1 (SO2)    : %.3f ug/m3\n", packet.param1);
        printf("Param 2 (H2S)    : %.3f ug/m3\n", packet.param2);
        printf("Param 3 (Temp)   : %.2f *C\n", packet.param3);
        printf("Param 4 (Hum)    : %.2f %%\n", packet.param4);
        printf("Param 5 (WindSpd): %.2f kph\n", packet.param5);
        printf("Param 6 (WindDir): %s (%.1f)\n", arah_angin.c_str(), packet.param6);
        printf("Param 7          : %.2f\n", packet.param7);
        printf("Param 8          : %.2f\n", packet.param8);
        printf("=======================================\n\n");

        if(sendWithAloha(&packet)){
            saveToCSV(&packet);
        }
    }
    delay(100);
}

extern "C" void app_main() {
    setup();
    while (1) {
        loop();
    }
}
