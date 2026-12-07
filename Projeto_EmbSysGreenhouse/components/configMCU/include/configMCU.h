#ifndef CONFIG_MCU_H
#define CONFIG_MCU_H

//## Inclusão das Bibliotecas.

#include "driver/gpio.h"       // acesso às funcionalidades de GPIO do ESP-IDF.
#include "driver/ledc.h"       // acesso ao periférico PWM (LEDC) do ESP-IDF.

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"

//## Mapeamento de Hardware (Placa Franzininho WiFi LAB01).

// Pinos conectados aos botões on-board (nível lógico baixo quando pressionados).
#define BTN1    7 // GPIO07 -> botão BT1 (navegação: cima).
#define BTN2    6 // GPIO06 -> botão BT2 (ajuste: decremento).
#define BTN3    5 // GPIO05 -> botão BT3 (ajuste: incremento).
#define BTN4    4 // GPIO04 -> botão BT4 (navegação: baixo).
#define BTN5    3 // GPIO03 -> botão BT5 (ESC / retorno - configurado com interrupção).
#define BTN6    2 // GPIO02 -> botão BT6 (ENTER / confirmação - acesso).

// Pinos conectados ao LED RGB on-board (controlados via PWM).
#define LEDB    12 // GPIO12 -> canal azul (LEDB - luminosidade).
#define LEDG    13 // GPIO13 -> canal verde (LEDG - umidade).
#define LEDR    14 // GPIO14 -> canal vermelho (LEDR - temperatura).

// Pinos conectados aos LEDs indicadores da placa Franzininho WiFi.
#define LED1    21 // GPIO21 -> LED laranja.
#define LED2    33 // GPIO33 -> LED verde.

// Pinos conectados aos sensores e atuadores on-board.
#define LDR      1 // GPIO01 -> sensor fotoresistor LDR (canal ADC1_CH0).
#define BZR     17 // GPIO17 -> buzzer BZR.
#define DHT11   15 // GPIO15 -> sensor de temperatura e umidade DHT11.

//## Configurações do Periférico PWM (LEDC).

#define LEDC_TIMER        LEDC_TIMER_0
#define LEDC_MODE         LEDC_LOW_SPEED_MODE
#define LEDC_DUTY_RES     LEDC_TIMER_10_BIT   // resolução de 10 bits (0 a 1023).
#define LEDC_MAX_DUTY     1023
#define LEDC_FREQUENCY    5000                // frequência de 5[kHz].

#define LEDC_CH_LEDB    LEDC_CHANNEL_0
#define LEDC_CH_LEDG    LEDC_CHANNEL_1
#define LEDC_CH_LEDR    LEDC_CHANNEL_2
#define LEDC_CH_BZR     LEDC_CHANNEL_3      // canal PWM dedicado ao buzzer.

// Faixas de setpoint (para mapeamento proporcional do PWM).
#define LUMI_MIN    0
#define LUMI_MAX    100
#define TEMP_MIN    0
#define TEMP_MAX    40
#define UMID_MIN    0
#define UMID_MAX    100

// Fila global para comunicação entre a ISR do BTN5 e a tarefa principal.
extern QueueHandle_t fila_BTN5;

//## Protótipos de Funções.

void configMCU ( void );            // inicializa e configura todos os pinos de I/O e interrupções.
void configPWM_LEDs ( void );
void atualizarPWM_LEDs ( int lumi, int temp, int umid );
void tocarBuzzer ( uint32_t duracao_ms );
void gpio_isr_handler ( void* arg ); // rotina de Serviço de Interrupção (ISR) para o BTN5.

#endif // CONFIG_MCU_H

//#.
