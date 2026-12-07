// ***************************************************************************** 00. Seção de Documentação.
/* Projeto "myProjectESP32s2 EmSysGreenhouse_main.c".
 Programa desenvolvido para o microcontrolador (MCU) ESP32-S2.
 Programa: Sistema de Monitoramento e Controle de uma Estufa.
 Autor: Aglailson Olivindo.
 Data: 30 de novembro de 2026.
*/

//## Bibliotecas Padrão e FreeRTOS.
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_log.h"

//## Componentes Modulares do Projeto.
#include "configMCU.h"
#include "configDisplayOLED.h"
#include "operLittleFS.h"
#include "sensoresEstufa.h"

static const char *TAG_BT = "Button Control";

// ********************************************************************** 02. Seção de Declarações Globais.

SSD1306_t dev;
char lineChar[20];
QueueHandle_t fila_BTN5 = NULL;

// Bitmap 8x8 de uma seta preenchida apontando para a direita (►)
const uint8_t seta_direita[8] = {
    0x00, 0x7E, 0x7E, 0x3C, 0x3C, 0x18, 0x18, 0x00
};

// Configuração do menu principal.
#define TOTAL_ITENS 4
const char *itens_menu[TOTAL_ITENS] = {
    "Monitor Geral ",
    "Ajuste Ilumi. ",
    "Ajuste Temp.  ",
    "Ajuste Umid.  "
};
int item_selecionado = 0;

// Variáveis de setpoint (pontos de ajuste).
int varLumi = 0, varTemp = 0, varUmid = 0;

// Estrutura global com as últimas leituras dos sensores.
dados_sensores_t leiturasAtuais = {0};

//## Protótipos das Funções de Interface e Controle.
void menuMoni ( void );
void menuArmazDados ( void );
void menuSelet ( SSD1306_t *dev );
void ajustLumi ( int opcao, int luminosidade );
void ajustTemp ( int opcao, int temperatura );
void ajustUmid ( int opcao, int umidade );
void executar_acao ( SSD1306_t *dev, int opcao );
void ajustarSetpoint ( int opcao, int direcao );

// ****************************************************************************** 03. Seção de Sub-rotinas.

