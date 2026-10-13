#ifndef IoT_OBJ_H
#define IoT_OBJ_H
#include <stdint.h>
#include "thread.h"

typedef struct _GSList GSList;
typedef struct _GTree  GTree;

enum _ObjectType {// Идентификаторы типа ресурса в BACnet
ANALOG_INPUT = 0,
ANALOG_OUTPUT = 1,
ANALOG_VALUE = 2,
BINARY_INPUT = 3,
BINARY_OUTPUT = 4,
BINARY_VALUE = 5,
CALENDAR = 6,
COMMAND = 7,
_DEVICE = 8,
EVENT_ENROLLMENT = 9,
_FILE = 10,
_GROUP = 11,
LOOP = 12,
MULTI_STATE_INPUT = 13,
MULTI_STATE_OUTPUT = 14,
_NOTIFICATION_CLASS = 15,
PROGRAM = 16,
SCHEDULE = 17,
AVERAGING = 18,
MULTI_STATE_VALUE = 19,
TREND_LOG = 20,
LIFE_SAFETY_POINT = 21,
LIFE_SAFETY_ZONE = 22,
ACCUMULATOR = 23,
PULSE_CONVERTER = 24,
EVENT_LOG = 25,
GLOBAL_GROUP = 26,
TREND_LOG_MULTIPLE = 27,
LOAD_CONTROL = 28,
STRUCTURED_VIEW = 29,
ACCESS_DOOR = 30,
TIMER = 31,
ACCESS_CREDENTIAL = 32,
ACCESS_POINT = 33,
ACCESS_RIGHTS = 34,
ACCESS_USER = 35,
ACCESS_ZONE = 36,
CREDENTIAL_DATA_INPUT = 37,
NETWORK_SECURITY = 38,
BITSTRING_VALUE = 39,
CHARACTERSTRING_VALUE = 40,
DATE_PATTERN_VALUE = 41,
DATE_VALUE = 42,
DATETIME_PATTERN_VALUE = 43,
DATETIME_VALUE = 44,
INTEGER_VALUE = 45,
LARGE_ANALOG_VALUE = 46,
OCTETSTRING_VALUE = 47,
POSITIVE_INTEGER_VALUE = 48,
TIME_PATTERN_VALUE = 49,
TIME_VALUE = 50,
NOTIFICATION_FORWARDER = 51,
ALERT_ENROLLMENT = 52,
CHANNEL = 53,
LIGHTING_OUTPUT = 54,
BINARY_LIGHTING_OUTPUT = 55,
NETWORK_PORT = 56,
ELEVATOR_GROUP = 57,
ESCALATOR = 58,
LIFT = 59,
// Дополнение в enum _ObjectType
STAGING_LOOP = 60,
AUDIT_LOG = 61,
AUDIT_REPORTER = 62,
OCTETSTRING_VALUE_MULTIPLE = 63,
CHARACTERSTRING_VALUE_MULTIPLE = 64,
INTEGER_VALUE_MULTIPLE = 65,
POSITIVE_INTEGER_VALUE_MULTIPLE = 66,
BITSTRING_VALUE_MULTIPLE = 67,
ENUMERATED_VALUE_MULTIPLE = 68,
DATETIME_VALUE_MULTIPLE = 69,
DATE_VALUE_MULTIPLE = 70,
TIME_VALUE_MULTIPLE = 71,
OBJECT_IDENTIFIER_VALUE_MULTIPLE = 72,
// Инфраструктурные и энергетические объекты
STAGE = 73,
TIMER_MUTATION = 74,
ENERGY_METER = 75,
POWER_METER = 76,
ELECTRICAL_PHASE = 77
// BACnet (ISO 16484-5), OCF (Open Connectivity Foundation / ISO/IEC 30118) и спецификации CBOR (RFC 8949)

};

#define CLASS_NAMES CN(null),CN(bool),CN(uint),CN(sint),CN(sdnv),CN(real),CN(bstr),CN(tstr),\
	CN(bits),CN(enum),CN(array(uint)),CN(array(sint)),CN(oid),CN(choice),CN(undef),CN(any)
