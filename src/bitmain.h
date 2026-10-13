#ifndef BITMAIN_H
#define BITMAIN_H
#include <stdint.h>
#include <stdbool.h>
#include <stdatomic.h>
#include <unistd.h>
#include <semaphore.h>
#include <time.h>
#include "board.h" // глобальная конфигурация платы - определения для компиляции
#include "thread.h"// абстракция С11 thread

#if !defined(htole32)
#if (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#  define htole16(x) (x)
#  define htole32(x) (x)
#  define htole64(x) (x)
#  define le16toh(x) (x)
#  define le32toh(x) (x)
#  define le64toh(x) (x)
#  define be16toh(x) __builtin_bswap16(x)
#  define be32toh(x) __builtin_bswap32(x)
#  define be64toh(x) __builtin_bswap64(x)
#  define htobe16(x) __builtin_bswap16(x)
#  define htobe32(x) __builtin_bswap32(x)
#  define htobe64(x) __builtin_bswap64(x)
# elif (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
#  define htole16(x) __builtin_bswap16(x)
#  define htole32(x) __builtin_bswap32(x)
#  define htole64(x) __builtin_bswap64(x)
#  define le16toh(x) __builtin_bswap16(x)
#  define le32toh(x) __builtin_bswap32(x)
#  define le64toh(x) __builtin_bswap64(x)
#  define be16toh(x) __uint16_identity(x)
#  define be32toh(x) __uint32_identity(x)
#  define be64toh(x) __uint64_identity(x)
#  define htobe16(x) __uint16_identity(x)
#  define htobe32(x) __uint32_identity(x)
#  define htobe64(x) __uint64_identity(x)
#else
#error UNKNOWN BYTE ORDER
#endif// __BYTE_ORDER__
#endif// defined(htole32)
// вычисление контрольных сумм: BITMAIN CRC5, CRC8, MODBUS, CAN, CRC16, CRC32; \see crc5.c
uint8_t  crc5(const uint8_t* data, size_t bits);
uint8_t  crc8     (uint8_t  crc, const uint8_t *buffer, size_t len);
uint16_t crc16m   (uint16_t crc, const uint8_t *buffer, size_t len);
uint16_t crc15_can(uint16_t crc, const uint8_t *buffer, size_t len);
uint16_t crc16_itu(uint16_t crc, const uint8_t *buffer, size_t len);
uint32_t crc32    (uint32_t crc, const uint8_t *buffer, size_t len);
// производительная версия \see crc32.c

// Абстракция от операционной системы CMSYS-RTOS
// \see async_queue.c
typedef struct _Event osEvent_t;
struct _Event  {
  int32_t                 status;     ///< status code: event or error information
  union  {// \see union sigval POSIX
    volatile int               signals;     ///< signal flags
  } value;                             ///< event value
};
osEvent_t osSignalWait(uint32_t signal_mask, uint32_t millisec);

enum {
	osEventComplete	=0, //!< завершение работы
	osEventRunning 	=1, 
	osEventWaitAll	=2, //!< ожидание по списку идентификаторов, указывается число идентификаторов 
	osEventSignal   =4, //!< указывается маска сигналов
	osEventTimeout =0x40,//!< ожидане с таймаутом
	osEventQueued	=0x100,
};
typedef void* osMemoryPoolId_t;
typedef int osStatus_t;
//#define ASYNC_SEMA 0
#define ASYNC_ATOMICS 1// использовать очереди с атомарными операциями
#if defined(ASYNC_ATOMICS) || defined(ASYNC_SEMA)
typedef struct _osAsyncQueue osAsyncQueue_t;
#else // иначе использовать очереди из glib
typedef struct _GAsyncQueue osAsyncQueue_t;
#endif
typedef struct _osMemoryPool osMemoryPool_t;
typedef struct _List List_t;
struct _osMemoryPool {
    sem_t sem;      //!< счетчик семафора
    volatile List_t *pool;   //!< Свободные блоки памяти заложены в стек.
};

osAsyncQueue_t* osAsyncQueueNew (void);
void  osAsyncQueueInit(osAsyncQueue_t* queue);
void* osAsyncQueueGet (osAsyncQueue_t* queue, uint32_t timeout);
int   osAsyncQueuePut (osAsyncQueue_t* queue, void* data);
int   osAsyncQueueLen (osAsyncQueue_t* queue);

osMemoryPoolId_t osMemoryPoolNew 	(uint32_t  	block_count, uint32_t  	block_size,	void * mp_array);
void*      osMemoryPoolAlloc(osMemoryPoolId_t mp_id, uint32_t timeout_us);
osStatus_t osMemoryPoolFree (osMemoryPoolId_t mp_id, void* block);
/*! \brief инициализация таймера
	\param timer - таймерный объект
	\param timestamp штамп времени, время выражается в микросекундах, \see osTimestamp()
 */
static inline void timer_start(uint32_t *timer, uint32_t timestamp){
	*timer = timestamp;
}
/*! \brief повторный старт таймера
	\param timer - таймерный объект
	\param timestamp - штамп времени
	\param interval  - интервал таймера выражается в микросекундах
	
	Такой способ запуска обеспечивает неизменную величину интервала и компенсацию ошибки по времени
 */
