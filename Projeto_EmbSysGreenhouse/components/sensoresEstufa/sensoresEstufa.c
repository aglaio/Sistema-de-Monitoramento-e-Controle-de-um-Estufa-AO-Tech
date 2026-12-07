#include "sensoresEstufa.h"
#include "configMCU.h"

#include "esp_log.h"
#include "esp_adc/adc_oneshot.h"
#include "driver/temperature_sensor.h"
#include <dht.h>

#define SENSOR_TYPE     DHT_TYPE_DHT11

static const char *TAG = "SensoresEstufa";

// Handles encapsulados (privados a este componente)
static temperature_sensor_handle_t sensorTempInterno = NULL;
static adc_oneshot_unit_handle_t handleADC = NULL;

esp_err_t initSensoresEstufa(void) {
    // 1. Configuração do Periférico ADC1 (Canal 0 -> GPIO01 / LDR)
    adc_oneshot_unit_init_cfg_t selUnitADC1 = {
        .unit_id = ADC_UNIT_1
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&selUnitADC1, &handleADC));

    adc_oneshot_chan_cfg_t configADC1 = {
        .bitwidth = ADC_BITWIDTH_DEFAULT, // 13 bits no ESP32-S2 (0 a 8191)
        .atten    = ADC_ATTEN_DB_12       // Leitura até ~3.3V
    };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(handleADC, ADC_CHANNEL_0, &configADC1));

    // 2. Configuração do Sensor de Temperatura Interno do MCU
    ESP_LOGI(TAG, "Instalando sensor de temperatura interno (10~50 C)");
    temperature_sensor_config_t configSensorTemp = TEMPERATURE_SENSOR_CONFIG_DEFAULT(10, 50);
    ESP_ERROR_CHECK(temperature_sensor_install(&configSensorTemp, &sensorTempInterno));
    ESP_ERROR_CHECK(temperature_sensor_enable(sensorTempInterno));

    return ESP_OK;
}

esp_err_t lerSensoresEstufa(dados_sensores_t *dados) {
    if (dados == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    int adc_raw = 0;

    // 1. Leitura do LDR (Luminosidade)
    ESP_ERROR_CHECK(adc_oneshot_read(handleADC, ADC_CHANNEL_0, &adc_raw));
    dados->luminosidade = (adc_raw * 100) / 8192;
    ESP_LOGI(TAG, "LDR -> ADC Raw: %d | Luminosidade: %d%%", adc_raw, dados->luminosidade);

    // 2. Leitura da Temperatura Interna do ESP32-S2
    ESP_ERROR_CHECK(temperature_sensor_get_celsius(sensorTempInterno, &dados->temp_interna));
    ESP_LOGI(TAG, "MCU -> Temp. Interna: %.2f C", dados->temp_interna);

    // 3. Leitura do Sensor DHT11 (Temperatura Ambiente e Umidade)
    esp_err_t res_dht = dht_read_float_data(SENSOR_TYPE, DHT11, &dados->umidade, &dados->temp_ambiente);
    if (res_dht == ESP_OK) {
        ESP_LOGI(TAG, "DHT11 -> Umidade: %.1f%% | Temp. Ambiente: %.1f C", dados->umidade, dados->temp_ambiente);
    } else {
        ESP_LOGW(TAG, "Falha na leitura do sensor DHT11 (%s)", esp_err_to_name(res_dht));
    }

    return res_dht;
}