enum _IOT_TYPE { // в точности соответствует типам данных в протоколе BACnet и EV-1.0
/*
	_TYPE_NULL	        =0x0,
	_TYPE_BOOLEAN       =0x1,
	_TYPE_UNSIGNED      =0x2,
	_TYPE_INTEGER       =0x3,
	_TYPE_REAL	        =0x4, -- _TYPE_SDNV
	_TYPE_DOUBLE 		=0x5,
	_TYPE_OCTETS    	=0x6,
	_TYPE_STRING    	=0x7,
	_TYPE_BIT_STRING	=0x8,
	_TYPE_ENUMERATED	=0x9,
	_TYPE_DATE			=0xA,
	_TYPE_TIME			=0xB,
	_TYPE_OID           =0xC,
	_TYPE_CHOIСE	    =0xD, // выбор варианта кодирования
	_TYPE_ANY           =0xF, // любой тип, предполагает вложенное кодирование
*/
#define LL(x) ((x)<<4)// два бита на размер типизованных массивов
//#define LL(x) (x<<0)
//#define LE 	(1<<2)
// 1 - signed - сопряженный тип
// 2 - выравнивание на байт
// 4 - тип _FloatN   +1
// 8 - векторный тип
_TYPE_NULL	        =0x0,
_TYPE_BOOL	        =0x1,
_TYPE_UINT	        =0x2,
_TYPE_SINT	        =0x3,
_TYPE_SDNV	        =0x4,// из чисел SDNV можно составить вектор [RFC6256]
_TYPE_REAL	        =0x5,// вещественные числа
_TYPE_BSTR	        =0x6,// кодирование HEX
_TYPE_TSTR	        =0x7,// кодирование UTF8
_TYPE_BITS			=0x8,// 8+0 битовая строка, флаги
_TYPE_ENUM			=0x9,// 8+1
// ARRAY_OF(UINT8)	=0xA,
// ARRAY_OF(SINT8)	=0xB,
_TYPE_OID			=0xC,// идентификатор ресурса 8(array)+4(sdnv) 
_TYPE_CHOICE		=0xD,// структура с идентификатором формата UNION (выбор кодирования), используется в схеме
// ARRAY_OF(BSTR)	=0xE,// 8+6 массив байтовых строк?
// _TYPE_ANY		=0xF,// произвольный элемент данных, используется в схеме

_TYPE_BASE			=0x07,// маска базового типа данных
_TYPE_ARRAY			=0x08,// Вектор-типизованный массив-маска
_TYPE_LL			=0x30,// маска размера данных
// _TYPE_E				=0x40,// маска порядка следования байт ENDIAN
_TYPE_PACKED		=0x40,// применяется упаковка данных, применяется в сочетании с базовыми типами и массивами
// Typed arrays [RFC8746]
_TYPE_UINT8  		=0x02,//	#6.64-big endian, #6.68 little endian
_TYPE_UINT16 		=0x12,//	#6.65-big endian,
_TYPE_UINT32		=0x22,//	#6.66-big endian,
_TYPE_UINT64		=0x32,//	#6.67-big endian,

_TYPE_SINT8  		=0x03,//	#6.72-big endian, #6.76 reserved (saturated)
_TYPE_SINT16		=0x13,//	#6.73-big endian, #6.77 little endian
_TYPE_SINT32		=0x23,//	#6.74-big endian, #6.78 little endian
_TYPE_SINT64		=0x33,//	#6.75-big endian, #6.79 little endian

_TYPE_HALF			=0x05,//	#6.80-big endian, #6.84 little endian
_TYPE_FLOAT			=0x15,//	#6.81-big endian, #6.85 little endian
_TYPE_DOUBLE		=0x25,//	#6.82-big endian, #6.86 little endian
_TYPE_FLT128		=0x35,//	#6.83  м.б. long double = F64, F64x, F128
// конструктивные типы
_TYPE_STRU			=0x20,// короткий синоним
_TYPE_STRUCT		=0x20,// 
_TYPE_LIST			=0x40,// односвязный список структурированных данных
_TYPE_DATA_LIST		=0x50,// все элементы одного типа
_TYPE_STRUCT_PTR	=0x60,// указатель на структуру
_TYPE_DATASET		=0x70,// репозиторий с деревом поиска по идентификатору OID (BTREE), упорядоченное хранение
// для доступа к ресурсу используется фильтр из атрибутов `rt`,`idx`,`sz` или `n`, 
// поддерживается траверс (перебор по порядку идентификаторов) траверс чтение элементов с начала и с конца списка.

// форматы бинарных строк (декодирование)
_TYPE_BSTR_HEX		=0x06,
_TYPE_BSTR_BIGNUM	=0x16,// 	#7.2 unsigned bignum
						  //	#7.3   signed bignum
_TYPE_BSTR_CBOR		=0x26,//	.24 byte string
_TYPE_BSTR_CBOR_SEQ	=0x36,// 	.63	byte string
// форматы текстовых строк (декодирование)
_TYPE_TSTR_UTF8		=0x07,//    -
_TYPE_TSTR_UREF		=0x17,
_TYPE_TSTR_RES1		=0x17,//	#6.31 (резерв) uri-reference
_TYPE_TSTR_URI		=0x27,//	#6.32
_TYPE_TSTR_BASE64U	=0x37,//	#6.33
_TYPE_TSTR_BASE64 	=0x47,// 	#6.34
_TYPE_TSTR_REGEXP	=0x57,//	#6.35
_TYPE_TSTR_MIME		=0x67,//	#6.36
_TYPE_TSTR_UUID	 	=0x77,// 	#6.37	[RFC9562]

_TYPE_CBOR_FALSE 	=0xF4,// 	#7.21	
_TYPE_CBOR_TRUE	 	=0xF5,// 	#7.21	
_TYPE_CBOR_NULL	 	=0xF6,// 	#7.22
_TYPE_CBOR_UNDEF 	=0xF7,//	#7.23

// _TYPE_BSTR_IPv4		=0x2E,//	#.52	byte string or array	IPv4, [prefixlen,IPv4], [IPv4,prefixpart]	[RFC9164]	
// _TYPE_BSTR_IPv6		=0x4E,//	#.54	byte string or array	IPv6, [prefixlen,IPv6], [IPv6,prefixpart]
// Дополнение в enum _IOT_TYPE для соответствия RFC 8949 / IANA Registry
_TYPE_CBOR_TAG_DATETIME = 0xC0, // Тег 0: Строка даты/времени по ISO 8601
_TYPE_CBOR_TAG_EPOCH    = 0xC1, // Тег 1: Интенсивный Epoch timestamp (uint/real)
_TYPE_CBOR_TAG_BIGNUM_U = 0xC2, // Тег 2: Unsigned bignum
_TYPE_CBOR_TAG_BIGNUM_S = 0xC3, // Тег 3: Negative bignum
_TYPE_CBOR_TAG_DEC_FRAC = 0xC4, // Тег 4: Decimal fraction (для фиксированной точки)
_TYPE_CBOR_TAG_BIGFLOAT = 0xC5, // Тег 5: Bigfloat (критично для весов ИИ со сверхшироким диапазоном)

// Сетевые теги по RFC 9164 (взамен жестких масок)
_TYPE_CBOR_TAG_MAC      = 0x30, // Глобальный тег 48 (для интерфейсов netlink)
_TYPE_CBOR_TAG_IPv4     = 0x34, // Глобальный тег 52
_TYPE_CBOR_TAG_IPv6     = 0x36, // Глобальный тег 54

_TYPE_UNDEF			=0x7F,
};

