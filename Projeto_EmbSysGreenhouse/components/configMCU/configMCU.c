
#include "configMCU.h"

/* Sub-rotina de Serviço de Interrupção (ISR) executada na memória IRAM.
 Nota: acionada na  borda de descida (pressionamento) do pino BTN5.
 */
void IRAM_ATTR gpio_isr_handler ( void* arg ) {

    uint32_t gpio_num = (uint32_t) arg;

// envia o identificador do pino para a fila sem bloquear a ISR.
    xQueueSendFromISR( fila_BTN5, &gpio_num, NULL );    
}
// end gpio_isr_handler().

/* Sub-rotina de configuração dos canais PWM (LEDC) para controle de brilho de LEDB, LEDG e LEDR.
 Notas: ... Sub-rotina de configuração dos canais PWM (LEDC) para LEDB, LEDG, LEDR e BZR.
 */
void configPWM_LEDs ( void ) {

    // Configuração do Timer do LEDC.
    ledc_timer_config_t ledc_timer = {
        .speed_mode      = LEDC_MODE,
        .duty_resolution = LEDC_DUTY_RES,
        .timer_num       = LEDC_TIMER,
        .freq_hz         = LEDC_FREQUENCY,
        .clk_cfg         = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));

    // Configuração dos 4 canais PWM (Azul, Verde, Vermelho e Buzzer).
    const int pinos_pwm[4]  = { LEDB, LEDG, LEDR, BZR };
    const int canais_pwm[4] = { LEDC_CH_LEDB, LEDC_CH_LEDG, LEDC_CH_LEDR, LEDC_CH_BZR };

    for ( int i = 0 ; i < 4 ; i++ ) {
        ledc_channel_config_t ledc_channel = {
            .speed_mode = LEDC_MODE,
            .channel    = canais_pwm[i],
            .timer_sel  = LEDC_TIMER,
            .intr_type  = LEDC_INTR_DISABLE,
            .gpio_num   = pinos_pwm[i],
            .duty       = 0, // inicia apagado / silenciado.
            .hpoint     = 0
        };
        ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
    }
}
// end configPWM_LEDs().

/* Sub-rotina de atualização do ciclo de trabalho (brilho) de LEDB, LEDG e LEDR conforme os setpoints.
 Notas: ...
 */
void atualizarPWM_LEDs ( int lumi, int temp, int umid ) {
    
    // Garante que os valores estejam dentro dos limites esperados.
    if (lumi < LUMI_MIN) lumi = LUMI_MIN;
    if (lumi > LUMI_MAX) lumi = LUMI_MAX;

    if (temp < TEMP_MIN) temp = TEMP_MIN;
    if (temp > TEMP_MAX) temp = TEMP_MAX;

    if (umid < UMID_MIN) umid = UMID_MIN;
    if (umid > UMID_MAX) umid = UMID_MAX;

    // Mapeamento linear para resolução de 10 bits (0 a 1023).
    uint32_t dutyB = (uint32_t)(((lumi - LUMI_MIN) * LEDC_MAX_DUTY) / (LUMI_MAX - LUMI_MIN));
    uint32_t dutyG = (uint32_t)(((umid - UMID_MIN) * LEDC_MAX_DUTY) / (UMID_MAX - UMID_MIN));
    uint32_t dutyR = (uint32_t)(((temp - TEMP_MIN) * LEDC_MAX_DUTY) / (TEMP_MAX - TEMP_MIN));

    // Aplica os novos valores de duty cycle.
    ledc_set_duty(LEDC_MODE, LEDC_CH_LEDB, dutyB);
    ledc_update_duty(LEDC_MODE, LEDC_CH_LEDB);

    ledc_set_duty(LEDC_MODE, LEDC_CH_LEDG, dutyG);
    ledc_update_duty(LEDC_MODE, LEDC_CH_LEDG);

    ledc_set_duty(LEDC_MODE, LEDC_CH_LEDR, dutyR);
    ledc_update_duty(LEDC_MODE, LEDC_CH_LEDR);
}
// end atualizarPWM_LEDs().