static inline void timer_restart(uint32_t *timer, uint32_t timestamp, uint32_t interval){
	*timer += interval;
}
/*! \brief проверка условия запуска, завершения интервала
	\param timer - таймерный объект
	\param timestamp - штамп времени
	\param interval  - интервал таймера выражается в микросекундах
	\return true если интревал истек
 */
static inline int timer_expired(uint32_t *timer, uint32_t timestamp, uint32_t interval){
	return (uint32_t)(timestamp - *timer)>=interval;
}
static inline uint32_t timer_interval(uint32_t *timer, uint32_t timestamp, uint32_t interval){
	return interval - (uint32_t)(timestamp - *timer);
}
/*! \brief штамп времени 
 */
static inline uint32_t osTimestamp(){
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec*1000000ULL + (ts.tv_nsec/1000);
}
static inline void osDelay(uint64_t time_us){
    uint64_t timestamp = (uint64_t)time_us*1000;
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    timestamp += ts.tv_nsec;// += (uint64_t)time_us*1000;
	ts.tv_sec  += timestamp/1000000000;
	ts.tv_nsec  = timestamp%1000000000;
//    nanosleep(CLOCK_MONOTONIC, 0/*TIMER_ABSTIME*/, &ts, NULL);

    clock_nanosleep(CLOCK_REALTIME, TIMER_ABSTIME, &ts, NULL);
//    return ts.tv_sec*1000000ULL + (ts.tv_nsec/1000);
}

// Объектная модель устройств
// #include "thread.h" -- использует треды C11
#include "iot_objects.h"

typedef struct _Work 		  Work_t;
typedef struct _brd_scan  HBoard_t;
typedef struct _stream 		Stream_t;

enum _hash_alg {
	/* Основные алгоритмы */
	ALG_SHA256D,		/* SHA-256d          → S/T series */
	ALG_SCRYPT,			/* Scrypt            → L series */
	ALG_X11,			  /* X11               → D series */
	ALG_ETHASH,			/* Ethash / Etchash  → E series */
	ALG_EQUIHASH,		/* Equihash          → Z series */
	ALG_EAGLESONG,	/* Eaglesong         → K  series (CKB) */
	ALG_BLAKE2S,		/* Blake2S           → KA series (KDA) */
	ALG_KHEAVYHASH,	/* kHeavyHash        → KS series (KAS) */
	ALG_BLAKE3,			/* Blake3            → AL series (ALPH) */
	ALG_HANDSHAKE,	/* Blake2b+SHA3      → HS series (HNS) */
	ALG_RANDOMX,		/* RandomX           → X  series (XMR) */
	ALG_BLAKE2B,		/* Blake2B           → A  series (SC)  */
	ALG_BLAKE256,		/* Blake-256 	       → DR series (DCR) */
	ALG_TENSORITY,	/* Tensority         → B  series (BTM) */
	ALG_CRYPTONIGHT,/* CryptoNight       → старые X3 */
	/* Псевдонимы по монетам */
	ALG_BTC  = ALG_SHA256D,
	ALG_BCH  = ALG_SHA256D,
	ALG_LTC  = ALG_SCRYPT,
	ALG_DOGE = ALG_SCRYPT,
	ALG_DASH = ALG_X11,
	ALG_ETC  = ALG_ETHASH,		/* основной для E-серии сейчас */
	ALG_ETH  = ALG_ETHASH,		/* исторический (ETHW и т.п.) */
	ALG_ZEC  = ALG_EQUIHASH,
	ALG_ZEN  = ALG_EQUIHASH,
	ALG_CKB  = ALG_EAGLESONG,
	ALG_KDA  = ALG_BLAKE2S,
	ALG_KAS  = ALG_KHEAVYHASH,
	ALG_ALPH = ALG_BLAKE3,
	ALG_HNS  = ALG_HANDSHAKE,
	ALG_XMR  = ALG_RANDOMX,
	ALG_SC   = ALG_BLAKE2B,
	ALG_DCR  = ALG_BLAKE256,
	ALG_BTM  = ALG_TENSORITY
};
// элементы топологии используемые в настройке
struct _hashboard_topo {
    uint16_t chip_id;       // 0x1362, 0x1366,.. 0x1370 -- идентификатор чипа
    uint16_t small_cores;   // 514 -- число малых ядер = число ядер x число тредов
    uint8_t asic_cores;     //  65, 112, 80, 128 -- число ядер
    uint8_t chain_length;   // 126, 110, 108 ... 180 -- длина цепочки
    uint8_t asics_in_domain;// 2,3,5,7,11 -- число чипов в домене питания
    uint8_t voltage_domains;// 10..60 -- число доменов питания
};
typedef struct _pattern Pattern_t;
struct _pool_hdr {
	uint32_t version;		//!< 0x20000000UL -- версия в концепции version-rolling
	uint8_t prev_hash  [32];//!< предыдущий хеш, должен содрежать множество ноликов
	uint8_t merkle_root[32];//!< хеш составленный от coinbase и дерева хешей
	uint32_t ntime;			//!< время формирования запроса
	uint32_t nbits;			//!< target - числовая характеристика - число бит от начала времен
	uint32_t nonce;			//!< 
	volatile int job_unique_id; //!< уникальный идентификатор задания
  volatile uint8_t job_ref;
} __attribute__((__packed__,aligned(4)));

