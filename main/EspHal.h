#ifndef ESP_HAL_H
#define ESP_HAL_H

#include <RadioLib.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "driver/spi_master.h"

#ifndef LOW
#define LOW 0
#endif
#ifndef HIGH
#define HIGH 1
#endif
#ifndef INPUT
#define INPUT GPIO_MODE_INPUT
#endif
#ifndef OUTPUT
#define OUTPUT GPIO_MODE_OUTPUT
#endif
#ifndef RISING
#define RISING GPIO_INTR_POSEDGE
#endif
#ifndef FALLING
#define FALLING GPIO_INTR_NEGEDGE
#endif
#ifndef NOP
#define NOP() asm volatile ("nop")
#endif

class EspHal : public RadioLibHal {
  public:
    EspHal(int8_t sck, int8_t miso, int8_t mosi, int8_t cs = -1)
      : RadioLibHal(INPUT, OUTPUT, LOW, HIGH, RISING, FALLING),
        spiSCK(sck), spiMISO(miso), spiMOSI(mosi), spiCS(cs), spi_initialized(false) {}

    void init() override { spiBegin(); }
    void term() override { spiEnd(); }

    void pinMode(uint32_t pin, uint32_t mode) override {
      if(pin == RADIOLIB_NC) return;
      gpio_config_t conf = {};
      conf.pin_bit_mask = (1ULL << pin);
      conf.mode = (gpio_mode_t)mode;
      conf.pull_up_en = GPIO_PULLUP_DISABLE;
      conf.pull_down_en = GPIO_PULLDOWN_DISABLE;
      conf.intr_type = GPIO_INTR_DISABLE;
      gpio_config(&conf);
    }

    void digitalWrite(uint32_t pin, uint32_t value) override {
      if(pin == RADIOLIB_NC) return;
      gpio_set_level((gpio_num_t)pin, value);
    }

    uint32_t digitalRead(uint32_t pin) override {
      if(pin == RADIOLIB_NC) return 0;
      return gpio_get_level((gpio_num_t)pin);
    }

    void attachInterrupt(uint32_t interruptNum, void (*interruptCb)(void), uint32_t mode) override {
      if(interruptNum == RADIOLIB_NC) return;
      gpio_install_isr_service(0);
      gpio_set_intr_type((gpio_num_t)interruptNum, (gpio_int_type_t)mode);
      gpio_isr_handler_add((gpio_num_t)interruptNum, (gpio_isr_t)interruptCb, NULL);
    }

    void detachInterrupt(uint32_t interruptNum) override {
      if(interruptNum == RADIOLIB_NC) return;
      gpio_isr_handler_remove((gpio_num_t)interruptNum);
      gpio_set_intr_type((gpio_num_t)interruptNum, GPIO_INTR_DISABLE);
    }

    void delay(unsigned long ms) override {
      vTaskDelay(ms / portTICK_PERIOD_MS);
    }

    void delayMicroseconds(unsigned long us) override {
      uint64_t start = esp_timer_get_time();
      while(esp_timer_get_time() - start < us) { NOP(); }
    }

    unsigned long millis() override {
      return (unsigned long)(esp_timer_get_time() / 1000ULL);
    }

    unsigned long micros() override {
      return (unsigned long)(esp_timer_get_time());
    }

    long pulseIn(uint32_t pin, uint32_t state, unsigned long timeout) override {
      if(pin == RADIOLIB_NC) return 0;
      unsigned long start = micros();
      while(digitalRead(pin) == state) {
        if(micros() - start > timeout) return 0;
      }
      return micros() - start;
    }

    void spiBegin() {
      if(spi_initialized) return;
      spi_bus_config_t bus_cfg = {};
      bus_cfg.mosi_io_num = spiMOSI;
      bus_cfg.miso_io_num = spiMISO;
      bus_cfg.sclk_io_num = spiSCK;
      bus_cfg.quadwp_io_num = -1;
      bus_cfg.quadhd_io_num = -1;
      bus_cfg.max_transfer_sz = 4094;
      esp_err_t ret = spi_bus_initialize(SPI2_HOST, &bus_cfg, SPI_DMA_DISABLED);
      if(ret == ESP_OK) {
        spi_initialized = true;
        printf("SPI initialized successfully\n");
      } else {
        printf("SPI init failed: %s\n", esp_err_to_name(ret));
      }
    }

    void spiBeginTransaction() {}
    
    uint8_t spiTransfer(uint8_t b) {
      if(!spi_initialized) return 0;
      spi_device_handle_t spi;
      spi_device_interface_config_t dev_cfg = {};
      dev_cfg.mode = 0;
      dev_cfg.clock_speed_hz = 1000000;
      dev_cfg.spics_io_num = -1;
      dev_cfg.queue_size = 1;
      if(spi_bus_add_device(SPI2_HOST, &dev_cfg, &spi) != ESP_OK) return 0;
      spi_transaction_t trans = {};
      trans.flags = SPI_TRANS_USE_RXDATA | SPI_TRANS_USE_TXDATA;
      trans.length = 8;
      trans.rxlength = 8;
      trans.tx_data[0] = b;
      esp_err_t ret = spi_device_transmit(spi, &trans);
      spi_bus_remove_device(spi);
      return (ret == ESP_OK) ? trans.rx_data[0] : 0;
    }

    void spiTransfer(uint8_t* out, size_t len, uint8_t* in) {
      for(size_t i = 0; i < len; i++) {
        in[i] = spiTransfer(out[i]);
      }
    }

    void spiEndTransaction() {}
    
    void spiEnd() {
      if(spi_initialized) {
        spi_bus_free(SPI2_HOST);
        spi_initialized = false;
      }
    }

  private:
    int8_t spiSCK, spiMISO, spiMOSI, spiCS;
    bool spi_initialized;
};

#endif