/*
Máquina de estados das telas (sistON):
0 = Tela Inicial
1 = Menu de Seleção
2 = Tela de Ação / Monitoramento (menuMoni ou ajustes)
3 = Tela de Armazenamento de Dados no LittleFS
*/
void app_main ( void ) {
    int sistON = 0;
    uint32_t io_num;
    TickType_t ultimo_tempo_moni = 0;

    //# 1. Inicialização Modular de Periféricos, Sensores, Display e LittleFS.
    configMCU();                                  // GPIOs, PWM dos LEDs RGB e ISR do BTN5
    atualizarPWM_LEDs(varLumi, varTemp, varUmid); // Sincroniza brilho inicial do LED RGB
    initSensoresEstufa();                         // ADC (LDR), Temp. Interna e DHT11
    configDiplayOLED();                           // Barramento I2C e Display SSD1306
    initLittleFS();                               // Partição LittleFS na Flash
    menuInit();                                   // Tela inicial

    //# 2. Loop Principal do Sistema.
    while ( true ) {

        // Tratamento do Botão BTN5 (ESC) via Interrupção.
        if ( xQueueReceive(fila_BTN5, &io_num, 0) == pdTRUE ) {
            vTaskDelay(pdMS_TO_TICKS(50));

            if ( gpio_get_level(BTN5) == 0 ) {
                ESP_LOGI(TAG_BT, "BTN5 acionado via Interrupcao");

                if ( sistON == 3 ) {
                    sistON = 2;
                    menuMoni();
                    ultimo_tempo_moni = xTaskGetTickCount();
                } else if ( sistON == 2 ) {
                    sistON = 1;
                    menuSelet(&dev);
                } else if ( sistON == 1 ) {
                    sistON = 0;
                    menuInit();
                }

                while ( !gpio_get_level(BTN5) ) {
                    vTaskDelay(pdMS_TO_TICKS(10));
                }
                xQueueReset(fila_BTN5);
            }
        }

        // Atualização Contínua da Tela de Monitoramento (1000 ms).
        if ( (sistON == 2) && (item_selecionado == 0) ) {
            if ( (xTaskGetTickCount() - ultimo_tempo_moni) >= pdMS_TO_TICKS(1000) ) {
                menuMoni();
                ultimo_tempo_moni = xTaskGetTickCount();
            }
        }

        // BTN6 (ENTER): Tela Inicial -> Menu de Seleção.
        if ( (!gpio_get_level(BTN6)) && (sistON == 0) ) {
            vTaskDelay(pdMS_TO_TICKS(50));
            ESP_LOGI(TAG_BT, "BTN6 -> Menu de Selecao");
            sistON = 1;
            menuSelet(&dev);
            while ( !gpio_get_level(BTN6) ) vTaskDelay(pdMS_TO_TICKS(10));
        }

        // BTN1 (CIMA): Item anterior no Menu.
        if ( (!gpio_get_level(BTN1)) && (sistON == 1) ) {
            vTaskDelay(pdMS_TO_TICKS(50));
            item_selecionado = (item_selecionado - 1 + TOTAL_ITENS) % TOTAL_ITENS;
            menuSelet(&dev);
            while ( !gpio_get_level(BTN1) ) vTaskDelay(pdMS_TO_TICKS(10));
        }

        // BTN4 (BAIXO): Próximo item no Menu.
        if ( (!gpio_get_level(BTN4)) && (sistON == 1) ) {
            vTaskDelay(pdMS_TO_TICKS(50));
            item_selecionado = (item_selecionado + 1) % TOTAL_ITENS;
            menuSelet(&dev);
            while ( !gpio_get_level(BTN4) ) vTaskDelay(pdMS_TO_TICKS(10));
        }

        // BTN6 (ENTER): Confirma opção no Menu Principal.
        if ( (!gpio_get_level(BTN6)) && (sistON == 1) ) {
            vTaskDelay(pdMS_TO_TICKS(50));
            ESP_LOGI(TAG_BT, "BTN6 -> Executar Opcao %d", item_selecionado);
            sistON = 2;
            executar_acao(&dev, item_selecionado);
            ultimo_tempo_moni = xTaskGetTickCount();
            while ( !gpio_get_level(BTN6) ) vTaskDelay(pdMS_TO_TICKS(10));
        }

        // BTN6 (ENTER) dentro do menuMoni: Grava dados no LittleFS.
        if ( (!gpio_get_level(BTN6)) && (sistON == 2) && (item_selecionado == 0) ) {
            vTaskDelay(pdMS_TO_TICKS(50));
            ESP_LOGI(TAG_BT, "BTN6 -> Armazenar dados no LittleFS");
            sistON = 3;
            menuArmazDados();
            while ( !gpio_get_level(BTN6) ) vTaskDelay(pdMS_TO_TICKS(10));
        }

        // BTN2 (DECREMENTO) e BTN3 (INCREMENTO) nas telas de ajuste.
        if ( (sistON == 2) && (item_selecionado != 0) ) {
            if ( !gpio_get_level(BTN2) ) {
                vTaskDelay(pdMS_TO_TICKS(50));
                ESP_LOGI(TAG_BT, "BTN2 -> Decremento");
                ajustarSetpoint(item_selecionado, -1);
                while ( !gpio_get_level(BTN2) ) vTaskDelay(pdMS_TO_TICKS(10));
            } else if ( !gpio_get_level(BTN3) ) {
                vTaskDelay(pdMS_TO_TICKS(50));
                ESP_LOGI(TAG_BT, "BTN3 -> Incremento");
                ajustarSetpoint(item_selecionado, +1);
                while ( !gpio_get_level(BTN3) ) vTaskDelay(pdMS_TO_TICKS(10));
            }
        }

        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

//## Sub-rotinas de Interface e Controle

void ajustarSetpoint ( int opcao, int direcao ) {
    if ( opcao == 1 ) {
        varLumi += (direcao * 10);
        if ( varLumi < LUMI_MIN ) varLumi = LUMI_MIN;
        if ( varLumi > LUMI_MAX ) varLumi = LUMI_MAX;
    } else if ( opcao == 2 ) {
        varTemp += (direcao * 5);
        if ( varTemp < TEMP_MIN ) varTemp = TEMP_MIN;
        if ( varTemp > TEMP_MAX ) varTemp = TEMP_MAX;
    } else if ( opcao == 3 ) {
        varUmid += (direcao * 10);
        if ( varUmid < UMID_MIN ) varUmid = UMID_MIN;
        if ( varUmid > UMID_MAX ) varUmid = UMID_MAX;
    }

    atualizarPWM_LEDs(varLumi, varTemp, varUmid);
    executar_acao(&dev, opcao);
}

void executar_acao ( SSD1306_t *dev, int opcao ) {
    switch ( opcao ) {
        case 0: menuMoni(); break;
        case 1: ajustLumi(opcao, varLumi); break;
        case 2: ajustTemp(opcao, varTemp); break;
        case 3: ajustUmid(opcao, varUmid); break;
        default: break;
    }
}

void menuMoni ( void ) {
    // Atualiza todas as leituras usando o componente sensoresEstufa
    lerSensoresEstufa(&leiturasAtuais);

    ssd1306_clear_screen(&dev, false);
    ssd1306_contrast(&dev, 0xFF);

    ssd1306_display_text(&dev, 0, "-MONITORAMENTO- ", 16, true);

    snprintf(lineChar, sizeof(lineChar), "Luminosid: %03d%%", leiturasAtuais.luminosidade);
    ssd1306_display_text(&dev, 2, lineChar, strlen(lineChar), false);

    snprintf(lineChar, sizeof(lineChar), "Temp. Int:%.1fC", leiturasAtuais.temp_interna);
    ssd1306_display_text(&dev, 3, lineChar, strlen(lineChar), false);

    snprintf(lineChar, sizeof(lineChar), "Temp. Amb:%.1fC", leiturasAtuais.temp_ambiente);
    ssd1306_display_text(&dev, 4, lineChar, strlen(lineChar), false);

    snprintf(lineChar, sizeof(lineChar), "Umid. Amb:%.1f%%", leiturasAtuais.umidade);
    ssd1306_display_text(&dev, 5, lineChar, strlen(lineChar), false);

    ssd1306_display_text(&dev, 7, "BT5(ESC)BT6(GRV)", 16, true);
}

void menuArmazDados ( void ) {
    ssd1306_clear_screen(&dev, false);
    ssd1306_contrast(&dev, 0xFF);

    ssd1306_display_text(&dev, 0, "-ARM. DE DADOS -", 16, true);
    ssd1306_display_text(&dev, 2, "Gravando dados  ", 16, false);
    ssd1306_display_text(&dev, 3, "em LittleFS...  ", 16, false);

    esp_err_t res = escreverVariaveisLittleFS(
        leiturasAtuais.luminosidade,
        leiturasAtuais.temp_interna,
        leiturasAtuais.temp_ambiente,
        leiturasAtuais.umidade
    );

    if ( res == ESP_OK ) {
        ssd1306_display_text(&dev, 5, "Dados Salvos e  ", 16, false);
        ssd1306_display_text(&dev, 6, "Enviados Serial!", 16, false);
        lerVariaveisLittleFS();
    } else {
        ssd1306_display_text(&dev, 5, "Erro ao gravar  ", 16, false);
        ssd1306_display_text(&dev, 6, "no LittleFS!    ", 16, false);
    }

    ssd1306_display_text(&dev, 7, "BT5(ESC) Voltar ", 16, true);
}

void menuSelet ( SSD1306_t *dev ) {
    gpio_set_level(LED1, 1);
    gpio_set_level(LED2, 0);

    ssd1306_clear_screen(dev, false);
    ssd1306_contrast(dev, 0xFF);

    ssd1306_display_text(dev, 0, " MENU PRINCIPAL ", 16, false);
    ssd1306_display_text(dev, 7, "BT5(ESC)BT6(ENT)", 16, false);

for ( int i = 0; i < TOTAL_ITENS; i++ ) {
        bool destaque = (i == item_selecionado);

        snprintf(lineChar, sizeof(lineChar), "  %s", itens_menu[i]);
        ssd1306_display_text(dev, i + 2, lineChar, strlen(lineChar), destaque);

        // Desenha a seta gráfica na coluna 0 (x = 0)
        uint8_t img_seta[8];
        memcpy(img_seta, seta_direita, 8);
        if (destaque) {
            // Inverte os pixels da seta para combinar com o destaque da linha
            for (int b = 0; b < 8; b++) img_seta[b] = ~img_seta[b];
        }
        ssd1306_display_image(dev, i + 2, 0, img_seta, 8);
    }
}

void ajustLumi ( int opcao, int luminosidade ) {
    ssd1306_clear_screen(&dev, false);
    ssd1306_display_text(&dev, 1, "Executando:", 11, false);
    ssd1306_display_text(&dev, 3, (char *)itens_menu[opcao], strlen(itens_menu[opcao]), false);

    snprintf(lineChar, sizeof(lineChar), "Luminosid.:%03d %%", luminosidade);
    ssd1306_display_text(&dev, 5, lineChar, strlen(lineChar), true);

    ssd1306_display_text(&dev, 7, "BT5(ESC)        ", 16, false);
    ESP_LOGI(TAG_BT, "Setpoint Luminosidade: %d%%", luminosidade);
}

void ajustTemp ( int opcao, int temperatura ) {
    ssd1306_clear_screen(&dev, false);
    ssd1306_display_text(&dev, 1, "Executando:", 11, false);
    ssd1306_display_text(&dev, 3, (char *)itens_menu[opcao], strlen(itens_menu[opcao]), false);

    snprintf(lineChar, sizeof(lineChar), "Temp. Amb.: %02d C", temperatura);
    ssd1306_display_text(&dev, 5, lineChar, strlen(lineChar), true);

    ssd1306_display_text(&dev, 7, "BT5(ESC)        ", 16, false);
    ESP_LOGI(TAG_BT, "Setpoint Temperatura: %d C", temperatura);
}

void ajustUmid ( int opcao, int umidade ) {
    ssd1306_clear_screen(&dev, false);
    ssd1306_display_text(&dev, 1, "Executando:", 11, false);
    ssd1306_display_text(&dev, 3, (char *)itens_menu[opcao], strlen(itens_menu[opcao]), false);

    snprintf(lineChar, sizeof(lineChar), "Umidade: %03d %%", umidade);
    ssd1306_display_text(&dev, 5, lineChar, strlen(lineChar), true);

    ssd1306_display_text(&dev, 7, "BT5(ESC)        ", 16, false);
    ESP_LOGI(TAG_BT, "Setpoint Umidade: %d%%", umidade);
}