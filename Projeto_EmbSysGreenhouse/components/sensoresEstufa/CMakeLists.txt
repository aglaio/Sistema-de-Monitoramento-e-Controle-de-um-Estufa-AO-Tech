idf_component_register(
    SRCS "sensoresEstufa.c"
    INCLUDE_DIRS "include"
    REQUIRES driver esp_adc configMCU dht
)