#define ARRAY_OF(id) (_TYPE_##id|_TYPE_ARRAY)
#define IS_ARRAY(p) ((p)->type&_TYPE_ARRAY)
#define IS_LIST(p)  ((p)->type==_TYPE_LIST)
#define IS_PTR(p)   ((p)->type==_TYPE_STRUCT_PTR)
// упаковка применяется только к signed и unsigned: (_TYPE_PACKED|_TYPE_UINT) = 0x42 / 0x43 -- битовые поля
#define PACKED(x) (((x)&_TYPE_PACKED)!=0)
/*! (сокр. Object Identifyer) состоит из идентификтора типа ресурса и уникального номера, 
	вместе образуют уникальный локальный идентификатор объекта */
#define OID(rtype, ins) (((rtype)&0x3FF)|((ins)<<10))
#undef UNDEF
#define UNDEF 0x3FFu /* rtype не в NS: тип не назначен */
#define OID_UNDEF OID(UNDEF, ~0u) /* канон создания: OID(rtype,~0), здесь rtype=UNDEF */
//! (сокр. instance)
#define INS(oid) 		 ((oid)>>10)
//! (сокр. resource type)
#define  RT(oid) 		 ((oid)&0x3FF)



typedef struct _Object 			Object_t; 
typedef struct _Device 			Device_t; // класс - устройства
typedef struct _Method 			Method_t; 
// typedef struct _Applet 			Module_t; 
// typedef struct _Applet			Applet_t; // mcp tool
typedef struct _Tool 			Tool_t; 
typedef struct _Prompt			Prompt_t;
typedef struct _Resource		Resource_t;
typedef struct _Template		Template_t;
typedef struct _ObjectClass 	ObjectClass_t;
typedef struct _ObjectProperty 	ObjectProperty_t;
typedef struct _ObjectProcess 	ObjectProcess_t;// класс "процессы", pushable
typedef struct _ObjectDevice 	ObjectDevice_t;	// копия параметров устройства для кеширования запросов
typedef struct _ObjectSensor	ObjectSensor_t; // класс "датчики", observable


