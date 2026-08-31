#include "main.h"
#include "TypeDefine.h"
#include "led.h"
#include "key.h"

void LED_Init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};
    gpio_cfg.Mux  = GPIO_Mux0;
    gpio_cfg.Pull = GPIO_PULLUP;
    gpio_cfg.Int  = NOT_INT;
    gpio_cfg.Pin  = GPIO_1;
    gpio_cfg.Dir  = GPIO_DIR_OUTPUT;
    xl_gpio_write_pin(GPIO_1, GPIO_PIN_SET);
    xl_gpio_init(&gpio_cfg);
}

