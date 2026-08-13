# Tentukan versi minimum CMake yang dibutuhkan
cmake_minimum_required(VERSION 3.16)

# Muat fungsi-fungsi build bawaan dari ESP-IDF
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# Beri nama proyek Anda
project(uart_wind_sensor)