
#include "save_data.h"

static bool g_data_logging_enabled = false;

void initDataLogging()
{
    g_data_logging_enabled = LittleFS.begin(false, "/littlefs", 10, "littlefs");
    if(!g_data_logging_enabled){
        printf("[DATA_LOG] LittleFS mount failed. Data logging disabled. This usually means no LittleFS partition is configured.\n");
        return;
    }

    File file = LittleFS.open("/data_sensor.csv", "a");
    if(!file){
        printf("[DATA_LOG] Failed to open data log file.\n");
        g_data_logging_enabled = false;
        return;
    }
    file.close();
}

void saveToCSV(LoRaPacket *packet)
{
    if(!g_data_logging_enabled){
        return;
    }

    File file = LittleFS.open("/data_sensor.csv", "a");
    if(!file){
        printf("[DATA_LOG] Failed to open data log file.\n");
        g_data_logging_enabled = false;
        return;
    }
    file.print(packet->nodeId);
    file.print(",");
    file.print(packet->param1);
    file.print(",");
    file.print(packet->param2);
    file.print(",");
    file.print(packet->param3);
    file.print(",");
    file.print(packet->param4);
    file.print(",");
    file.print(packet->param5);
    file.print(",");
    file.print(packet->param6);
    file.print(",");
    file.print(packet->param7);
    file.print(",");
    file.print(packet->param8);
    file.println();
    file.close();
}