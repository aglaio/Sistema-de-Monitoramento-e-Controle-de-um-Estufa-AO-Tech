#ifndef CONFIG_DISPLAY_OLED_H
#define CONFIG_DISPLAY_OLED_H

//### Inclusão das Bibliotecas.

#include <string.h>

// Bibliotecas para o ESP32.
#include "driver/gpio.h" // acesso às funcionalidades de GPIO.
#include "esp_log.h"     // acesso às funções do logging.


// #include "freertos/queue.h"

//# Bibliotecas do Componente ESP-IDF-SSD1306.

#include "ssd1306.h"
#include "font8x8_basic.h"

#include "configMCU.h"

//### Definições.

//### Mapeamento de Hardware.

//# Pinos conectados ao display OLED on-Board na Placa Frazininho WiFi.

#define OLED_SDA    8 // pino GPIO08 conetado ao pino de dados SDA do display OLED.
#define OLED_SCL    9 // pino GPIO09 conetado ao pino de clock SCL do display OLED.

//# Definição de Constantes.

#define CONFIG_RESET    -1

extern SSD1306_t dev;

extern char lineChar[20];

void configDiplayOLED ( void );
void menuInit ( void );

#endif

//#.
