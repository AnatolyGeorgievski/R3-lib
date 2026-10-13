#ifndef _BOARD_H
#define _BOARD_H

#define BOARD_NAME "zynq7020"

#define BOARD_GPIO_V2       // использовать Linux GPIO v2 вместо sysfs
#undef  BOARD_GPIO_SYSFS    // использовать sysfs

#define BOARD_UART_FPGA     // реализуется через FPGA
#undef  BOARD_PLUG_FPGA     // линии PLUG могут быть подключены через FPGA или GPIO
#undef  BOARD_RST_FPGA      // линии PLUG могут быть подключены через FPGA или GPIO
#define BOARD_PSU_FPGA      // реализуется через FPGA
#define BOARD_FAN_FPGA      // измерение скорости вентиляторов через FPGA
#define BOARD_PWM_FPGA      // частота вентиляторов задается   через FPGA

#define HBOARD_NAME "BEE50XXX"
#define HBOARD_ALG  ALG_ETHASH

#define CTRL_NUM_CHAIN 2    // число портов (цепочек ASIC-чипов) на контрольной плате

#define ASIC_CHIP 0x2280    // цель сборки E9pro
#define ASIC_CHAIN_LEN 8    // число ASIC чипов на плате
#define ASIC_NUM_CORES 16   // число ядер в ASIC-чипе
#define ASIC_NUM_LANES 4    // число линий HS UART RX + TX, всего 8 линий

// Смещение банков и число pio per bank 'gpiochipN'
// Сохранена нумерация пинов из прошивки Antminer
#define GPIO_BANK_OFFS  906 // смещение номера gpio в gpiochipN
#define GPIO_BANK_SIZE  128 // MIO  - через CPU   0..53
                            // EMIO - через FPGA 54..117

#define GPIO_PLUG0      964 // обнаружение платы на первом канале
#define GPIO_PLUG1      965 // обнаружение платы на втором канале
#define GPIO_RESET0     962 // линия сброса на первом канале
#define GPIO_RESET1     961 // линия сброса не втором канале

#define GPIO_RST_PINS  GPIO_RESET0,GPIO_RESET1
#define GPIO_PLUG_PINS GPIO_PLUG0, GPIO_PLUG1

// Сигналы GPIO_RESETn могут быть подключены через FPGA или через порты GPIO
#define I2C_PATH    "/dev/i2c-0" // путь для опроса PIC, EEPROM и датчиков температуры
#define I2C_PATH_1  "/dev/i2c-1" // путь для опроса PIC, EEPROM и датчиков температуры

#define GPIO_PSU_ENA    907 // используется на zynq7007
// Это для платы Zynq_7020 (BM1798)
#define GPIO_LED_RED    943 // лампочки - индикация работы красный светодиод
#define GPIO_LED_GREEN  944 // лампочка - индикация работы зеленый светодиод

#define GPIO_KEY_RESET     953 // кнопка RESET на панели
#define GPIO_KEY_IPREPORT  957 // MIO=51 кнопка идентификации
#define GPIO_KEY_PS2PL_RST 999 // линия RESET от PS к PL (FPGA)

#endif//_BOARD_H