struct _bm_nonce { // сбор нонсов BTC
	uint32_t nonce;	 // нонс 
  uint8_t  diff;	 // отклонение по времени или сложность
  uint8_t  job_id; // job_id + midstate_num, инкремент job_inc = 4, 8, 16, 24...
  uint16_t version;// поле может отсутствовать в отклике, если длина pdu_len = 6

//  uint32_t timestamp; // метка времени, микросекунды
//  uint32_t ts;
	uint32_t extranonce;// поле задается при формировании задания из coinbase и Merkle-tree
//	uint64_t hashrate;
} __attribute__((__packed__));
#define BRD_DUP_LEN 16 // глубина буфера дублирования nonce
//#define NONCE_BUF_LEN 32
struct _stream { // Communication Device Class
	Object_t instance;
	ObjectProcess_t process;
// класс Stream устройства на линии
	void* fd;//!< файл-дескриптор или идентификатор порта UART
	int (*send)(void* fd, const void *data, size_t len);
	int (*recv)(void* fd, void *data, size_t len);
	int (*ioctl)(void* fd, int option, void *value);
	volatile int running;//!< семафор - подсчет ссылок на процесс
};
#if 0
struct _brd_scan {// структура для S-серии BTC
  struct _stream dev;
// взаимодействие со startum c hashboard_fill
	osAsyncQueue_t* queue;		//!< Очередь приема нонсов, создается stratum_thrd()
  volatile uint32_t flags;	//!< флаги запросов т.к. WORK_UPDATE
	volatile void *job_hdr;   //!< для каждой платы свое представление Work_t -- приватное определение
	volatile void *job_prev;  //!< предыдущее задание - мусор, хранится один цикл, потом удаляется
// идентификация платы параметры цепочки
  struct _hboard_desc* desc;//!< Идентификация платы и топология
  // const char* board_name;   //!< имя платы для топологии
  // const char* board_sn;     //!< серийный номер в описании платы

	uint16_t chip_id;			    //!< идентификатор чипа: 0x1362 -0х1370
  uint8_t  asic_core_num;   //!< число ядер в чипе
  uint8_t  asic_thrd_num;   //!< число тредов (малых ядер) на ядро

	uint8_t  voltage_domains;	//!< число доменов питания в цепочке
	uint8_t  asics_in_domain;	//!< число ASIC-чипов в домене питания
	uint8_t  chain_length;		//!< длина цепочки
// настройки
	 int8_t  asic_interval;		//!< интервал нумерации чипов
	uint8_t  ticket_bits:7;		//!< число бит установленных в Ticket Mask + 32
  uint8_t version_rolling:1;//!< использовать аппаратный режим (выбор формата)
  uint32_t baudrate;		    //!< частота обмена должна быть из списка 12500000,3750000,3000000,1000000,,115740
  // uint16_t sweep_freq_base; //!< базовая частота в МГц
  // uint16_t sweep_freq_step; //!< шаг качания частоты
	//  int8_t	sweep_data[256]; //!< настройка частот по таблице +/- относительно sweep_freq_base
	uint16_t freq_index;	    //!< текущая частота по таблице
	uint16_t freq_target;	    //!< задает  частоту
  uint16_t freq_limit;      //!< ограничение роста частоты
	 int8_t	 freq_adjust[256];//!< подстройка частоты

// фильтрация пакетов
  volatile uint8_t  asic_id;    // сбор данных по адресу чипа
  volatile uint8_t  reg_addr; 	// адрес регистра от которого ожидается прием 
	volatile uint32_t reg_value;	// параметры фильтрации, ожидаемое значение
	volatile uint32_t reg_mask;		// маска регистра
	volatile uint32_t asic_mask[256/32];// маска адресов в отклике
  volatile uint32_t asic_data[256];// сбор данных
  volatile uint16_t core_mask[128];// маска активных ядер, помечается битами, до 16 малых ядер и до 128 больших
// взаимодействие со службой work - рассылки заданий, поиск по job_id
  thrd_t   work_thrd; //!< идентификатор треда
  uint8_t  job_ref   [128/8]; //!< уникальный идентификатор задания пула, назначается по порядку
  uint32_t extranonce[128/8]; //!< кеш значений, иногда меняются
	uint16_t versions  [128];   //!< кеш версий
//  uint32_t job_timestamp[32]; //!< штамп времени запроса
//  uint8_t  *midstates;	//!< данные по хешам 4k буфер, размер буфера = 32*128
//  uint8_t  *hdr_cache;	//!< заголовки запросов, по которым досчитывается хеш 
// статистика приема пакетов
	volatile unsigned int nonce_cnt;// число нонсов за сессию
	volatile unsigned int error_cnt;// обрывки пакетов (не считая ошибки контрольной суммы)
	volatile unsigned int error_crc;// пакеты с ошибкой CRC5
	volatile unsigned int count_rsp;// количество пакетов после фильтрации, адресные запросы
	volatile unsigned int count_dup;// количество повторов, нонсов одинакового содержания
	volatile unsigned int collision;// коллизии, когда получены более одного пакета от одного ASIC-чипа
	volatile uint32_t cores[256/32];// маска ядер в рассылке 0x40 (должна быть по числу ядер)
  
// метрики усредненные
	float  hashrate;		//!< число хешей в секунду
	float  perfomance;	//!< число хешей на гигагерц
	float	 efficiency;	//!< энергоэффективность
	volatile float frequency;		//!< установленное среднее значение тактовой частоты
	volatile float temperature;	//!< средняя температура, заполняет тред ENV
	volatile float clock_avg;		// среднее значение тактовой частоты с использованием Clock Monitor

