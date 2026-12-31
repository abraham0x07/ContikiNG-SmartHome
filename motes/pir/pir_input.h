#ifndef PIR_INPUT_H_
#define PIR_INPUT_H_
/* Call from deferred process context after a GPIO rising-edge interrupt. */
void pir_gpio_rising_edge(void);
#endif
