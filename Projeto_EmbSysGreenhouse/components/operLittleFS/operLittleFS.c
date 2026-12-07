#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "esp_flash.h"
#include "esp_log.h"
#include "esp_littlefs.h"
#include "operLittleFS.h"

#include "operLittleFS.h"
#include "configMCU.h" // Permite acionar tocarBuzzer()

static const char *TAG = "operLittleFS";

esp_err_t initLittleFS(void) {
    ESP_LOGI(TAG, "Inicializando LittleFS...");

    uint32_t size_flash_chip = 0;
    esp_flash_get_size(NULL, &size_flash_chip);
    ESP_LOGI(TAG, "Flash chip size: %uMB", (unsigned int)(size_flash_chip >> 20));

    esp_vfs_littlefs_conf_t conf = {
        .base_path              = LITTLEFS_BASE_PATH,
        .partition_label        = LITTLEFS_PARTITION,
        .format_if_mount_failed = true,
        .dont_mount             = false,
    };

    esp_err_t ret = esp_vfs_littlefs_register(&conf);

    if (ret != ESP_OK) {
        if (ret == ESP_FAIL) {
            ESP_LOGE(TAG, "Falha ao montar ou formatar o sistema de arquivos");
        } else if (ret == ESP_ERR_NOT_FOUND) {
            ESP_LOGE(TAG, "Particao LittleFS '%s' nao encontrada", LITTLEFS_PARTITION);
        } else {
            ESP_LOGE(TAG, "Falha ao inicializar LittleFS (%s)", esp_err_to_name(ret));
        }
        return ret;
    }

    size_t total = 0, used = 0;
    ret = esp_littlefs_info(conf.partition_label, &total, &used);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Falha ao obter informacoes da particao (%s)", esp_err_to_name(ret));
    } else {
        ESP_LOGI(TAG, "Tamanho da particao -> Total: %d bytes | Usado: %d bytes", total, used);
    }

    return ESP_OK;
}

esp_err_t escreverVariaveisLittleFS(int lumin, float tempIntern, float tempAmb, float umid) {
    struct stat st;
    char linhaRegistro[96];
    bool criarCabecalho = false;

    // Formata a linha que será gravada no arquivo
    int lenLinha = snprintf(linhaRegistro, sizeof(linhaRegistro),
                            "Lumin: %03d%% | TempInt: %.1fC | TempAmb: %.1fC | Umid: %.1f%%\n",
                            lumin, tempIntern, tempAmb, umid);

    // Verifica se o arquivo já existe e checa seu tamanho atual
    if (stat(ARQUIVO_MEDICOES, &st) == 0) {
        ESP_LOGI(TAG, "Tamanho atual de medVariaveis.txt: %ld bytes (Limite: %d bytes)",
                 (long)st.st_size, TAMANHO_MAX_ARQUIVO);

        // Se atingiu ou ultrapassará 2,56 KB (2560 bytes), apaga os dados antigos
        if ((st.st_size + lenLinha) > TAMANHO_MAX_ARQUIVO) {
            ESP_LOGW(TAG, "Limite de 2,56 KB atingido! Apagando registros antigos...");
            unlink(ARQUIVO_MEDICOES);
            criarCabecalho = true;
        }
    } else {
        // Arquivo ainda não existe
        criarCabecalho = true;
    }

    // Abre o arquivo em modo append ("a") para adicionar ao final (ou cria se não existir)
    FILE *f = fopen(ARQUIVO_MEDICOES, "a");
    if (f == NULL) {
        ESP_LOGE(TAG, "Falha ao abrir %s para escrita", ARQUIVO_MEDICOES);
        return ESP_FAIL;
    }

    if (criarCabecalho) {
        fprintf(f, "=== REGISTRO DE VARIAVEIS DA ESTUFA (MAX 2.56 KB) ===\n");
    }

    fprintf(f, "%s", linhaRegistro);
    fclose(f);

    ESP_LOGI(TAG, "Dados gravados com sucesso em %s", ARQUIVO_MEDICOES);

    // Emite um bipe curto de 150 ms confirmando a escrita no arquivo
    tocarBuzzer(300);

    return ESP_OK;
}

void lerVariaveisLittleFS(void) {
    ESP_LOGI(TAG, "Lendo arquivo %s e enviando para serial...", ARQUIVO_MEDICOES);

    FILE *f = fopen(ARQUIVO_MEDICOES, "r");
    if (f == NULL) {
        ESP_LOGE(TAG, "Falha ao abrir %s para leitura", ARQUIVO_MEDICOES);
        return;
    }

    printf("\n------------------ CONTEUDO DE medVariaveis.txt ------------------\n");
    char line[128];
    while (fgets(line, sizeof(line), f) != NULL) {
        printf("%s", line);
    }
    printf("------------------------------------------------------------------\n\n");

    fclose(f);
}