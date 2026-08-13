#ifndef SAVE_DATA_H
#define SAVE_DATA_H

#include <Arduino.h>
#include "FS.h"
#include "LittleFS.h"

// BINARY PACKET STRUCT (ALOHA Version)
struct __attribute__((packed)) LoRaPacket {
    uint8_t nodeId;      
    float param1;        
    float param2;        
    float param3;        
    float param4;        
    float param5;        
    float param6;        
    float param7;        
    float param8;        
};

void initDataLogging();
void saveToCSV(LoRaPacket *packet);

#endif // SAVE_DATA_H