  //	struct _bm_nonce nonces[16]; 	// храним очередь из N-шт нонсов
	struct _domain_params {// домены питания
		float freq; // средняя частота в домене
		float volts;// среднее напряжение в домене
		float temp; // средняя температура в домене
	} domains[64]; 
  volatile uint64_t  reg_valid;// маска регистров
  volatile uint32_t *reg_cache;// кэш регистров
  struct _Coroutine *coroutines; // сервисные процессы т.к. подстройка частоты
  // статистика и накопление данных
  void* pcap;    // запись нонсов в файл PCAP
  uint8_t  nonces[256*2];     // статистика по чипам и доменам питания (4)
  uint32_t nonce_diff[32];    // число попаданий по битовой сложности
  // автотюнер частот
  uint8_t  weak_count[256];   // число откликов от чипа, по порядку, а не по адресу
  uint32_t weak_mask [256/32];// маска чахлых чипов, которые не влияют на подстройку базовой частоты платы
  uint32_t weak_state[256/32];// маска чахлых чипов, которым требуется реанимация
  uint32_t dead_state[256/32];// маска чипов для которых требуется выполнить reset
  uint32_t slow_state[256/32];// маска чипов у которых замедлена частота
  uint8_t  weak_addr;         // адрес, на котором произошла редукция
};
#else
#define MAX_JOB 16 // размер буфера для поиска заданий по job_id
// структура специфична для ETH/ETC с подключением линий через FPGA FIFO интерфейс
struct _brd_scan {
    struct _stream dev;
// взаимодействие со startum / json_rpc
	osAsyncQueue_t* queue;		//!< Очередь приема нонсов
// идентификация платы параметры цепочки
  struct _hboard_desc* desc;  //!< Идентификация платы и топология
  uint16_t chip_id;	        //!< идентификатор чипа: 0x2280
  uint8_t  asic_core_num;   //!< число ядер в чипе
  uint8_t  chain_length;		//!< длина цепочки
// фильтрация пакетов и сбор данных
    volatile uint8_t  asic_id ; //!< адрес чипа на линии
    volatile uint8_t  asic_reg; //!< номер базового регистра
    volatile uint16_t core_reg; //!< адрес регистра ядра
    volatile uint32_t core_mask[(ASIC_NUM_CORES+15)/16];//!< маска активных ядер, помечается битами, до 16 ядер
    volatile uint32_t core_data[ ASIC_NUM_CORES ];      //!< сохранение регистров для выбранного чипа
    volatile uint32_t core_resp;                        //!< количество ответов на запрос регистра по ядрам
    volatile uint32_t asic_mask[(ASIC_CHAIN_LEN+31)/32];//!< маска адресов ASIC-чипов в отклике
    volatile uint32_t asic_data[ ASIC_CHAIN_LEN ];      //!< сбор данных по цепочке ASIC-чипов
    volatile uint32_t asic_resp;                        //!< количество ответов на запрос регистра по цепочке
// взаимодействие со службой work - рассылки заданий, поиск по job_id
  struct _eth_work {
    volatile uint8_t  hdr_hash[32];
    volatile uint32_t nonce_hi;
  } jobs[MAX_JOB]; //!< история запросов
// метрики / уставки E9pro (BM2280, FIFO)
	uint32_t baudrate;	//!< UART после probe: 3000000
	uint8_t  phy_seq;	//!< EEPROM reserved[0], SerDes
	float    frequency;	//!< МГц, с EEPROM затем живая
	float    temperature;
	float    hashrate;
// статистика приема пакетов
	volatile unsigned int nonce_cnt;//!< число нонсов за сессию
	volatile unsigned int error_cnt;//!< обрывки пакетов (не считая ошибки контрольной суммы)
	volatile unsigned int error_crc;//!< пакеты с ошибкой CRC5
//	volatile unsigned int count_rsp;//!< количество пакетов после фильтрации, адресные запросы
// volatile unsigned int count_dup;// количество повторов, нонсов одинакового содержания
// volatile unsigned int collision;// коллизии, когда получены более одного пакета от одного ASIC-чипа
// статистика и накопление данных
    void* pcap;    //!< запись нонсов в файл PCAP
};
#endif

