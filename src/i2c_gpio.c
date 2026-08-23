/*
SCL Clock Frequency	fSCL	0	400	kHz
SCL High Time		tHIGH	600	 —	ns
SCL Low Time		tLOW	1200 —	ns
Start Setup Time	tSU.STA	600	 —	ns
Start Hold Time		tHD.STA	600	 —	ns
Stop Setup Time		tSU.STO	600	 —	ns
Data In Setup Time	tSU.DAT	100	 —	ns
Data In Hold Time	tHD.DAT	0	 —	ns
*/
#include "board.h"
#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include "i2c_soft.h"
// 500/750
#define I2C_HIGH_LEVEL_TIME_US	600
#define I2C_LOW_LEVEL_TIME_US	900

#define I2C_WRITE_MODE	0
#define I2C_READ_MODE	1

typedef struct _SoftI2C {
	int req_fd;
	uint8_t starting_shift;
	uint8_t set_read_bit;
//	struct gpiod_line *sda_line;
//	struct gpiod_line *scl_line;
} SoftI2C_t;
#define SDA_line 1
#define SCL_line 2
void* i2c_open(const char* soft_i2c_name, const uint32_t sda_pin, const uint32_t scl_pin)
{
	struct gpio_v2_line_config_attribute default_values = {
		.mask =3, .attr ={.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES,.values=3}
	};	
	const char* path = "/dev/gpiochip0";
	// sda и scl должны быть из одного порта надо найти номер чипа, 
	// поделив на число линий у чипа OPI3B:32 RPI4:64
	char path1[16];
	strcpy(path1, path);
	path1[13] = (sda_pin - GPIO_BANK_OFFS)/GPIO_BANK_SIZE + '0';
	
	uint8_t port_map[2];
	port_map[0] = (sda_pin - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;
	port_map[1] = (scl_pin - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;
	int req_fd = gpio_port_open(path1, soft_i2c_name, port_map, 2,
		GPIO_V2_LINE_FLAG_OUTPUT, &default_values, 1);
	if (req_fd<0) {
		printf ("GPIO error(%d): %s\n", errno, strerror(errno));
		return NULL;
	} else {
		printf ("I2C GPIO port '%s':\n", path1);
	}
	SoftI2C_t *h = malloc(sizeof(SoftI2C_t));
	h->req_fd = req_fd;
	h->starting_shift=0;
	h->set_read_bit=0;
	return h;
}

void i2c_close(void* fd)
{
	SoftI2C_t*h = fd;
	free(h);
}

void i2c_start(void* fd, uint8_t mode)
{
	SoftI2C_t*h = fd;
	h->starting_shift=1;
	if(mode==I2C_READ_MODE)	{
		h->set_read_bit=1;
	}
	usleep(I2C_LOW_LEVEL_TIME_US);
	gpio_port_set(h->req_fd, SCL_line);//, 1);
	usleep(I2C_HIGH_LEVEL_TIME_US);
	gpio_port_rst(h->req_fd, SDA_line);//gpiod_line_set_value(h->sda_line, 0);
	usleep(I2C_HIGH_LEVEL_TIME_US);
	gpio_port_rst(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 0);
}

void i2c_stop(void* fd)
{
	SoftI2C_t*h = fd;
	usleep(I2C_LOW_LEVEL_TIME_US/2);
	gpio_port_rst(h->req_fd, SDA_line);//gpiod_line_set_value(h->sda_line, 0);
	usleep(I2C_LOW_LEVEL_TIME_US/2);
	gpio_port_set(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 1);
	usleep(I2C_HIGH_LEVEL_TIME_US);
	gpio_port_set(h->req_fd, SDA_line);//gpiod_line_set_value(h->sda_line, 1);
}

int i2c_write_single_byte(void* fd, uint8_t data)
{
	SoftI2C_t*h = fd;
	uint8_t bit;
	if(h->starting_shift){// первый байт содержит 7 бит адрес и намерение R/W =1/0
		data=data<<1;
		h->starting_shift=0;
		data+=h->set_read_bit;
		h->set_read_bit=0;
	}
	for(int bit=0; bit<8; bit++)
	{
		usleep(I2C_LOW_LEVEL_TIME_US/2);
		if ((data>>(7-bit))&1)
			gpio_port_set(h->req_fd, SDA_line);
		else
			gpio_port_rst(h->req_fd, SDA_line);
		//gpiod_line_set_value(h->sda_line, (data>>(7-bit))&1);
		usleep(I2C_LOW_LEVEL_TIME_US/2);
		gpio_port_set(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 1);
		usleep(I2C_HIGH_LEVEL_TIME_US);
		gpio_port_rst(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 0);
	}
	usleep(I2C_LOW_LEVEL_TIME_US/2);
	gpio_port_rst(h->req_fd, SDA_line);//gpiod_line_set_value(h->sda_line, 0);
	usleep(I2C_LOW_LEVEL_TIME_US/2);
	gpio_port_set(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 1);
	usleep(I2C_HIGH_LEVEL_TIME_US);
	gpio_port_rst(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 0);
	return 0;
}

int i2c_read_single_byte(void* fd, int ack)
{
	char* soft_i2c_name=NULL;
	
	SoftI2C_t*h = fd;
	uint32_t data=0;
	gpio_port_config(h->req_fd, SDA_line, GPIO_V2_LINE_FLAG_INPUT/*|GPIO_V2_LINE_FLAG_BIAS_PULL_UP*/,0);	
	for(int bit=0; bit<8; bit++)
	{
		usleep(I2C_LOW_LEVEL_TIME_US);
		gpio_port_set(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 1);
		usleep(I2C_HIGH_LEVEL_TIME_US);
		data=data<<1;
		if(gpio_port_get(h->req_fd, SDA_line))//gpiod_line_get_value(h->sda_line))
			data|=1;
		gpio_port_rst(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 0);
	}
	usleep(I2C_LOW_LEVEL_TIME_US/2);

	gpio_port_config(h->req_fd, SDA_line, GPIO_V2_LINE_FLAG_OUTPUT/*|GPIO_V2_LINE_FLAG_OPEN_DRAIN */,!ack);	
	
	usleep(I2C_LOW_LEVEL_TIME_US/2);
	gpio_port_set(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 1);
	usleep(I2C_HIGH_LEVEL_TIME_US);
	gpio_port_rst(h->req_fd, SCL_line);//gpiod_line_set_value(h->scl_line, 0);
	return data;
}