/* Sub-rotina de configuração e inicialização dos pinos e periféricos do MCU.
 Notas: configura os pinos de entrada, saída e o serviço de interrupção do ESP32-S2.
 */
void configMCU ( void ) {

//# Configuração dos Pinos de Saída para os LEDs.

    // Estrutura de configuração dos LEDs indicadores digitais (LED1 e LED2).
    gpio_config_t configLEDs = {
        .pin_bit_mask = (1ULL << LED1) | (1ULL << LED2), // seleção dos pinos.
        .mode         = GPIO_MODE_OUTPUT,                // configura os pinos como saídas digitais. 
        .pull_up_en   = GPIO_PULLUP_DISABLE,             // desabilita os Rpull-up. 
        .pull_down_en = GPIO_PULLDOWN_DISABLE,           // desabilita os Rpull-down.
        .intr_type    = GPIO_INTR_DISABLE                // desabilita as interrupções.
    };
    gpio_config(&configLEDs); // configura os pinos com as definições da estrutura.

    // inicialização do estado lógico dos pinos dos LEDs (LEDs iniciam desligados).
    gpio_set_level ( LED1 , 0 ); // inicializa LED1 em nível lógico baixo.
    gpio_set_level ( LED2 , 0 ); // inicializa LED2 em nível lógico baixo.

//# Configuração do PWM para o LED RGB (LEDB, LEDG, LEDR).

    configPWM_LEDs();

//# Configuração dos Pinos de Entrada para os Botões por Polling (BTN1, BTN2, BTN3, BTN4, BTN6).

/* A leitura dos botões configurados aqui é feita via polling no loop principal.*/

    // Estrutura de configuração dos botões.
    gpio_config_t configBTNs = {
        .pin_bit_mask = (1ULL << BTN1) | (1ULL << BTN2) | (1ULL << BTN3) |
                        (1ULL << BTN4) | (1ULL << BTN6),                    // seleção dos pinos.
        .mode         = GPIO_MODE_INPUT,                                    // configura os pinos como entradas digitais. 
        .pull_up_en   = GPIO_PULLUP_ENABLE,                                 // habilita os Rpull-up. 
        .pull_down_en = GPIO_PULLDOWN_DISABLE,                              // desabilita os Rpull-down.
        .intr_type    = GPIO_INTR_DISABLE                                   // desabilita as interrupções.
    };
    gpio_config(&configBTNs); // configura os pinos com as definições da estrutura.

//# Configuração do Botão BTN5 (acionamento por Interrupção Externa).

    // Configuração do botão BTN5 (Interrupção Externa na borda de descida).
    gpio_config_t configBTN_INT = {
        .pin_bit_mask = (1ULL << BTN5),
        .mode         = GPIO_MODE_INPUT,
        .pull_up_en   = GPIO_PULLUP_ENABLE,    // mantém nível alto até ser pressionado
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type    = GPIO_INTR_NEGEDGE      // dispara interrupção na borda de descida (1 -> 0).
    };
    gpio_config(&configBTN_INT);

    // Cria a fila para armazenar eventos de pressionamento do BTN5 (capacidade de 5 eventos).
    fila_BTN5 = xQueueCreate(5, sizeof(uint32_t));

    // Instala o serviço padrão de interrupção de GPIO e vincula o handler ao BTN5.
    gpio_install_isr_service(0);
    gpio_isr_handler_add(BTN5, gpio_isr_handler, (void*)BTN5);
}

/* Aciona o buzzer on-board por um intervalo em milissegundos. */
void tocarBuzzer ( uint32_t duracao_ms ) {
    // Ativa onda quadrada (50% de duty cycle) para gerar som no buzzer passivo
    ledc_set_duty(LEDC_MODE, LEDC_CH_BZR, LEDC_MAX_DUTY / 2);
    ledc_update_duty(LEDC_MODE, LEDC_CH_BZR);

    vTaskDelay(pdMS_TO_TICKS(duracao_ms));

    // Silencia o buzzer
    ledc_set_duty(LEDC_MODE, LEDC_CH_BZR, 0);
    ledc_update_duty(LEDC_MODE, LEDC_CH_BZR);
}
//#.