typedef int (*Method_cb)(Object_t*, void*);
struct _Method {
	char* name;
	Method_cb func;
};
struct _Resource {
	const char* uri;
	const char* mime_type;
};
struct _Template {
	const char* uri_template;
	const char* mime_type;
};
// struct _Applet {
// 	const char* title;
// 	const char* description; // usage
// };
struct _Tool {
	const char* title;
	const char* description; // usage
	const char*  inputSchema;// json schema
	const char* outputSchema;//
};
struct _Prompt {
	const char * description;// jinja template
	const GSList* arguments;
};

#define CL_POLICY_DISCOVERABLE	(1<<0)
#define CL_POLICY_OBSERVABLE 	(1<<1)
#define CL_POLICY_PUSHABLE 		(1<<2)
// команды процессу через ObjectProcess_t::signals
#define PROC_SIGNAL_PROBE		(1<<0)
#define PROC_SIGNAL_RUN			(1<<1)
#define PROC_SIGNAL_STOP		(1<<2)
#define PROC_SIGNAL_SAVE		(1<<3)

struct _ObjectClass {
	const char* rt; 	 	//!< имя типа ресурса 'rt'
//	const char**   ifs;  	//!< список поддерживаемых интерфейсов настройки
	const char**   ns;   	//!< список поддерживаемых имен параметров, порядок имен соответствует нумерации параметров
//	const uint8_t* rts_m;	//!< свойства ресурса обязательные
	const uint16_t sz;		//!< число параметров объекта, длина списка ns
	const uint16_t size;	//!< размер структуры в памяти
	const uint16_t policy;	//!< флаги, 1:discoverable 2:observable 3:pushable -- способы взаимодействия
	volatile int *ins_unique;// ссылка на счетчик проявлений
	const ObjectProperty_t *rep;//!< представление свойств объекта

	Method_t* methods;		//!< список методов
// методы:
	Object_t* 	(*ctor)  (Object_t*, void* config_list);// конструктор класса
	void 		(*notify)(Object_t*, int signo/*, union sigval*/);// отправка сигнала треду (процессу)
	void 		(*save)	 (Object_t*, void* config_node);// сохранить конфигурацию
	Object_t*	(*dtor)  (Object_t*);// деструктор  класса, не удаляет структуру, удаляет только списки
};

/*! Обеспечиваем совместимость объектной модели с BACnet и OCF. Объектная модель
   Поле			Тип (BACnet)		R/W 
Object_Identifier BACnetObjectIdentifier R
Object_Name 	CharacterString 	R
Object_Type 	BACnetObjectType 	R
Property_List	BACnetPropertyIdentifier*
Status_Flags 	BACnetStatusFlags 	R
Event_State  	BACnetEventState 	R
Event_Timestamps BACnetTimeStamp[3] -- метка времени, когда произошел переход в состояние {NORMAL, FAULT, OUT_OF_SERVICE}

*/
struct _Object {// любой ресурс содержит данный набор полей
	uint32_t oid;	// уникальный идентификатор объекта в формате sdnv
	const char* name;
	const struct _ObjectClass *cl;
	const ObjectProperty_t* property_list;// вместо этого мог бы быть класс объекта
	uint8_t data[];

//	unsigned  Status_Flags:4;// {IN_ALARM, FAULT, OVERRIDDEN, OUT_OF_SERVICE}
//	unsigned  Event_State :4;// {NORMAL, fault, offnormal, high-limit, low-limit, life-safety-alarm (5), ...
//  
};
/* MCP+LD: Object + value, not a field of Object.
 * analog REAL, binary BOOL, multi-state UINT, timer value+state, value RTs as needed. */
