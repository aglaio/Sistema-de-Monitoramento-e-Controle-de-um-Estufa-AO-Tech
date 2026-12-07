#ifndef SENSORES_ESTUFA_H
#define SENSORES_ESTUFA_H

#include "esp_err.h"

// Estrutura para agrupar as leituras dos sensores da estufa
typedef struct {
    int luminosidade;      // Percentual (0 a 100%)
    float temp_interna;    // Temperatura interna do MCU (°C)
    float temp_ambiente;   // Temperatura ambiente DHT11 (°C)
    float umidade;         // Umidade relativa DHT11 (%)
} dados_sensores_t;

/**
 * @brief Inicializa o ADC1 (LDR) e o sensor de temperatura interno do ESP32-S2.
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t initSensoresEstufa(void);

/**
 * @brief Realiza a leitura de todos os sensores (LDR, Temp. Interna e DHT11).
 * @param dados Ponteiro para a estrutura onde os valores lidos serão armazenados.
 * @return esp_err_t ESP_OK se todas as leituras ocorrerem sem falhas críticas.
 */
esp_err_t lerSensoresEstufa(dados_sensores_t *dados);

#endif // SENSORES_ESTUFA_H
