idf_component_register(
    SRCS "save_data.cpp" "sensor_task.cpp" "main.cpp" "display/ssd1306.cpp" "sensor/anemometer.cpp" "sensor/tb600_sensor.cpp" "battery/ina219.cpp" "sensor/wind_direction.cpp"
    PRIV_REQUIRES esp_driver_tsens fatfs Adafruit_SSD1306 arduino-esp32 radiolib
    INCLUDE_DIRS "." "include"
)