typedef struct _AnalogInput            AnalogInput_t;
typedef struct _AnalogOutput           AnalogOutput_t;
typedef struct _AnalogValue            AnalogValue_t;
typedef struct _BinaryInput            BinaryInput_t;
typedef struct _BinaryOutput           BinaryOutput_t;
typedef struct _BinaryValue            BinaryValue_t;
typedef struct _MultiStateInput        MultiStateInput_t;
typedef struct _MultiStateOutput       MultiStateOutput_t;
typedef struct _MultiStateValue        MultiStateValue_t;
typedef struct _Timer                  Timer_t;
typedef struct _CharacterStringValue   CharacterStringValue_t;
typedef struct _DateTimeValue          DateTimeValue_t;
typedef struct _DateValue              DateValue_t;
typedef struct _TimeValue              TimeValue_t;
typedef struct _IntegerValue           IntegerValue_t;
typedef struct _PositiveIntegerValue   PositiveIntegerValue_t;
typedef struct _BitStringValue         BitStringValue_t;
typedef struct _OctetStringValue       OctetStringValue_t;
typedef struct _LargeAnalogValue       LargeAnalogValue_t;
typedef struct _File                   File_t;
typedef struct _Calendar               Calendar_t;
typedef struct _Loop                   Loop_t;
typedef struct _Program                Program_t;
typedef struct _Schedule               Schedule_t;
typedef struct _TrendLog               TrendLog_t;
struct _AnalogInput            { Object_t instance; float    value; };
struct _AnalogOutput           { Object_t instance; float    value; };
struct _AnalogValue            { Object_t instance; float    value; };
struct _BinaryInput            { Object_t instance; uint32_t value; };
struct _BinaryOutput           { Object_t instance; uint32_t value; };
struct _BinaryValue            { Object_t instance; uint32_t value; };
struct _MultiStateInput        { Object_t instance; uint32_t value; };
struct _MultiStateOutput       { Object_t instance; uint32_t value; };
struct _MultiStateValue        { Object_t instance; uint32_t value; };
struct _Timer                  { Object_t instance; uint32_t value; uint8_t state; };
struct _CharacterStringValue   { Object_t instance; char    *value; };
struct _DateTimeValue          { Object_t instance; uint32_t value; };
struct _DateValue              { Object_t instance; uint32_t value; };
struct _TimeValue              { Object_t instance; uint32_t value; };
struct _IntegerValue           { Object_t instance;  int32_t value; };
struct _PositiveIntegerValue   { Object_t instance; uint32_t value; };
struct _BitStringValue         { Object_t instance; uint8_t *value; };
struct _OctetStringValue       { Object_t instance; uint8_t *value; };
struct _LargeAnalogValue       { Object_t instance; double   value; };
struct _File                   { Object_t instance; };
struct _Calendar               { Object_t instance; };
struct _Loop                   { Object_t instance; };
struct _Program                { Object_t instance; };
struct _Schedule               { Object_t instance; };
struct _TrendLog               { Object_t instance; };
union  _Value {// определение для 64 битных платформ, включая aarch64
// если платформа LP64 (64-bit environment), см. ILP32 (32-bit environment) vs LP64 (64-bit environment)

#if 1 // LP64, ILP64 and LLP64 (64-bit Windows)
		_Float64 f64; // внешнее представление double
		double   f;	// внутреннее представление
		uint64_t u;
		 int64_t i;
#else // ILP32 определение для 32 битных платформ (датчика, если не поддерживается тип double)
		float    f;
		uint32_t u;
		 int32_t i;
#endif
		_Float32 f32;
#if defined(FLT16_MAX) // если аппаратно поддерживается fp16
		_Float16 f16;
#endif
		const uint8_t* s;// const, default, pattern, enum
		void *   ref;	// расширения, атрибуты типа перечисления и выбор CHOICE, ENUM
};