int  hashboard_work(void* brd_scan);
int  hashboard_scan(void* brd_scan);
void hashboard_scan_init (struct _brd_scan *brd, uint16_t chip_id, int chain_length);
int  hashboard_resp_init (struct _brd_scan *brd, uint8_t reg);
int  hashboard_resp_wait (struct _brd_scan *brd, int chain_length, uint32_t timer_interval_us);
int  hashboard_stat_reset(struct _brd_scan *brd);
typedef	int (*process_cb_t)(void*);
static inline void process_start(Stream_t *dev, process_cb_t _scan){
	if( atomic_fetch_add(&dev->running, 1) ==0 ){// семафор - подсчет ссылок
		thrd_create(&dev->process.thread_id, _scan, dev);
		thrd_yield();
	}
}
static inline int process_unref(Stream_t *dev, int result){
	if( atomic_fetch_sub(&dev->running, 1)==1 ){
		thrd_join(dev->process.thread_id, &result);
  }
	return result;
}

//#define HB_FLAGS_ENUMERATE    (1UL<<0) // установлен режим опроса -- это статус, а не команда -- исключено
#define HB_FLAGS_UNDERVOLTAGE (1UL<<5)
#define HB_FLAGS_FREQ_UPDATE  (1UL<<6) // плата обновила частоту, флаг адресован окружению
#define HB_FLAGS_WORK_UPDATE  (1UL<<7) // протокол уведомляет плату о доступном обновлении задания
#define HB_FLAGS_WORK_REQUEST (1UL<<8) // плата запрашивает обновление задания

enum _brd_status {HB_IDLE, HB_ENUMERATE, 
		HB_VALIDATE, //!< проверка регистров
		HB_RECOVERY, //!< восстановление после сбоя
    // HB_DAG_GENERATE,//!< остановка и генерация DAG файла
		HB_WORK, 
    HB_RESET
};

typedef struct _PSU    PSU_t; 
typedef struct _PWM    PWM_t; 
typedef struct _CNT    CNT_t; 
#if 0
struct _Device {
	Object_t 		instance;
	ObjectProcess_t process;

	const char* location;		//!< размещение
	const char* description;	//!< описание системы
	char* config_file;			//!< конфигурационный файл имя загружается из параметров cli
// Надо спрятать списки в коллекции
	GSList*board_list;			//!< список Хешплат
	GSList*  psu_list;			//!< список БП
	GSList* pool_list;			//!< список всех пулов 
	GSList*  cnt_list;			//!< список счетчиков-расходомеров

	GTree* device_tree;			//!< Дерево устройств для поиска по идентификатору
	GSList* collections;		//!< список папок для структурированного представления
	GTree* classes;				  //!< Классы
	// Method_t methods[32];
};
#endif
struct _Env {
	Object_t 		instance;
	ObjectProcess_t process;
};
enum _Flags {FLAG_RUN =1, FLAG_TEST =2, FLAG_SAVE =4, FLAG_STOP =8};
struct _PSU {
	Object_t 		instance;
	ObjectProcess_t process;
	volatile uint32_t signals;

	void* i2c_hdl;
	int gpio_ena;//req_fd;
	uint16_t id, version;
  uint32_t support;
	float V_min, V_max, V_set, V_off;
	float ramp;
	float volts, current, power;
};
struct _CNT {
	Object_t instance;

	int req_fd;	// дескриптор порта GPIO

	uint64_t timestamp_ns;
	uint32_t line_seqno;
	
	float value_avg;// усредненное значение
	float factor; // puls per second
	float offset;
	uint32_t units;
};
struct _PWM {
	Object_t instance;

	char* 	 path;
	uint16_t port_mask;
	uint16_t period, duty_cycle;//!< длительность цикла в (nsec)
	uint16_t duty_min;//!< минимальная скважность
	uint16_t duty_max;//!< максимальная скважность
};
struct _strategy;   // стратегия управления питанием
struct _hboard_desc {
  char board_name[ 9];        //!< модель хэш-платы
  char board_sn  [18];        //!< серийный номер хэш-платы
  char chip_tech [ 3];	      //!< Технология чипа
  char chip_mark [14];	      //!< Маркировка чипа на корпусе микросхемы
  char chip_bin;			        //!< Категория чипа

  uint16_t  chip_id;          //!< идентификатор чипа 0x1398 0x1362 0x1368
  uint8_t asic_core_num; // число           ядер (65,112, 80,128)
  uint8_t asic_thrd_num; // число тредов на ядро ( 8,  8, 16, 16)

