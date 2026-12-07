#ifndef OPER_LITTLEFS_H
#define OPER_LITTLEFS_H

#include "esp_err.h"

// Caminho do arquivo e tamanho máximo permitido (2,56 KB = 2560 bytes)
#define LITTLEFS_BASE_PATH      "/littlefs"
#define LITTLEFS_PARTITION      "littlefs"
#define ARQUIVO_MEDICOES        "/littlefs/medVariaveis.txt"
#define TAMANHO_MAX_ARQUIVO     2560

/**
 * @brief Inicializa e monta a partição LittleFS.
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t initLittleFS(void);

/**
 * @brief Escreve as variáveis monitoradas no arquivo medVariaveis.txt.
 *        Caso o arquivo atinja 2,56 KB (2560 bytes), os registros antigos são apagados.
 * 
 * @param lumin Luminosidade (%)
 * @param tempIntern Temperatura interna do MCU (°C)
 * @param tempAmb Temperatura ambiente DHT11 (°C)
 * @param umid Umidade ambiente DHT11 (%)
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t escreverVariaveisLittleFS(int lumin, float tempIntern, float tempAmb, float umid);

/**
 * @brief Lê todo o conteúdo do arquivo medVariaveis.txt e envia para o console via serial.
 */
void lerVariaveisLittleFS(void);

#endif // OPER_LITTLEFS_H