struct _ObjectProperty {
//	const char *name;	// атрибуты типа: имя, комментарий, значение по умолчанию, значения констант.
	uint16_t offset	:16;//! 0..8192
	uint8_t  type  	:7;	//!< тип данных BASE (3 бита) + ARRAY (типизованные массивы)
	uint8_t	 optional	:1; //!< (o) поля входят в два списка обязательный и не обязательный 
	uint8_t	 read_only	:1; //!< (a)
	union{
		struct {
			uint16_t len   	:11;//!< длина поля в битах -1 (1..64), или длина структуры данных в байтах
			uint16_t pos   	:5;	//!< позиция по адресу в битах (0..7), для строк - тип кодирования
		} mask;
		uint16_t size;	// Размер структуры
	};
#if 1
	union _Value default_value;
#endif
};

enum _LogLevel {// нумерация совпадает с syslog (\sa GLogLevelFlags)
	_Emergency 	= 0,//       Emergency: system is unusable
	_Alert		= 1,//       Alert: action must be taken immediately
	_Critical	= 2,//       Critical: critical conditions
	_Error		= 3,//       Error: error conditions
	_Warning	= 4,//       Warning: warning conditions
	_Notice		= 5,//       Notice: normal but significant condition
	_Info		= 6,//       Informational: informational messages
	_Debug		= 7,//       Debug: debug-level messages
};

enum _ProcessState {// см. BACnetProgramState
	STATE_idle 		=(0),
	STATE_loading 	=(1),
	STATE_running 	=(2),
	STATE_waiting 	=(3),
	STATE_halted 	=(4),
	STATE_unloading	=(5)
};
struct _ObjectProcess {
	thrd_t 	 thread_id;		//!< Идентификатор процесса, по которому можно слать уведомления
	volatile uint32_t signals;// общение происходит путем отсылки сигналов: `PROC_SIGNAL_RUN`, `PROC_SIGNAL_STOP`
//	volatile uint32_t state; состояние процесса running
	GSList*  config_list; 	//!< список параметров конфигурации	Json object
};

/**
 * @brief Переносимая структура корневой директории /dev (Device)
 * Все списки устройств теперь внутри иерархических коллекций.
 * Для каждого устройства (peer) в сети создается структура Device
 */
struct _Device {
	Object_t        instance;    //!< Базовые свойства OCF-ресурса (oid, name, cl)
	ObjectProcess_t process;     //!< Сигнальный интерфейс основного управляющего треда

	const char*     location;    //!< Метка физического размещения ("@work")
	const char*     description; //!< Описание системы ("debug unit")
	char*           config_file; //!< Имя загруженного конфигурационного файла json
	
	GTree*          device_tree; //!< Сбалансированное дерево GTree инстансов для поиска по OID
	GTree*          classes;     //!< Глобальный репозиторий зарегистрированных мета-классов
	GSList*         collections; //!< Папки и иерархические коллекции структурированного представления, 
	// корни коллекции '/' -- self, '/dev' - список узлов в сети, 
// Для совместимости MCP сохраняем динамические списки
	GSList*	tools;
	GSList*	resources;			//!< список ресурсов 			(resources/list)
	GSList*	templates;			//!< список шаблонов ресурсов	(resources/templates)
	GSList*	prompts;			//!< список prompts				(prompts/list)
	GSList*	defs;				//!< определения из mcp.manifest
// Надо спрятать списки в коллекции `hbrd`, `psu`, `pool`, `cnt`
	GSList*	board_list;			//!< список Хешплат
	GSList*	  psu_list;			//!< список БП
	GSList*	 pool_list;			//!< список всех пулов 
	GSList*	  cnt_list;			//!< список счетчиков-расходомеров
	int 	 pool_id;			//!< выбранный пул 0-length
};

struct _ObjectSensor {
	
};
#define TENSOR_MAX_DIMS 4
#define TENSOR_MAX_SRC  2