  uint8_t   voltage_domains;  //!< число каскадов питания на плате
  uint8_t   asics_in_domain;  //!< число ASIC-чипов в домене питания
  uint8_t   chain_length;     //!< число ASIC-чипов в цепочке
// топология платы
  uint8_t   chain_rows;       //!< матрица позиций для отображения топологии cols x rows
  uint8_t   chain_cols;       //!< по горизонтали
  uint8_t*  chain_data;       //!< топология платы, нумерация позиций размер массива: rows*cols
  uint8_t   i2c_sensor[2];    //!< адреса датчиков I2C, подключенные на линию через control board
  uint8_t   algorithm;        //!< алгоритм хеша
// отображение параметров EEPROM
  uint16_t pcb_version;	    //!< Версия платы hex 4-digit, fixed point
  uint8_t  pic_version;	    //!< Версия прошивки контроллера
  uint8_t  pic_sensor_type; //!< Тип датчика температуры LM75A (142) или TMP451
  uint8_t  pic_sensor_mask; //!< Маска датчиков температуры
  uint8_t  sweep_freq_step;
  uint16_t sweep_freq_base; //!< Базовая частота чипа при индивидуальной настройке (MHz)
  uint8_t  sweep_data[128]; //!< Упакованные смещения для индивидуальной настройки частот
// параметры для загрузки профиля и параметры оптимизации питания
  struct _strategy* strategy; //!< стратегия управления питанием, общая для всех плат.
  uint32_t chip_mask[256/32]; //!< чипы с особенностями, сказать инвалиды - не политкорректно
};
//! Таблица частот со знаком
static inline int  sweep_data_unpack(uint8_t *data, int idx){
  return (int)((idx&1)?(int8_t)(data[idx>>1]&0xF0):(int8_t)(data[idx>>1] << 4))>>4;
}
#if defined( __arm__ ) && defined(__ARM_FEATURE_SAT)
#include <arm_acle.h>
// если версия компилятора не выше 9, некоторые макросы не определены
#if defined( __GNUC__ ) && (__GNUC__ <= 9)
static inline int32_t __ssat(int32_t x, uint32_t sat_bits){
  int32_t result;
  __asm volatile (
      "ssat %0, %1, %2"
      : "=r" (result)
      : "I" (sat_bits), "r" (x)
      : "cc"
  );
  return result;
}
#endif

#else
// Signed Saturation -- эмуляция операции целочисленного насышения
static inline int32_t __ssat(int32_t x, uint32_t n) {
    const int32_t max =  (1 << (n - 1)) - 1;
    const int32_t min = -(1 << (n - 1));
    if (x > max) return max;
    if (x < min) return min;
    return x;
}
#endif

static inline void sweep_data_pack(uint8_t *data, int idx, int32_t value){
  value = __ssat(value, 4);
  if (idx&1)
    data[idx>>1]  = (data[idx>>1] & 0x0F) | ((value << 4)&0xF0);
  else
    data[idx>>1]  = (data[idx>>1] & 0xF0) | ((value << 0)&0x0F);
}

// опции запуска из командной строки
struct _arch_desc {
  char* board_type;   // D5,D7,D9, L7,L9, E9pro,E11 S15,S17,S17e,S17+, S19,S19a,S19j,S19k,S19xp,S21,S21xp,S21+,S23
  char* board_name;   // имя платы для загрузки файла топологии
  char* chip_name;    // S19:0x1398, S19j:0x1362 S21:0x1368 E9pro:0x2280 E11:0x2282
  int   chip_count;   // длина цепочки, ожидаемая при опросе
  int   voltage_domains; // конфигурация платы по числу доменов питания
};
int hboard_options       (struct _hboard_desc *board, int brd_idx, struct _arch_desc *options);
int hboard_load_topology (struct _hboard_desc *board, int brd_idx);
int hboard_load_profile  (struct _hboard_desc *board, int brd_idx, const char* profile_name);
int hboard_save_profile  (struct _hboard_desc *board, int brd_idx, const char* profile_name);
int hboard_print_profile (struct _hboard_desc *board, int brd_idx);
int hboard_load_eeprom   (struct _hboard_desc *board, int brd_idx, uint8_t eeprom_data[256]);

struct _strategy {
  float voltage_min; // минимальное напряжение питания
  float voltage_max; // максимальное напряжение питания для выбранного v_set
  float voltage_und; // занижение напряжения после установки частоты
  float voltage_bst; // завышение напряжения для верхней частоты. 
  float freq_max;    // максимальная частота для которой действует сплайн
};
/*! Зависимость напряжения от частоты - кубический сплайн
 */
static inline float voltage_spline(struct _strategy* s, float freq){
  float x = freq/s->freq_max;
  return s->voltage_min + (s->voltage_max - s->voltage_min)*x*x*x;
}
/*! Зависимость занижения напряжения от частоты - кубический сплайн
 */
