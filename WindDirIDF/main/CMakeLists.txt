# Daftarkan file main.c agar ikut di-build oleh ESP-IDF
idf_component_register(SRCS "main.c"
                       INCLUDE_DIRS ".")