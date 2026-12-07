
#include "configDisplayOLED.h"

// SSD1306_t dev;

/* Sub-rotina de configuração dos dipslay OLED com interface I2C.
Notas: ...
*/
void configDiplayOLED ( void ) {

//## Configuração da interface I2C.

	ESP_LOGI( "SSD1306" , "INTERFACE IS I2C" );
	ESP_LOGI( "SSD1306" , "CONFIG_SDA_GPIO=%d"   , OLED_SDA );
	ESP_LOGI( "SSD1306" , "CONFIG_SCL_GPIO=%d"   , OLED_SCL );
	ESP_LOGI( "SSD1306" , "CONFIG_RESET_GPIO=%d" , CONFIG_RESET );

	i2c_master_init( &dev , OLED_SDA , OLED_SCL , CONFIG_RESET );

//## Configuração do Display OLED com SSD1306 de 128x64.

	ESP_LOGI( "SSD1306" , "Panel is 128x64" );

	ssd1306_init( &dev , 128 , 64 );
}
// end configDiplayOLED().

/* Sub-rotina com a tela do menu inicial.
Notas: ...
*/
void menuInit ( void ) {

    gpio_set_level ( LED1 , 0 ); // ajusta o nível lógico de LED1.
    gpio_set_level ( LED2 , 1 ); // ajusta o nível lógico de LED2.

//.

	ssd1306_clear_screen( &dev , false ); // apaga o conteúdo exibido no display (limpa o buffer) e 
										  // atualiza a tela com pixels apagados (cor preta).
	ssd1306_contrast( &dev , 0xFF );      // ajusta o nível de contraste e o brilho do display para o seu valor máximo.

//.

	ssd1306_display_text( &dev , 0 , " -- AO Tech --  " , 16 , true ); // escreve no display.

	ssd1306_display_text( &dev , 2 , "   Sistema de   " , 16 , false ); // escreve no display.
	ssd1306_display_text( &dev , 3 , " de Controle e  " , 16 , false ); // escreve no display.
	ssd1306_display_text( &dev , 4 , " Monitoramento  " , 16 , false ); // escreve no display.
	ssd1306_display_text( &dev , 5 , " de uma Estufa  " , 16 , false ); // escreve no display.

	ssd1306_display_text( &dev , 7 , "BT6(ENT)        " , 16 , true ); // escreve no display.

	vTaskDelay( 500 / portTICK_PERIOD_MS); // delay de 500[ms] para estabilização da tela.

//.
}
// end menuInit().
