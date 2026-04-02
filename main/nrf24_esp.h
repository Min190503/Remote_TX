#ifndef NRF24_ESP_H
#define NRF24_ESP_H

#include <stdint.h>

#define NRF24_PAYLOAD_SIZE  10

void NRF24_ESP_Init(void);
void NRF24_ESP_Send(uint8_t *data, uint8_t len);

#endif