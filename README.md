# Sistema de Monitoramento e Controle de uma Estufa: Ao Tech
Projeto de um sistema embarcado para monitoramento e controle dos parâmetros de uma estufa (temperatura, umidade e luminosidade).

## Descrição do Projeto

O projeto apresentado consiste no desenvolvido de um sistema embarcado para monitoramento e controle dos parâmetros de um estufa.

São realizadas as seguintes medições:
- temperatura;
- umidade;
- e luminosidade.

O sistema é executado e utilizando os recursos disponíveis na placa de desenvolvimento **Frazininho WiFi LAB01** que faz uso do microcontrolador **ESP32-S2**.


xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx

# 🌱 EmSysGreenhouse — Sistema Embarcado de Monitoramento e Controle de Estufa

![Platform](https://img.shields.io/badge/Hardware-Franzininho%20WiFi%20LAB01%20(ESP32--S2)-blue)
![Framework](https://img.shields.io/badge/Framework-ESP--IDF%20v5.x-red)
![Language](https://img.shields.io/badge/Language-C%20%7C%20FreeRTOS-green)
![Filesystem](https://img.shields.io/badge/Storage-LittleFS%20(Flash)-orange)
![License](https://img.shields.io/badge/License-Apache%202.0-lightgrey)

Sistema embarcado desenvolvido em **C (ESP-IDF / FreeRTOS)** para a placa **Franzininho WiFi LAB01 (ESP32-S2)**, projetado para realizar o monitoramento multiparâmetro em tempo real, o ajuste interativo de *setpoints* via interface OLED I2C, o controle proporcional de atuadores por PWM e o registro persistente de logs em memória Flash utilizando o sistema de arquivos **LittleFS**, com exportação via comunicação serial (UART/USB).

---

## 📋 Índice
- [Funcionalidades Principais](#-funcionalidades-principais)
- [Arquitetura de Hardware e Pinagem](#-arquitetura-de-hardware-e-pinagem)
- [Diagrama de Blocos do Sistema](#-diagrama-de-blocos-do-sistema)
- [Fluxograma de Operação](#-fluxograma-de-operação)
- [Estrutura Modular do Projeto](#-estrutura-modular-do-projeto)
- [Instalação e Configuração](#-instalação-e-configuração)
- [Guia de Uso e Operação](#-guia-de-uso-e-operação)
- [Relatório Técnico e Justificativas de Projeto](#-relatório-técnico-e-justificativas-de-projeto)

---

## 🚀 Funcionalidades Principais

* **Monitoramento Ambiental e de Hardware em Tempo Real:**
  * **Temperatura Ambiente e Umidade Relativa:** Leitura digital via sensor **DHT11** (`GPIO15`).
  * **Luminosidade:** Leitura analógica via fotoresistor **LDR** conectado ao periférico **ADC1 Oneshot** (`GPIO01` / `ADC1_CH0`, resolução de 13 bits convertida para `0–100%`).
  * **Temperatura Interna do Microcontrolador:** Monitoramento térmico direto do silício do **ESP32-S2** via driver interno `temperature_sensor` (`10°C a 50°C`).
* **Interface Homem-Máquina (IHM) Interativa:**
  * Display **OLED SSD1306 (128×64 pixels)** via barramento **I2C** (`SDA: GPIO08`, `SCL: GPIO09`).
  * Navegação fluida por máquina de estados utilizando 6 botões físicos (`BTN1` a `BTN6`), com retorno imediato (`ESC`) tratado via **Interrupção Externa (ISR)** e fila **FreeRTOS (`QueueHandle_t`)**.
* **Controle de Setpoints e Atuação Proporcional via PWM (LEDC):**
  * Ajuste interativo dos pontos de ajuste (*setpoints*) de **Luminosidade (`0–100%`)**, **Temperatura (`0–40°C`)** e **Umidade (`0–100%`)**.
  * Modulação por largura de pulso (**LEDC 10-bit @ 4 kHz**) acionando proporcionalmente os canais do LED RGB on-board:
    * `LEDB` (Azul — `GPIO12`): Proporcional ao *setpoint* de **Luminosidade**.
    * `LEDR` (Vermelho — `GPIO14`): Proporcional ao *setpoint* de **Temperatura**.
    * `LEDG` (Verde — `GPIO13`): Proporcional ao *setpoint* de **Umidade**.
* **Datalogger Persistente (LittleFS) e Telemetria Serial:**
  * Armazenamento não-volátil das leituras no arquivo `/littlefs/medVariaveis.txt` sob demanda do usuário.
  * **Gerenciamento Circular / Proteção de Capacidade:** Limite máximo configurado em **2,56 KB (2.560 bytes)**; ao atingir o teto, os registros antigos são automaticamente removidos (`unlink`) antes da gravação de novos dados.
  * Feedback sonoro via **Buzzer PWM (`GPIO17`)** a cada gravação bem-sucedida e transmissão automática de todo o conteúdo do arquivo para o terminal serial.

---

## 🔌 Arquitetura de Hardware e Pinagem

O projeto foi mapeado para os periféricos integrados da placa **Franzininho WiFi LAB01 (ESP32-S2)**:

| Periférico / Componente | Pino ESP32-S2 | Interface / Driver ESP-IDF | Função no Sistema |
| :--- | :---: | :--- | :--- |
| **Display OLED SSD1306 (SDA)** | `GPIO08` | I2C Master | Linha de dados da interface gráfica |
| **Display OLED SSD1306 (SCL)** | `GPIO09` | I2C Master | Linha de clock da interface gráfica |
| **Sensor LDR** | `GPIO01` | `ADC1_CH0` (Oneshot 13-bit) | Medição da intensidade luminosa (`0–100%`) |
| **Sensor DHT11** | `GPIO15` | GPIO / Protocolo 1-Wire | Medição de Temperatura Ambiente e Umidade |
| **Sensor Térmico Interno** | Interno | `driver/temperature_sensor` | Monitoramento da temperatura do chip ESP32-S2 |
| **LED RGB — Azul (`LEDB`)** | `GPIO12` | `LEDC_CHANNEL_0` (PWM 10-bit) | Atuador proporcional ao *setpoint* de Luminosidade |
| **LED RGB — Verde (`LEDG`)** | `GPIO13` | `LEDC_CHANNEL_1` (PWM 10-bit) | Atuador proporcional ao *setpoint* de Umidade |
| **LED RGB — Vermelho (`LEDR`)** | `GPIO14` | `LEDC_CHANNEL_2` (PWM 10-bit) | Atuador proporcional ao *setpoint* de Temperatura |
| **Buzzer Passivo (`BZR`)** | `GPIO17` | `LEDC_CHANNEL_3` (PWM 4 kHz) | Sinalização sonora de gravação no LittleFS |
| **LED Indicador Laranja (`LED1`)** | `GPIO21` | GPIO Output | Indica navegação ativa no Menu Principal |
| **LED Indicador Verde (`LED2`)** | `GPIO33` | GPIO Output | Indica sistema em Tela Inicial / Standby |
| **Botão `BTN1` (Cima)** | `GPIO07` | GPIO Input (Pull-up / Polling) | Move o cursor para cima no menu |
| **Botão `BTN2` (Decremento)** | `GPIO06` | GPIO Input (Pull-up / Polling) | Reduz o valor do *setpoint* selecionado |
| **Botão `BTN3` (Incremento)** | `GPIO05` | GPIO Input (Pull-up / Polling) | Aumenta o valor do *setpoint* selecionado |
| **Botão `BTN4` (Baixo)** | `GPIO04` | GPIO Input (Pull-up / Polling) | Move o cursor para baixo no menu |
| **Botão `BTN5` (ESC / Voltar)** | `GPIO03` | GPIO Input + **ISR (`NEGEDGE`)** | Retorna ao nível anterior da máquina de estados |
| **Botão `BTN6` (ENTER / Gravar)** | `GPIO02` | GPIO Input (Pull-up / Polling) | Confirma seleção ou aciona gravação no LittleFS |

---

## 🧩 Diagrama de Blocos do Sistema

```mermaid
flowchart LR
    subgraph SENSORES ["Camada de Aquisição (Sensores)"]
        LDR["Sensor LDR\n(GPIO01 / ADC1_CH0)"]
        DHT["Sensor DHT11\n(GPIO15 / Digital)"]
        TINT["Sensor Térmico Interno\n(Silício ESP32-S2)"]
    end

    subgraph IHM_IN ["Entrada do Usuário"]
        BTNS["Botões Polling\nBTN1, BTN2, BTN3, BTN4, BTN6"]
        BTN5["Botão ESC (BTN5 - GPIO03)\nInterrupção Externa + Fila FreeRTOS"]
    end

    subgraph MCU ["Microcontrolador ESP32-S2 (Franzininho WiFi LAB01)"]
        CORE["Núcleo de Controle & Máquina de Estados\n(main.c / FreeRTOS)"]
        FLASH["Memória Flash SPI\nPartição LittleFS (/littlefs/medVariaveis.txt)"]
    end

    subgraph SAIDAS ["Camada de Atuação e Saída"]
        OLED["Display OLED SSD1306\n(128x64 via I2C: GPIO08/09)"]
        PWM_LED["LED RGB (LEDC PWM 10-bit)\nLEDB (Lum) | LEDG (Umid) | LEDR (Temp)"]
        BZR["Buzzer Passivo\n(GPIO17 / LEDC PWM 4 kHz)"]
        UART["Console Serial (UART/USB)\nLogs & Exportação TXT"]
    end

    LDR --> CORE
    DHT --> CORE
    TINT --> CORE
    BTNS --> CORE
    BTN5 -.->|ISR IRAM| CORE

    CORE <-->|Leitura / Escrita 2.56 KB| FLASH
    CORE -->|I2C| OLED
    CORE -->|Duty Cycle 0-1023| PWM_LED
    CORE -->|Pulso 150 ms| BZR
    CORE -->|printf / ESP_LOG| UART
```

---

## 🔄 Fluxograma de Operação

```mermaid
flowchart TD
    START([Início: app_main]) --> INIT["Inicialização Modular:\n1. configMCU (GPIOs, PWM LEDC, ISR BTN5)\n2. atualizarPWM_LEDs (Sincroniza LED RGB)\n3. initSensoresEstufa (ADC1, Temp. Interna)\n4. configDiplayOLED (I2C + SSD1306)\n5. initLittleFS (Monta Flash /littlefs)"]
    INIT --> ST0["Estado sistON = 0\nExibe Tela Inicial (menuInit)"]

    ST0 --> LOOP{"Loop Principal\nFreeRTOS (20 ms)"}

    LOOP --> CHK_ISR{"Evento na fila_BTN5?\n(Pressionou ESC)"}
    CHK_ISR -- Sim --> DEC_ST{"Qual estado atual?"}
    DEC_ST -- "sistON == 3 (Armaz.)" --> GO_MONI["sistON = 2\nRetorna para menuMoni()"]
    DEC_ST -- "sistON == 2 (Ação/Moni)" --> GO_SEL["sistON = 1\nRetorna para menuSelet()"]
    DEC_ST -- "sistON == 1 (Menu)" --> GO_INI["sistON = 0\nRetorna para menuInit()"]
    GO_MONI --> LOOP
    GO_SEL --> LOOP
    GO_INI --> LOOP

    CHK_ISR -- Não --> CHK_ST{"Verificar Estado sistON"}

    CHK_ST -- "sistON == 0\n(Tela Inicial)" --> B6_0{"BTN6 (ENTER)\npressionado?"}
    B6_0 -- Sim --> GO_SEL
    B6_0 -- Não --> LOOP

    CHK_ST -- "sistON == 1\n(Menu Principal)" --> NAV{"BTN1 (Cima) ou\nBTN4 (Baixo)?"}
    NAV -- Sim --> UPD_CUR["Atualiza item_selecionado (0..3)\nRedesenha menuSelet()"] --> LOOP
    NAV -- Não --> B6_1{"BTN6 (ENTER)\npressionado?"}
    B6_1 -- Sim --> EXEC["sistON = 2\nexecutar_acao(item_selecionado)"] --> LOOP
    B6_1 -- Não --> LOOP

    CHK_ST -- "sistON == 2\n(Monitor ou Ajuste)" --> CHK_OP{"item_selecionado == 0?\n(Monitor Geral)"}

    CHK_OP -- Sim --> TMR{"Passaram 1000 ms?"}
    TMR -- Sim --> READ_S["menuMoni():\nLê LDR, Temp. Int. e DHT11\nAtualiza Display OLED"] --> B6_MONI
    TMR -- Não --> B6_MONI{"BTN6 (GRAVAR)\npressionado?"}
    B6_MONI -- Sim --> SAVE["sistON = 3 -> menuArmazDados()\nVerifica tamanho <= 2.56 KB\nGrava medVariaveis.txt + Toca Buzzer\nEnvia arquivo para Console Serial"] --> LOOP
    B6_MONI -- Não --> LOOP

    CHK_OP -- Não\n(Telas de Ajuste 1..3) --> ADJ{"BTN2 (-) ou\nBTN3 (+)?"}
    ADJ -- Sim --> UPD_SP["ajustarSetpoint():\nAltera varLumi / varTemp / varUmid\nAtualiza PWM (LEDB/LEDR/LEDG)\nAtualiza tela de ajuste"] --> LOOP
    ADJ -- Não --> LOOP
```

---

## 📁 Estrutura Modular do Projeto

O código-fonte foi arquitetado seguindo o padrão de componentes independentes do **ESP-IDF**, promovendo baixo acoplamento e alta coesão:

```text
Projeto_EmSysGreenhouse/
├── CMakeLists.txt                       # Configuração global do projeto e caminhos externos
├── partitions.csv                       # Tabela de partições da Flash (incluindo 'littlefs')
├── sdkconfig.defaults                   # Configurações padrão do alvo ESP32-S2
├── README.md                            # Documentação principal do repositório
├── components/
│   ├── configMCU/                       # Abstração de Hardware (HAL), PWM (LEDC), Buzzer e ISR
│   │   ├── CMakeLists.txt
│   │   ├── include/configMCU.h
│   │   └── configMCU.c
│   ├── configDisplayOLED/               # Driver e telas de interface do display SSD1306 (I2C)
│   │   ├── CMakeLists.txt
│   │   ├── include/configDisplayOLED.h
│   │   └── configDisplayOLED.c
│   ├── sensoresEstufa/                  # Aquisição de dados (ADC1 LDR, Temp. Interna e DHT11)
│   │   ├── CMakeLists.txt
│   │   ├── include/sensoresEstufa.h
│   │   └── sensoresEstufa.c
│   └── operLittleFS/                    # Gerenciamento do sistema de arquivos LittleFS (2.56 KB)
│       ├── CMakeLists.txt
│       ├── idf_component.yml            # Dependência joltwallet/littlefs
│       ├── include/operLittleFS.h
│       └── operLittleFS.c
└── main/
    ├── CMakeLists.txt
    └── main.c                           # Máquina de estados principal e coordenação do sistema
```

---

## ⚙️ Instalação e Configuração

### Pré-requisitos
* **Visual Studio Code** com a extensão oficial **Espressif IDF** instalada e configurada (`ESP-IDF v5.0` ou superior).
* Placa de desenvolvimento **Franzininho WiFi LAB01** (baseada no SoC **ESP32-S2**).
* Bibliotecas externas locais configuradas em `EXTRA_COMPONENT_DIRS` no `CMakeLists.txt` raiz:
  * `esp-idf-ssd1306` (driver do controlador OLED SSD1306).
  * `esp-idf-lib` (componente `dht` para leitura do sensor DHT11).

### Passo a Passo para Compilação e Gravação

1. **Clone este repositório:**
   ```bash
   git clone [https://github.com/seu-usuario/EmSysGreenhouse-ESP32S2.git](https://github.com/seu-usuario/EmSysGreenhouse-ESP32S2.git)
   cd EmSysGreenhouse-ESP32S2
   ```

2. **Ajuste os caminhos de componentes externos (se necessário):**
   Abra o arquivo `CMakeLists.txt` na raiz e verifique se `EXTRA_COMPONENT_DIRS` aponta para os diretórios onde `ssd1306` e `dht` estão instalados na sua máquina.

3. **Configure o alvo para ESP32-S2:**
   No terminal do ESP-IDF no VS Code, execute:
   ```bash
   idf.py set-target esp32s2
   ```

4. **Compile o projeto (o Component Manager baixará `joltwallet/littlefs` automaticamente):**
   ```bash
   idf.py build
   ```

5. **Grave na placa e abra o Monitor Serial:**
   ```bash
   idf.py -p COMx flash monitor
   ```
   *(Substitua `COMx` pela porta serial atribuída à Franzininho WiFi LAB01).*

---

## 🎮 Guia de Uso e Operação

1. **Tela Inicial (`sistON = 0`):** Exibe a identificação do sistema (*AO Tech — Sistema de Controle e Monitoramento de uma Estufa*). Pressione **`BTN6` (ENTER)** para acessar o menu.
2. **Menu Principal (`sistON = 1`):**
   * Use **`BTN1` (Cima)** e **`BTN4` (Baixo)** para navegar entre as 4 opções:
     1. `Monitor Geral`
     2. `Ajuste Ilumi.`
     3. `Ajuste Temp.`
     4. `Ajuste Umid.`
   * Pressione **`BTN6` (ENTER)** para entrar na tela selecionada ou **`BTN5` (ESC)** para voltar à tela inicial.
3. **Monitoramento Geral (`sistON = 2`, Opção 0):**
   * Atualiza automaticamente a cada **1 segundo** os valores de Luminosidade (`%`), Temperatura Interna do MCU (`°C`), Temperatura Ambiente (`°C`) e Umidade Ambiente (`%`).
   * **Salvar Log (`BTN6`):** Pressionando **`BTN6`**, o sistema entra na tela de armazenamento (`sistON = 3`), salva a amostra atual em `/littlefs/medVariaveis.txt`, emite um **bipe de 150 ms no buzzer** e transmite todo o histórico salvo para o **Console Serial**. Pressione **`BTN5` (ESC)** para retornar ao monitoramento.
4. **Ajuste de Setpoints e Controle PWM (`sistON = 2`, Opções 1 a 3):**
   * Use **`BTN2` (-)** e **`BTN3` (+)** para decrementar ou incrementar o *setpoint* desejado.
   * O brilho do LED RGB (`LEDB`, `LEDR`, `LEDG`) varia proporcionalmente em tempo real conforme o ajuste aplicado.

---

## 📄 Relatório Técnico e Justificativas de Projeto

### 1. Conceitos de Programação Embarcada no ESP32-S2 (ESP-IDF / FreeRTOS)
O firmware foi construído sobre a arquitetura orientada a eventos e tarefas do **FreeRTOS** integrado ao **ESP-IDF (Espressif IoT Development Framework)**:
* **Temporização Não-Bloqueante (`xTaskGetTickCount`):** Na tela de monitoramento (`menuMoni`), evitou-se o uso de `vTaskDelay(1000)` bloqueante. Em vez disso, utiliza-se comparação de *ticks* do sistema (`(xTaskGetTickCount() - ultimo_tempo_moni) >= pdMS_TO_TICKS(1000)`), garantindo que a leitura dos botões permaneça responsiva em ciclos de `20 ms` enquanto os sensores são amostrados a `1 Hz`.
* **Tratamento de Interrupção Externa (ISR) com Fila (`QueueHandle_t`):** O botão `BTN5` (ESC) foi configurado com detecção de borda de descida (`GPIO_INTR_NEGEDGE`). Sua rotina de serviço (`gpio_isr_handler`) reside na memória **IRAM** (`IRAM_ATTR`) para execução determinística de baixíssima latência, enviando apenas o número do pino via `xQueueSendFromISR()` para ser processado com *debounce* seguro no contexto da tarefa principal.

### 2. Justificativas das Escolhas Técnicas
* **LittleFS em vez de SPIFFS:** O **LittleFS** foi escolhido por oferecer resistência a falhas de energia (*power-loss resilience*), nivelamento dinâmico de desgaste (*wear leveling*) na memória Flash SPI e operações de metadados (`stat`, `unlink`) significativamente mais rápidas que o SPIFFS. O teto rígido de **2,56 KB (2.560 bytes)** com descarte automático garante previsibilidade de uso da Flash e leitura instantânea via serial.
* **Periférico LEDC (Hardware PWM) para LED RGB e Buzzer:** Em vez de gerar sinais PWM por software (que consumiriam ciclos de CPU e sofreriam *jitter* com interrupções do FreeRTOS), utilizou-se o controlador **LEDC** dedicado do ESP32-S2 com resolução de **10 bits (0–1023)** a **4 kHz**. Essa escolha permite controlar simultaneamente a intensidade luminosa dos três canais RGB sem flicker e excitar o buzzer passivo (`GPIO17`) com onda quadrada de 50% de *duty cycle*.
* **ADC Oneshot com Atenuação de 12 dB (`ADC_ATTEN_DB_12`):** Como o divisor resistivo com o LDR na placa Franzininho WiFi LAB01 excursiona até próximo da tensão de alimentação (`3,3 V`), a atenuação de `12 dB` evita saturação na leitura de 13 bits (`0–8191`), permitindo conversão linear precisa para `0–100%`.

### 3. Modularidade e Boas Práticas de Engenharia de Software
A divisão do sistema em quatro componentes independentes (`configMCU`, `configDisplayOLED`, `sensoresEstufa` e `operLittleFS`) isola completamente as dependências de hardware:
* A troca do sensor DHT11 por um BME280/SHT31 exige alterações **apenas** em `sensoresEstufa.c`, mantendo intactos o `main.c`, a interface OLED e o sistema de arquivos.
* O encapsulamento dos *handles* de periféricos (`adc_oneshot_unit_handle_t`, `temperature_sensor_handle_t`) como variáveis `static` dentro de seus respectivos módulos previne corrupção de estado por acessos externos indevidos.
xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx

e possue sensores


sesor de temperatura;
sensor Para isso, são 

Objetivo desenvolver e o sistema embarcado para monitoramento e controle de menstruação utilizando a placa franzir uma fratura do mundo esse projeto final conselheiros com suas atividades ao longo do curso abordam as sensores contribuindo esportivas edição de informações entre a média armazenamento de gás integração com comunicação serial .


Os dados monitorados são exibidos em um disply OLED.


unidade dominosidade levando exibindo os valores em uma estrela alérgicos usuário poderá ajustar os sete pontos e temperatura por meio de um número imperativo do chuveiro Além disso era possível registrar os dados monitorados no arquivo em uma hora que a escritores e acessados posterior comunicação serial .


Este projeto tem como objetivo desenvolver um sistema embarcado que monitora e controla os parâmetros ambientais de uma estufa, mantendo a temperatura e a umidade dentro dos valores configurados pelo usuário. O sistema aciona atuadores como umidificador, desumidificador, ventilador e buzzer para garantir as condições ideais para o crescimento das plantas.







## Funcionalidades

- **Monitoramento Ambiental:**  
  Leitura dos valores de temperatura e umidade simulados por joysticks, com conversão para faixas reais (-10°C a 85°C e 0% a 100%, respectivamente).

- **Exibição dos Dados:**  
  Os valores e seus respectivos níveis (baixa, normal, alta) são exibidos em um display OLED SSD1306 e também enviados via USB UART para monitoramento pelo terminal serial.

- **Controle de Atuadores:**  
  - **LED RGB:** Indica o nível de temperatura (intensidade variável do verde ou acendimento em vermelho para temperaturas elevadas).  
  - **Matriz de LEDs:** Exibe ícones representando o acionamento do umidificador ou desumidificador.  
  - **Buzzer:** Emite um alarme sonoro caso as condições ambientais permaneçam fora dos limites configurados por mais de 10 segundos.

- **Interface de Configuração:**  
  Permite que o usuário ajuste os parâmetros de temperatura e umidade através de um menu exibido via USB UART, sem a necessidade de reprogramar o firmware.

## Especificação de Hardware

- **Microcontrolador:** Raspberry Pi Pico W (125 MHz, com suporte a I2C, PWM, PIO e comunicação USB UART)
- **Sensores:**  
  Simulação via joysticks:
  - Joystick Eixo X (GP27) para umidade
  - Joystick Eixo Y (GP26) para temperatura
- **Display:** OLED SSD1306 (128x64 pixels, I2C - pinos GP14 e GP15)
- **Atuadores:**  
  - Matriz de LEDs 5x5 (WS2818B, controle via PIO - GP7)
  - LED RGB (controle via PWM – pinos GP11 para verde, GP12 para azul, GP13 para vermelho)
  - Buzzer (controle via PWM – pino GP21)
- **Comunicação:** USB UART para interação com o usuário e configuração dos parâmetros.

## Especificação do Firmware

O firmware foi desenvolvido em C utilizando o SDK do Raspberry Pi Pico e integra os seguintes módulos:

- **ADC:** Para leitura dos valores dos joysticks.
- **PWM:** Para controle do LED RGB e do buzzer.
- **I2C:** Para comunicação com o display OLED.
- **PIO:** Para o controle da matriz de LEDs.
- **UART USB:** Para exibição de dados e menu de configuração via terminal serial.
- **Timers:** Para atualização periódica dos dados e acionamento do alarme sonoro.


## Vídeo de Demonstração
Assista à demonstração do projeto em execução:  
[Vídeo Demonstrativo](https://youtu.be/slr7jHzEJRI)
