#include <fcntl.h>
#include <time.h>
#include <stdint.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <sys/ioctl.h>
#include "gpio_v2.h"
#include "board.h"

/* 
 
 Конфигурация выполняется группами, все линии в группе должны быть с одного физического порта "/dev/gpiochip#".
 В процессе конфигурации и реконфигурации линий используется статические таблицы атрибутов.
 
 \see struct gpio_v2_line_config_attribute
 \see https://docs.kernel.org/next/userspace-api/gpio/chardev.html
 
некоторые сигналы в группе настраиваются иначе
attrs[0].id = GPIO_V2_LINE_ATTR_ID_FLAGS, 
attrs[0].flags = flags; \see enum gpio_v2_line_flag

Основные флаги:
GPIO_V2_LINE_FLAG_ACTIVE_LOW
	line active state is physical low
GPIO_V2_LINE_FLAG_INPUT
	line is an input
GPIO_V2_LINE_FLAG_OUTPUT
	line is an output
GPIO_V2_LINE_FLAG_OPEN_DRAIN
	line is an open drain output
GPIO_V2_LINE_FLAG_OPEN_SOURCE
	line is an open source output
GPIO_V2_LINE_FLAG_BIAS_PULL_UP
	line has pull-up bias enabled
GPIO_V2_LINE_FLAG_BIAS_PULL_DOWN
	line has pull-down bias enabled
GPIO_V2_LINE_FLAG_BIAS_DISABLED
	line has bias disabled
	
Входная линия может иметь опции:
GPIO_V2_LINE_FLAG_EDGE_RISING
	line detects rising (inactive to active) edges
GPIO_V2_LINE_FLAG_EDGE_FALLING
	line detects falling (active to inactive) edges
Что позволяет отслежиывать состояние линии через чтение потока событий read(); Для чтения потока событий необходимо задать глубину буфера. 


Common GPIO error codes:
EAGAIN (aka EWOULDBLOCK)
	The device was opened in non-blocking mode and a read can’t be performed as there is no data available.

EBADF
	The file descriptor is not valid.

EBUSY
	The ioctl can’t be handled because the device is busy. Typically returned when an ioctl attempts something that would require the usage of a resource that was already allocated. The ioctl must not be retried without performing another action to fix the problem first.

EFAULT
	There was a failure while copying data from/to userspace, probably caused by an invalid pointer reference.

EINVAL
	One or more of the ioctl parameters are invalid or out of the allowed range. This is a widely used error code.

ENODEV
	Device not found or was removed.

ENOMEM
	There’s not enough memory to handle the desired operation.

EPERM
	Permission denied. Typically returned in response to an attempt to perform an action incompatible with the current line configuration.

EIO
	I/O error. Typically returned when there are problems communicating with a hardware device or requesting features that hardware does not support. This could indicate broken or flaky hardware. It’s a ‘Something is wrong, I give up!’ type of error.

ENXIO
	Typically returned when a feature requiring interrupt support was requested, but the line does not support interrupts.



некоторые сигналы в группе настраиваются с выхоными значениями
attrs[0].id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES, 
attrs[0].values = default_values; 

пример настройки:
uint8_t port_map = {22,23,27};// перечисление номеров линий
#define SDA_line 0
#define SCL_line 1
#define ENA_line 2

struct gpio_v2_line_config_attribute default_values = {
	.mask =7, .attr ={.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES,.values=7}
};
gpio_port_open("/dev/gpiochip0", "i2c-soft",port_map, 3, 
	GPIO_V2_LINE_FLAG_OUTPUT, default_values, 1);

gpio_port_config(port, SDA_line, GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_BIAS_PULL_UP,0);
gpio_port_get(port, SDA_line);
...
gpio_port_config(port, SDA_line, GPIO_V2_LINE_FLAG_OUTPUT|GPIO_V2_LINE_FLAG_OPEN_DRAIN,!ack);
gpio_port_set(port, SDA_line);
gpio_port_rst(port, SCL_line);
...
gpio_port_set_reset(port, SDA_line, SCL_line);
gpio_port_close(port);

 */
int gpio_port_open (const char* path, const char* port_name, 
		uint8_t* offsets, int num_lines, unsigned flags,
		struct gpio_v2_line_config_attribute *attrs, int num_attrs)
{
	int chip_fd = open(path,O_RDWR | O_CLOEXEC| O_NONBLOCK);
	if (chip_fd<0) return -1;