static inline float voltage_spline_und(struct _strategy* s, float freq){
  float x = freq/s->freq_max;
  return s->voltage_und + (s->voltage_bst - s->voltage_und)*x*x*x;
}
// Форматы EEPROM по версиям
struct _EEPROM_v6 {
  uint8_t board_info_version;
  uint8_t algorithm_and_key_version;
  uint8_t board_sn[18];
  uint8_t chip_die[3];
  uint8_t chip_marking[14];
  uint8_t chip_bin;
  uint8_t ft_version[10];
  uint16_t pcb_version;
  uint16_t bom_version;
  uint8_t asic_sensor_type;
  uint8_t sensor_offset[6];
  uint8_t chip_tech[3];
  char 	  board_name[9];
  uint8_t factory_job[24];
  uint8_t pt1_result;
  uint8_t pt1_count;
  uint8_t board_info_crc;
  uint16_t voltage;
  uint16_t frequency;
  uint16_t nonce_rate;
  int8_t pcb_temp_in;
  int8_t pcb_temp_out;
  uint8_t test_version;
  uint8_t test_standard;
  uint8_t pt2_result;
  uint8_t pt2_count;
  char 	  data_padding2[3];
  uint8_t param_info_crc;
  uint16_t sweep_hashrate;
  uint16_t sweep_freq_base;
  uint8_t  sweep_freq_step;
  uint8_t  sweep_level[128];
  uint8_t  sweep_result;
  char 	   data_padding3[1];
  uint8_t  sweep_info_crc;
} __attribute__((__packed__));
struct _EEPROM_v5 {
  uint8_t board_info_version;
  uint8_t algorithm_and_key_version;
  uint8_t board_sn[18];
  uint8_t chip_die[3];
  uint8_t chip_marking[14];
  uint8_t chip_bin;
  uint8_t ft_version[10];
  uint16_t pcb_version;
  uint16_t bom_version;
  uint8_t asic_sensor_type;
  uint8_t asic_sensor_addr[4];
  uint8_t pic_sensor_type;
  uint8_t pic_sensor_addr;
  uint8_t chip_tech[3];
  char board_name[9];
  uint8_t factory_job[24];
  uint8_t pt1_result;
  uint8_t pt1_count;
  uint8_t board_info_crc;
  uint16_t voltage;
  uint16_t frequency;
  uint16_t nonce_rate;
  int8_t pcb_temp_in;
  int8_t pcb_temp_out;
  uint8_t test_version;
  uint8_t test_standard;
  uint8_t pt2_result;
  uint8_t pt2_count;
  char data_padding2[3];
  uint8_t param_info_crc;
  uint16_t sweep_hashrate;
  uint16_t sweep_freq_base;
  uint8_t sweep_freq_step;
  uint8_t sweep_level[128];
  uint8_t sweep_result;
  char data_padding3[1];
  uint8_t sweep_info_crc;
} __attribute__((__packed__));
struct _EEPROM_v0 {
  uint16_t fixture_header;
  uint16_t fixture_version;
  uint8_t hash_board_sn[20];
  uint16_t pcb_version;
  uint16_t bom_version;
  uint8_t temp_sensor_type;
  uint8_t product_id;
  uint16_t crc_test_fixture;
  uint8_t reserved_0[8];
  uint8_t reserved_1[216];
} __attribute__((__packed__));
struct _hashboard_qr_code {
  char factory_job[32];
  char chip_die[16];
  char chip_marking[16];
  char chip_bin[16];
  char chip_ftversion[16];
  char temp_sensor_type[16];
  char hashboard_ctrl_code[16];
  char hashboard_index[16];
};
struct _hashboard_sn {
  char sn_len;
  char board_sn[32];
};
// EEPROM info structure
/*
 * Parse and decrypt EEPROM data
 *
 * Structure (Format 3, verified on S19 Pro):
 *   Byte 0:       0x11 (magic header)
 *   Byte 1:       Data length (0x4A = 74 bytes or 0x42 = 66 bytes)
 *   Bytes 2-N:    Encrypted payload (XXTEA)
 *   Byte 255:     0x5A (trailer marker)
 *
 * Decrypted payload (Format 3):
 *   Offset 0:     Format byte (0x03)
 *   Offset 1-17:  Serial number (17 bytes ASCII)
 *   Offset 18-19: Chip die (2 bytes)
 *   Offset 20-29: Chip marking (10 bytes)
 *   Offset 33:    Chip bin
 *   Offset 34-37: FT version (big-endian uint32)
 *   Offset 45-46: PCB version (big-endian uint16)
 *   Offset 47-48: BOM version (big-endian uint16)
 *   Variable offset based on data_len:
 *     0x42 → offset=5, 0x4A → offset=0
 *   Offset 56-off: Chip tech (2 bytes)
 *   Offset 58-off: Voltage raw (big-endian uint16, multiply by 10 for mV)
 *   Offset 60-off: Frequency (big-endian uint16, MHz)
 */
