/*!	\file r3_driver.h
	\brief Интерфейс подмены IO stream driver
*/
#ifndef R3_DRIVER_H
#define R3_DRIVER_H

#include <stdint.h>
#include <stddef.h>
/*	TIOCSBRK, 	// turn break on
	TIOCCBRK, 	// turn break off
	TCGETS, 	// Get the current serial port settings
	TCSETS, 	// Set the current serial port settings
    TIOCINQ,    // Get the number of bytes in the input buffer.
    TIOCOUTQ,   // Get the number of bytes in the output buffer.
	*/
// опции
enum {
	DEV_SEND_ENCAPSULATED_COMMAND=0,// вложенный трафик используется для управления по I2C
	DEV_GET_ENCAPSULATED_RESPONSE=1,
    DEV_SET_COMM_FEATURE    =2,
    DEV_GET_COMM_FEATURE    =3,
    DEV_CLEAR_COMM_FEATURE  =4,

    DEV_SET_LINE_CODING     =0x20,  //!< Кодирование линии, в т.ч. Baudrate, Parity, StopBits
	DEV_GET_LINE_CODING     =0x21,  //!< Кодирование линии
	DEV_SET_CONTROL_LINE_STATE=0x22,
	DEV_SEND_BREAK          =0x23,      //!< Отослать на линию сброс,

    DEV_SET_BAUDRATE,       //!< Изменить параметры линии см. код 0x20
/* ioctl FIONREAD, TIOCINQ, TIOCOUTQ, TCFLSH, TIOCSERGETLSR - buffer count and flushing
 */
    DEV_FLUSH_OUTPUT_BUFFER,//!< Очистить буфер данных 
    DEV_COUNT_OUTPUT_BUFFER,//!< Get the number of bytes in the output buffer
    DEV_COUNT_INPUT_BUFFER, //!< Get the number of bytes in the output buffer
    DEV_DUPFD_INPUT_BUFFER, //!< дублировать доступ на чтение
    DEV_DUPFD_CLOSE,        //!< закрыть просмотр входного буфера

	DEV_SET_ETHERNET_MULTICAST_FILTERS =0x40,// [USBECM1.2] 
	DEV_SET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER =0x41,// [USBECM1.2] 
	DEV_GET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER =0x42,// [USBECM1.2] 
	DEV_SET_ETHERNET_PACKET_FILTER  =0x43,// [USBECM1.2] 
	DEV_GET_ETHERNET_STATISTIC      =0x44,// [USBECM1.2]
// Network Control Model
    DEV_GET_NTB_PARAMETERS    =0x80,// [USBNCM1.0] 
    DEV_GET_NET_ADDRESS       =0x81,// [USBNCM1.0] The EUI-48 address, in network byte order
    DEV_SET_NET_ADDRESS       =0x82,// [USBNCM1.0]  
    DEV_GET_NTB_FORMAT        =0x83,// [USBNCM1.0] NTB16 or NTB32
    DEV_SET_NTB_FORMAT        =0x84,// [USBNCM1.0] 
    DEV_GET_NTB_INPUT_SIZE    =0x85,// [USBNCM1.0] 4 or 8
    DEV_SET_NTB_INPUT_SIZE    =0x86,// [USBNCM1.0] 
    DEV_GET_MAX_DATAGRAM_SIZE =0x87,// [USBNCM1.0] 
    DEV_SET_MAX_DATAGRAM_SIZE =0x88,// [USBNCM1.0] 
    DEV_GET_CRC_MODE          =0x89,// [USBNCM1.0] CRC - appended?
    DEV_SET_CRC_MODE          =0x8A,// [USBNCM1.0]
    DEV_GET_EXTENDED_CAPABILITY_MODE =0x8B,// [USBNCM1.1] 
    DEV_SET_EXTENDED_CAPABILITY_MODE =0x8C,// [USBNCM1.1] 
    DEV_GET_EXTENDED_CAPABILTIES     =0x8D,// [USBNCM1.1] 
    DEV_GET_EXTENDED_FEATURE         =0x8E,// [USBNCM1.1] 
    DEV_SET_EXTENDED_FEATURE         =0x8F,// [USBNCM1.1]
// Параметры USB
	DEV_GET_SERIAL_NUMBER,  //!< Серийный номер контрольной платы
	DEV_NUM_INTERFACES,     //!< Число интерфейсов поддерживаемых контролькой
	DRV_DATA_INTERFACE,     //!< Получить ссылку на DATA интерфейс
    DEV_CAPABILITIES,       //!< 
	DEV_DESCRIPTOR
};
enum {
    ACM_FEATURE_ABSTRACT_STATE =1, //!< Биты 2-15 не определены, d0=Idle Setting, d1=Data Multiplexed State
    ACM_FEATURE_COUNTRY_SETTING=2,
};
// 6.4.2 Abstract Control Model Notifications
enum {
    ACM_IND_NETWORK_CONNECTION  =0x00,
    ACM_IND_RESPONSE_AVAILABLE  =0x01,
    ACM_IND_SERIAL_STATE        =0x20
};

