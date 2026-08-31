#ifndef __LED_H__
#define __LED_H__

#include <stdint.h>

#define LED_ON()      xl_gpio_write_pin(GPIO_1,GPIO_PIN_RESET)
#define LED_OFF()     xl_gpio_write_pin(GPIO_1,GPIO_PIN_SET)

void LED_Init(void);

#endif