	struct gpio_v2_line_request request={0};
	// request.event_buffer_size = 32;// константа
	// If this field is zero then the buffer size defaults to a minimum of num_lines * 16.
	strcpy(request.consumer, port_name);
	request.num_lines = num_lines;
	for (int i=0; i< num_lines; i++)
		request.offsets[i] = offsets[i];
	request.config.flags = flags, 
	request.config.num_attrs = num_attrs;
	for (int i=0; i< num_attrs; i++)
		request.config.attrs[i] = attrs[i];

	int res = ioctl(chip_fd, GPIO_V2_GET_LINE_IOCTL, &request);
	close(chip_fd);
	if (res<0) return -1;
	return request.fd;
}


int gpio_port_event(int req_fd,  struct gpio_v2_line_event *event){
	return read(req_fd, event, sizeof(struct gpio_v2_line_event));
}

void gpio_port_close(int req_fd){
	close(req_fd);
}

/* 
bits
	a bitmap containing the value of the lines, set to 1 for active and 0 for inactive
mask
	a bitmap identifying the lines to get or set, with each bit number corresponding to the index into struct gpio_v2_line_request.offsets
*/
mask_t gpio_port_get(int req_fd, mask_t mask){
	struct gpio_v2_line_values values = {0,mask};
	ioctl(req_fd, GPIO_V2_LINE_GET_VALUES_IOCTL, &values);
	return  values.bits & mask;
}
int gpio_port_set_reset(int req_fd, mask_t mask_set, mask_t mask_rst)
{
	struct gpio_v2_line_values values; 
	values.bits = mask_set &~mask_rst;
	values.mask = mask_set | mask_rst;
	return ioctl(req_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values);
}
int gpio_port_set(int req_fd, mask_t mask)
{
	struct gpio_v2_line_values values; 
	values.bits = mask;
	values.mask = mask;
	return ioctl(req_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values);
}
int gpio_port_rst(int req_fd, mask_t mask)
{
	struct gpio_v2_line_values values; 
	values.bits = 0;
	values.mask = mask;
	return ioctl(req_fd, GPIO_V2_LINE_SET_VALUES_IOCTL, &values);
}

int gpio_port_config(int req_fd, mask_t mask, unsigned flags, mask_t default_values)
{
	struct gpio_v2_line_config config = {0};
	config.flags = 0; 
	config.num_attrs = 1;
	config.attrs[0].mask  = mask;
	config.attrs[0].attr.id = GPIO_V2_LINE_ATTR_ID_FLAGS;
	config.attrs[0].attr.flags = flags;

	if ((flags&(GPIO_V2_LINE_FLAG_OUTPUT|GPIO_V2_LINE_FLAG_INPUT))==GPIO_V2_LINE_FLAG_OUTPUT){
		int i = config.num_attrs++;
		config.attrs[i].mask = mask;
		config.attrs[i].attr.id = GPIO_V2_LINE_ATTR_ID_OUTPUT_VALUES;
		config.attrs[i].attr.values = default_values;
	}

	return ioctl(req_fd, GPIO_V2_LINE_SET_CONFIG_IOCTL, &config);
}

int cnt_gpio_open(const char* path,  const char* port_name, uint8_t *offsets, int num_lines){

	unsigned flags = GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_EDGE_FALLING;
	struct gpio_v2_line_config_attribute *attrs;
	int req_fd = gpio_port_open (path, port_name, offsets, num_lines, flags,	attrs, 0);
	if (1 && req_fd>=0){

		int flags = fcntl(req_fd, F_GETFL);
		flags |= O_NONBLOCK;
		int res = fcntl(req_fd, F_SETFL, flags);
	}
	return req_fd;
}
/*
	On success the number of bytes read, which will be a multiple of the size of a gpio_v2_line_event event.
	The read() will block if no event is available and the req_fd has not been set O_NONBLOCK.
 */
// алгоритм усреднения температуры, w - параметр выбирается много меньше 1 например 0,1
static inline float average(float Ta, float T, float w ){
	return (1.0f-w)*Ta+w*T;
}

static uint64_t clock_timestamp(){
	struct timespec tv;// = {.tv_nsec=1000000};
	clock_gettime(CLOCK_MONOTONIC, &tv);
	return tv.tv_nsec+tv.tv_sec*1000000000;
}

int cnt_gpio_read(int req_fd, struct _cnt_gpio *cnt, float* diff){
	struct gpio_v2_line_event event;
	size_t count = sizeof(struct gpio_v2_line_event);
	int res = read(req_fd, &event, count);
	if (res>0){
		uint64_t timestamp_ns = clock_timestamp();
		if (diff!=NULL && cnt->line_seqno<event.line_seqno) {
			*diff = (float)(timestamp_ns - cnt->timestamp_ns)/(event.line_seqno-cnt->line_seqno);// * 1.0e-9f;
		}
		cnt->timestamp_ns = timestamp_ns;
		cnt->line_seqno   = event.line_seqno;
	} else{
		// printf("fail read\n");
	}
	return res;
}
void cnt_gpio_close(int req_fd){
	close(req_fd);
}
/*! \brief определяет состояние линии GPIO PLUG DETECT
	\param gpio_line - номер линии, включает номер порта. 
	\return -1 - ошибка, 0: нет сигнала, 1: есть сигнал.
 */