/* cdc acm line coding structure */
typedef struct _line_coding LineCoding_t;

struct _line_coding {
    uint32_t dwDTERate;                   /*!< data terminal rate */
    uint8_t  bCharFormat;                 /*!< stop bits  0: 1 Stop bit  1: 1.5 Stop bits  2: 2 Stop bits */
    uint8_t  bParityType;                 /*!< parity */
    uint8_t  bDataBits;                   /*!< data bits */
};
/* cdc acm line coding structure */
typedef struct _line_coding acm_line;
/* USB standard device request structure */
typedef struct _usb_req {
    uint8_t           bmRequestType;  /*!< type of request */
    uint8_t           bRequest;       /*!< request of setup packet */
    uint16_t          wValue;         /*!< value of setup packet */
    uint16_t          wIndex;         /*!< index of setup packet */
    uint16_t          wLength;        /*!< length of setup packet */
	uint8_t data[0];
} usb_req;


struct _R3BusDriver {
	void* (*init) (const char* hostname, const char* port);
	int   (*send) (void* res, const void *buffer, size_t size);
	int   (*recv) (void* res, void *buffer, size_t size);
	void  (*close)(void* res);
    int   (*ioctl)(void* res, int option, /* intptr_t */void* value);
};
typedef struct _R3BusDriver R3BusDriver;
extern R3BusDriver r3_tcp_driver;
extern R3BusDriver r3_tls_driver;
extern R3BusDriver r3_starttls_driver;
extern R3BusDriver r3_udp_driver;
extern R3BusDriver r3_usb_driver;
extern R3BusDriver r3_libusb_driver;
extern R3BusDriver r3_libusb_cdc_driver;
extern R3BusDriver r3_tty_driver;// tty linux
extern R3BusDriver r3_i2c_driver;// i2c linux 
extern R3BusDriver r3_rs485_driver;
extern R3BusDriver r3_rs232_driver;
extern R3BusDriver r3_pcap_driver;
extern R3BusDriver r3_multicast_sender_driver;
extern R3BusDriver r3_multicast_driver;
extern R3BusDriver r3_fpga_fifo_driver;
/*! в нашей концепции мы предполагаем выполнение запросов с маршрутизацией между интерфейсами
Адрес включает уникальный номер сети, адрес, тип общей шины. Выбор адреса сопоставляется с драйвером
 */
typedef struct _DevAddress DevAddress_t;
struct _DevAddress {
    uint16_t network_id;
    uint8_t  address[2];

    const R3BusDriver* drv;//!< драйвер устройства передачи данных
    void* handler; //!< ссылка на устройство
};
typedef struct _DevInstance Dev_t;
struct _DevInstance {
    DevAddress_t da;//!< адрес устройства, включает маршрутную информацию: идентификатор сети, адрес на линии
    int (*cmd_send)(void* hdl, DevAddress_t* da, uint16_t address, uint8_t* pdu, size_t len);
    int (*cmd_recv)(void* hdl, DevAddress_t* da, uint16_t address, uint8_t* pdu, size_t resp_len);

    struct {
        uint8_t* dat;
        uint32_t len;
    }transfer;
};

#endif
