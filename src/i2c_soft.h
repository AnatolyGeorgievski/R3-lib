#ifndef I2C_SOFT_H
#define I2C_SOFT_H
#include <stdint.h>
#include "gpio_v2.h"

#define I2C_WRITE_MODE	0
#define I2C_READ_MODE	1

void* 	i2c_open (const char* path, const uint32_t sda_pin, const uint32_t scl_pin);
void 	i2c_close(void* );

void 	i2c_start(void* ,uint8_t mode);
void 	i2c_stop (void* );

int 	i2c_write_single_byte(void* ,uint8_t data);
int 	i2c_read_single_byte (void* ,int ack);

#endif
