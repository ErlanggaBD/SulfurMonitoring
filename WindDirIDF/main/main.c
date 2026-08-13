#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "esp_log.h"

// Definisikan nomor UART dan PIN GPIO
#define UART_PORT_NUM      UART_NUM_2
#define TX2_PIN            17
#define RX2_PIN            16
#define BUF_SIZE           1024

static const char *TAG = "WIND_SENSOR";

void init_uart() {
    // 1. Konfigurasi parameter UART
    uart_config_t uart_config = {
        .baud_rate = 9600,
        .data_bits = UART_DATA_8_BITS,
        .parity    = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT,
    };
    
    // Instal driver UART (Buffer TX = 0 karena kita hanya menerima data)
    ESP_ERROR_CHECK(uart_driver_install(UART_PORT_NUM, BUF_SIZE * 2, 0, 0, NULL, 0));
    
    // Set parameter UART ke hardware
    ESP_ERROR_CHECK(uart_param_config(UART_PORT_NUM, &uart_config));
    
    // Set PIN UART2 (TX, RX, RTS, CTS)
    ESP_ERROR_CHECK(uart_set_pin(UART_PORT_NUM, TX2_PIN, RX2_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
}

void uart_rx_task(void *pvParameters) {
    uint8_t *data = (uint8_t *) malloc(BUF_SIZE);
    char s_angin[10];
    const char *arah_angin = "tidak diketahui";

    while (1) {
        // Membaca data dari UART (Timeout 20ms)
        int len = uart_read_bytes(UART_PORT_NUM, data, BUF_SIZE - 1, pdMS_TO_TICKS(20));
        
        if (len > 0) {
            data[len] = '\0'; // Pastikan string diakhiri null-terminator
            
            // Mencari karakter '*' dan '#'
            char *start_ptr = strchr((char *)data, '*');
            char *end_ptr = strchr((char *)data, '#');
            
            // Validasi: memastikan tanda ditemukan dan posisi '*' sebelum '#'
            if (start_ptr != NULL && end_ptr != NULL && start_ptr < end_ptr) {
                int length = end_ptr - (start_ptr + 1);
                
                if (length > 0 && length < sizeof(s_angin)) {
                    // Ambil substring di antara * dan #
                    strncpy(s_angin, start_ptr + 1, length);
                    s_angin[length] = '\0'; // Beri null-terminator di akhir substring
                    
                    // Cek nilai arah angin
                    if (strcmp(s_angin, "1") == 0) arah_angin = "utara     ";
                    else if (strcmp(s_angin, "2") == 0) arah_angin = "timur laut";
                    else if (strcmp(s_angin, "3") == 0) arah_angin = "timur     ";
                    else if (strcmp(s_angin, "4") == 0) arah_angin = "tenggara  ";
                    else if (strcmp(s_angin, "5") == 0) arah_angin = "selatan   ";
                    else if (strcmp(s_angin, "6") == 0) arah_angin = "barat daya";
                    else if (strcmp(s_angin, "7") == 0) arah_angin = "barat     ";
                    else if (strcmp(s_angin, "8") == 0) arah_angin = "barat laut";
                    else arah_angin = "data salah";

                    // Cetak hasil pembacaan ke Serial Monitor komputer
                    ESP_LOGW(TAG, "Arah Angin: %s", arah_angin);
                }
            }
        }
        // Delay 10ms untuk mencegah Watchdog Timer terpicu
        vTaskDelay(pdMS_TO_TICKS(10));
    }
    free(data);
}

void app_main(void) {
    // Inisialisasi UART
    init_uart();

    // Buat FreeRTOS Task untuk memproses pembacaan serial secara paralel
    xTaskCreate(uart_rx_task, "uart_rx_task", 4096, NULL, 10, NULL);
}