struct _ObjectTensor {
	unsigned type; 		// содержит идентификатор типа и флаги
	unsigned op;		// тензорная операция NOP
	size_t ne[TENSOR_MAX_DIMS];	// number of elements
	size_t nb[TENSOR_MAX_DIMS];	// stride in bytes
	struct _ObjectTensor* src[TENSOR_MAX_SRC];//!< source tensors. Вычислительный граф, содержит ссылки на аргументы операции. Аргументы могут быть представлены списком sdnv
	void * data;
};

/*! \brief перечисление имен
	Обеспечивается концептуальная совместимость по идентификаторам

	\see OCF Resource Type Specification <https://openconnectivity.org/developer/specifications/>
	
	_(di) 	 -- идентификатор устройства
	_(id) 	 -- локальный идентификатор ресурса, может быть просто идентификатор запроса
	_(if) 	 -- описание (выбор) интерфейса 
	_(ins)	 -- серийный номер ресурса (процесса), уникальный на устройстве для ресурсов данного типа
	_(method)-- метод
	_(n)  	 -- имя ресурса уникальное в коллекции
	_(oid)	 -- локальный идентификатор ресурса (объекта)  например `hbrd@1`
	_(params)-- перечень запрашиваемых параметров, задается через запятую ','
	_(precision) - округление результата до определенного числа десятичных цифр 
	_(range) -- массив из двух значений
	_(rt) 	 -- тип ресурса 
	_(step)	 -- шаг инкремента при обращении к массиву
	_(sz), 	 -- ожидаемый максимальный размер данных, если ожидается менее MTU то не указывается
	_(title) -- для совместимости
	_(token) -- токен для привязки запросов и безопасности, сложно сказать что такое, см. extended token HEX
	_(units) -- пересчет результата в заданные единицы
	_(value) -- не используется

Основные запросы REST : 
 * GET list 	- реализуется через `rt=hbrd`, возвращает список объектов (ресурсов) заданного типа `hbrd`
 * GET info 	- `?oid=` без параметров возвращает, перечень параметров объекта
 * GET params 	- реализуется через `?oid=&params=a,b,c` и списка параметров
 */
#define LINK_ATTR_NS _(di), _(id), _(if), _(ins), _(method), _(n), _(oid), _(params), _(range), _(rt), \
	_(step), _(sz), _(token), _(units)
#define _(s) _LINK_ATTR_##s
enum _CoRE_link_attr { LINK_ATTR_NS, LINK_ATTR_COUNT };
#undef  _ 
#define ATTR(s) _LINK_ATTR_##s
/* Единственный перечень RT. Порядок = be32 первых 4 символов (уникальны).
 * Развёртки: enum OBJECT_TYPE_* ; object_type_names[] ; rt_keys[] в config.c.
 * Путь /dev/… — коллекции, не этот список. */
#define OBJECT_TYPE_NS \
	ID(adc), ID(aini), ID(anao), ID(anav), ID(bini), ID(bino), ID(binv), ID(bitv), ID(brd), ID(cald), ID(char), ID(cnt), ID(ctrl), \
	ID(dac), ID(date), ID(dev), ID(dtim), ID(eeprom), ID(fan), ID(file), \
	ID(gpio), ID(gpu), ID(hbrd), ID(i2c), ID(intg), ID(larg), ID(loop), ID(msin), ID(msou), ID(msva), ID(npu), \
	ID(octv), ID(path), ID(pmpt), ID(pool), ID(posv), ID(prog), ID(psu), ID(pwm), ID(pwr), ID(res), ID(schd), \
	ID(time), ID(timr), ID(tnsr), ID(tool), ID(tpl), ID(trnd), ID(tsns), ID(uri), ID(usb)
	// ID(tnsr) /* oic.r.tensor — граф ObjectTensor весов ИИ */
	// ID(tsns),/* oic.r.temperature — температурные плитки хеш-плат */
	// ID(psu), /* oic.r.energy.consumption — мониторинг БП APW12 */
	// ID(npu), /* oic.r.npu — вычислительный векторный ускоритель */
	// ID(res), /* oic.r.res — object ресурс */
	// ID(uri), /* mcp.resource — путь к ресурсу */
	// ID(tpl), /* mcp.template — путь к ресурсу */
	// ID(pmpt),/* mcp.prompt */



