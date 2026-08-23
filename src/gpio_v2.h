#ifndef _GPIO_V2_H
#define _GPIO_V2_H
#include <stdint.h>

#include <unistd.h>
#include <linux/gpio.h>
/* POSIX.1-2024 определяет модели ILP32 и LP64, в Linux разрядность порта 64 бита, 
	В микроконтроллерах ARM Cortex M4 разрядность порта может быть 16 бит
	физически меняется разрядность mask_t - машинно зависимый тип. 
 */
typedef unsigned long mask_t;
int 	gpio_port_open (const char* path, const char* port_name, 
			uint8_t* offsets, int num_lines, unsigned flags,
			struct gpio_v2_line_config_attribute *attrs, int num_attrs);
struct _port_gpio {
	uint64_t timestamp_ns;
};

mask_t 	gpio_port_get(int req_fd, mask_t mask);
int 	gpio_port_set_reset(int req_fd, mask_t mask_set, mask_t mask_rst);

int 	gpio_port_event(int req_fd,  struct gpio_v2_line_event *event);
void 	gpio_port_close(int req_fd);

int 	gpio_port_set(int req_fd, mask_t mask);
int 	gpio_port_rst(int req_fd, mask_t mask);
int 	gpio_port_config(int req_fd, mask_t mask, unsigned flags, mask_t default_values);

// int 	gpio_detect(int gpio_line);
int 	gpio_line_open(int gpio_line, const char* gpio_name, unsigned int flags);
struct _cnt_gpio {
	uint64_t timestamp_ns;
	uint32_t offset;
	uint32_t line_seqno;
};
// Форматы для логического анализатора
struct _saleae_digital {
	uint8_t id[8];				// "<SALEAE>"
	int32_t version; 			// 0
	int32_t type; 				// 0 (Digital)
	uint32_t initial_state;		// 0 = Low, 1 = High
	double begin_time;
	double end_time;
	uint64_t num_transitions;	// Number of state changes
	double transition_time[0];	// Time of state change in seconds
} __attribute__((packed));
/*! Бинарный формат  Digital Binary Format (Version 1) */
struct _saleae_format_header {
	uint8_t  identifier[8];     // "<SALEAE>"
	uint32_t version;           // 1
	uint32_t type;              // 0 (Digital)
	uint64_t chunk_count;       // Number of data chunks
};
struct _saleae_chunk {
    uint32_t initial_state;     // 0 = Low, 1 = High
    double   sample_rate;       // Samples per second
    double   begin_time;        // Start time in seconds
    double   end_time;          // End time in seconds
    uint64_t num_transitions;   // Number of state changes
	double transition_time[0];	// Time of state change in seconds
};

int  cnt_gpio_open (const char* path,  const char* port_name, uint8_t *offsets, int num_lines);
int  cnt_gpio_read (int req_fd, struct _cnt_gpio* , float* diff);
void cnt_gpio_close(int req_fd);

#endif//_GPIO_V2_H