int gpio_detect(int gpio_line)
{// настроить ногу для детектирования
	char name[6] = "pd.0";// шаблон имени - plug-detect
	uint8_t pin_map[4];
	char path[16]= "/dev/gpiochip0";
	path[13]  = (gpio_line - GPIO_BANK_OFFS)/GPIO_BANK_SIZE + '0';// номер банка
	pin_map[0]= (gpio_line - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;
	int req_fd = gpio_port_open(path, name, pin_map, 1, 
		(GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_BIAS_PULL_DOWN), NULL, 0);
	if (req_fd<0) return -1;
	mask_t val = gpio_port_get(req_fd, 1);
	gpio_port_close(req_fd);
	return val;
}
int gpio_line_open(int gpio_line, const char* gpio_name, unsigned int flags){
	uint8_t pin_map[4];
	char path[16]= "/dev/gpiochip0";
	path[13]  = (gpio_line - GPIO_BANK_OFFS)/GPIO_BANK_SIZE + '0';
	pin_map[0]= (gpio_line - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;
    return gpio_port_open(path, gpio_name, pin_map,1,
            flags, NULL, 0);
}

#ifdef TEST_GPIO
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include "gpio_v2.h"
int main (int argc, char* argv[])
{
	char path[16] = "/dev/gpiochip0";
	uint16_t gpio[] = {GPIO_PLUG_PINS};
	uint8_t port_map[4] = {0};
	int req_fd;
	for (int i=0; i<sizeof(gpio)/sizeof(gpio[0]); i++){// тестирование пинов PLUG
		path[13]   = (gpio[i] - GPIO_BANK_OFFS)/GPIO_BANK_SIZE + '0';// номер банка
		port_map[0]= (gpio[i] - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;// номер пина в банке
		req_fd = gpio_port_open(path, "test-gpio", port_map, 1,
			GPIO_V2_LINE_FLAG_INPUT|GPIO_V2_LINE_FLAG_BIAS_PULL_DOWN, NULL, 0);
		if (req_fd>0){
			usleep(10000);
			mask_t mask = gpio_port_get(req_fd, 1);
			printf("[%d]: status %X -- port %d gpio%d\n", i, mask, 
				(gpio[i] - GPIO_BANK_OFFS)/GPIO_BANK_SIZE, (gpio[i] - GPIO_BANK_OFFS)%GPIO_BANK_SIZE);
			gpio_port_close(req_fd);
		} else {
			printf("can't open port %d for gpio%d\n", 
				(gpio[i] - GPIO_BANK_OFFS)/GPIO_BANK_SIZE, (gpio[i] - GPIO_BANK_OFFS)%GPIO_BANK_SIZE);
		}
	}
	float fa;
	struct _cnt_gpio cnt={0};
	float  freq=0;
	int res=0;
	int count=256;
	uint16_t gpio_cnt[] = {GPIO_CNT_PINS};

	for (int i=0;i<sizeof(gpio_cnt)/sizeof(gpio_cnt[0]); i++) {
		path[13]   = (gpio_cnt[i] - GPIO_BANK_OFFS)/GPIO_BANK_SIZE + '0';
		port_map[0]= (gpio_cnt[i] - GPIO_BANK_OFFS)%GPIO_BANK_SIZE;
		req_fd = cnt_gpio_open(path, "fan-rpm", port_map, 1);
		if (req_fd>0) {
			do{
				usleep(5000);
				res = cnt_gpio_read(req_fd, &cnt, &freq);
			} while (res==0);
			fa = 1000;//( 30.0e9f/freq);
			cnt.timestamp_ns = clock_timestamp();
			do {
				do {
					usleep(1000);
					res = cnt_gpio_read(req_fd, &cnt, &freq);
					if (res>0) {
						printf("%08x, %f\n", cnt.line_seqno, (double)( 30.0e9f/freq));
						fa = average(fa, (double)( 30.0e9f/freq), 0.2f);// два импульса на оборот
					}
				} while ((--count)&31);
				printf("freq=%4.1f rpm\n", (double)fa);
			} while (count);
			cnt_gpio_close(req_fd);
			break; 
		} else {
			printf("fail to open %s fan-rpm control(%d): %s\n", path, errno, strerror(errno));
		}
	}
	return 0;
}
#endif