#define ID(id) OBJECT_TYPE_##id 
enum _object_types {
	OBJECT_TYPE_NS, OBJECT_TYPE_COUNT
};
#undef  ID

struct _ObjectAttr {// используется для значения по умолчанию
	const char *name;
	union _Value value;
};
// диапазон значений бит
struct _ObjectRangeAttr  {
	const char *name;
	union _Value min;
	union _Value max;// задает значения мин, максимума и шаг(выравнивание)
};
struct _ObjectConstAttr  {// именованные константы, идут парами
	const char *name;
	uintptr_t id;
};
struct _ObjectValScaleAttr{
	uint16_t units; // идентификатор единицы измерения см. BACnet 
	union _Value min;
	union _Value max;// задает значения мин, максимума и шаг(выравнивание)
};

typedef struct _GSList GSList;
typedef struct _JsonNode JsonNode;
// '/' и '/dev' определяются для каждого устройства, кроме того может быть определен ${cwd}
// каждому устройству соответствует свой префикс
extern Object_t *root;	// cм. config.c корневой объект, где начинаются коллекции '/'
extern Device_t *device;// cм. config.c корневой объект, где собраны все ресурсы  '/dev'
// методы работы с древом устройств (ресурсов) \see device.c \sa config.c
Device_t* device_tree_init   (Device_t* dev, GSList* config);
void      device_tree_insert (Device_t* dev, uint32_t oid, Object_t* obj);
void 	  device_tree_replace(Device_t* dev, uint32_t oid, Object_t* obj);
void      device_tree_remove (Device_t* dev, uint32_t oid);
Object_t* device_tree_lookup (Device_t* dev, uint32_t oid);
GSList*	  device_tree_find	 (Device_t* dev, uint32_t sdnv_mask);
/** C-строка rt@ins / ${rt@ins} → OID. Не CoAP (_value_to_oid). Путь не здесь. config.c */
uint32_t  object_oid_from_len(const char *s, int n);
// методы работы с объектами \see object.c
Object_t* object_new(uint16_t rtype);
Object_t* object_create	(Object_t* object, uint16_t rtype, void* user_data, uint32_t *oid);
void 	  object_delete (Object_t* object, uint16_t rtype);
int   	  object_get_param  (JsonNode* node, Object_t* object, uint16_t param_id, uint32_t index);
int 	  object_set_param  (JsonNode* node, Object_t* object, uint16_t param_id, uint32_t index);
void* 	  object_remove_list_element(Object_t* object, uint16_t param_id, uint32_t pos);
int 	  object_add_list_element(Object_t* object, uint16_t param_id, void* elem, uint32_t pos);
int 	  object_property_by_name(Object_t* object, const char* property_name);
void	  object_class_register(const ObjectClass_t*, uint16_t class_id);
const ObjectClass_t * object_class_lookup(uint16_t class_id);
int 	  object_method(Object_t* obj, char* name, unsigned int nlen, void* arg);
// int object_param_to_string(GString* str, Object_t* object, uint16_t param_id, uint32_t index);

// статическая регистрация классов
#define OBJECT_CLASS(id) \
    static const ObjectClass_t id##_cl;\
    static void __attribute__((constructor)) id##_reg(){ object_class_register(&id##_cl, OBJECT_TYPE_##id); }\
	static const ObjectClass_t id##_cl =

// методы работы с объектами, номера соответствуют CoAP, а названия OCF
//enum _OCF_code {RETRIEVE=1, CREATE=2, UPDATE=3, DELETE=4,NOTIFY=(2*32+ 1)};
struct _AttrNode {// вместо JsonNode
//	uint8_t next_idx;// переделать всё чтобы избавиться от GSList выделять из массива
    uint8_t type;	// основной тип
    uint8_t tag_id; // enum _Attr
    union {
        uint32_t u;
        int32_t  i;
        float    f;
		char* 	 s;
    } value;
};

extern const uint8_t *object_type_names[OBJECT_TYPE_COUNT]; /* OBJECT_TYPE_NS */
extern const uint8_t* query_keys[LINK_ATTR_COUNT];			// \sa uri_query.c
#endif // IoT_OBJ_H