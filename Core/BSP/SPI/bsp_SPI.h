#ifndef _SPI_H_
#define _SPI_H_

#include <stdint.h>

uint8_t SPI_WriteByte(uint8_t TxData);
void SPI5_Init(void);
void SPI_SetSpeed(uint8_t SPI_BaudRatePrescaler);

#endif