struct _EEPROM_v3 {// 1398 -- распакованный формат
    uint8_t  eeprom_version;        // Format/header version (1-4)
    char     board_sn[17];          // Board serial number (17 bytes + null)
    char     chip_die[2];           // Chip die code (2 bytes + null)
    char     chip_marking[10];      // Chip marking/model (10 bytes + null)
    uint8_t  chip_bin;              // Chip bin (1-9)
    uint32_t ft_version;            // FT program version (big-endian u32)
    uint16_t pcb_version;           // PCB hardware revision (big-endian)
    uint16_t bom_version;           // BOM version (big-endian)
    uint16_t default_freq;          // Default frequency in MHz (direct value, NOT lookup code)
} __attribute__((__packed__));
struct eeprom_tuning_result_t {
  uint8_t freq[48];
  uint16_t voltage;
  uint32_t hash_rate;
} __attribute__((__packed__, aligned(2)));
struct _EEPROM_v2{// Формат T17e Более ранний формат
  uint16_t fixture_header;
  uint16_t fixture_version;
  uint8_t hash_board_sn[20];
  uint16_t pcb_version;
  uint16_t bom_version;
  uint8_t temp_sensor_type;
  uint8_t product_id;
  uint16_t crc_fixture;
  uint8_t reserved_0[8];
  uint16_t cgminer_header;
  struct eeprom_tuning_result_t tuning_ret[3];
  uint16_t crc_cgminer;
  uint8_t reserved_1[50];
} __attribute__((__packed__));;
struct _EEPROM
{
    uint8_t eeprom_version;           	  // 0 : 3, 4, 5, 6
    uint8_t algorithm_and_key_version;    // 1 : 1 или 2
    char board_sn[18];                    // 2-19  	: серийный номер платы 
    char chip_die[3];                     // 20-22 	:
    char chip_marking[14];                // 23-36	: 
    uint8_t chip_bin;                     // 37 	: категория качества
    char ft_version[10];                  // 38-47
    uint16_t pcb_version;                 // 48-49
    uint16_t bom_version;                 // 50-51
    uint8_t asic_sensor_type;             // 52
    uint8_t asic_sensor_addr[4];          // 53-56  : в версии 6 до 6 сенсоров 
    uint8_t pic_sensor_type;              // 57
    uint8_t pic_sensor_addr;              // 58
    char chip_tech[3];                    // 59-61	: технология чипов
    char board_name[9];                   // 62-70	: 
    char factory_job[24];                 // 71-94	:
    uint8_t pt1_result;                   // 95
    uint8_t pt1_count;                    // 96
    uint8_t board_info_crc;               // 97 	: physical test 1 crc5 от [0..96]
    uint16_t voltage;                     // 98-99 	: номинальное напряжение
    uint16_t frequency;                   // 100-101: номинальная частота чипа (МГц)
    uint16_t nonce_rate;                  // 102-103
    int8_t pcb_temp_in;                   // 104
    int8_t pcb_temp_out;                  // 105
    uint8_t test_version;                 // 106
    uint8_t test_standard;                // 107
    uint8_t pt2_result;                   // 108
    uint8_t pt2_count;                    // 109
    uint8_t reserved[3];                  // 110-112
    uint8_t param_info_crc;               // 113	: physical test 2 crc5 от [98..112]
    uint16_t sweep_hashrate;              // 114-115
    uint16_t sweep_freq_base;             // 116-117: в версии 5 и 6
    uint8_t  sweep_freq_step;             // 118	: в версии 5 и 6
    uint8_t sweep_level[128];             // 119-246
    uint8_t sweep_result;                 // 247
    uint8_t reserved4;                    // 248
    uint8_t sweep_crc;                    // 249	: sweep crc5 от [114..248]
    uint8_t reserved5[6];                 // 250-255
} __attribute__((__packed__));
typedef struct _EEPROM EEPROM_t;
int decode_eeprom(uint8_t *data, size_t dlen);
void print_eeprom_structure(const EEPROM_t *eeprom, int verbose);

void hbrd_defaults(HBoard_t *hb);
void hbrd_fill_from_eeprom(HBoard_t *hb, const EEPROM_t *ee);
void hbrd_fill_from_probe(HBoard_t *hb, uint16_t asic, unsigned chips, uint32_t baud);

/*! \brief компактное определение Co-routine 
	Co-routine - кооперативная многозадачность. 
	Реализация ориентирована на загрузку общей линии сбора данных. 
	Процедуры должны выполнять одно действие, выдавать одну команду на линию. Процедуры разделены на стадии, 
		стадия может включать номер цикла и другие параметры. Если стадия финальная, процедура возвращает (0), тогда процедура считается завершенной. 
		Запуск процедуры производится в начальной стадии (0)
 */
typedef struct _Coroutine osCoroutine_t;
typedef intptr_t (*CoFunc)(Stream_t* dev, osCoroutine_t* svc);
struct _Coroutine {
	struct _Coroutine * next;
	struct _Wait {
		uint32_t timestamp;
		uint32_t interval;
	} wait;
	CoFunc 	 func;
	intptr_t result;
};
/*! \brief Создать процедуру */
static inline
int coroutine_create(struct _Coroutine **list, struct _Coroutine * svc, uint32_t timestamp, uint32_t interval){
	svc->wait.timestamp = timestamp;
	svc->wait.interval = interval;
	svc->result = 0;
	svc->next = *list;
	*list = svc;
	return 0;
}
/*! \brief Выкинуть процедуру из списка */
static inline
void coroutine_exit(struct _Coroutine **list, struct _Coroutine * svc){
	while (*list) {
		if (svc==*list) {
			*list = svc->next;
			break;
		} 
		list = &(*list)->next;
	}
}
intptr_t hashboard_asic_dummy      (Stream_t * dev, struct _Coroutine * svc);
intptr_t hashboard_asic_frequence  (Stream_t * dev, struct _Coroutine * svc);
intptr_t hashboard_asic_recovery   (Stream_t * dev, struct _Coroutine * svc);
#endif// BITMAIN_H
