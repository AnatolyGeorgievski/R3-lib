/*! Класс "CNT" счетчики - расходомеры на линии GPIO

 */
#include <unistd.h>
#include <glib.h>
#include "iot_objects.h"
#include "gpio_v2.h"
#include "json.h"

typedef struct _CNT CNT_t;
struct _CNT {
	Object_t instance;
	int req_fd;
	uint64_t timestamp_ns;
	uint32_t line_seqno;
	float value_avg;
	float factor;
	float offset;
	uint32_t units;
};
// алгоритм усреднения температуры, w - параметр выбирается много меньше 1 например 0,1
static inline float average(float Ta, float T, float w ){
	return (1.0f-w)*Ta+w*T;
}

static uint64_t clock_timestamp(){
	struct timespec tv;// = {.tv_nsec=1000000};
	clock_gettime(CLOCK_MONOTONIC, &tv);
	return tv.tv_nsec+tv.tv_sec*1000000000;
}

#define T(x) .type=_TYPE_##x
#define OF(t,x) .offset=offsetof(t,x),.size=sizeof(((t*)0)->x)

#define CNT_NS _(factor),_(offset),_(seqno),_(timestamp),_(units),_(value)
#define _(x) CNT_##x
enum {CNT_NS, CNT_COUNT};
static const ObjectProperty_t _cnt[] = {
[_(timestamp)]=	{T(UINT64), OF(CNT_t, timestamp_ns), .read_only=1},
[_(seqno)]=		{T(UINT32), OF(CNT_t, line_seqno),   .read_only=1},

[_(value)]=		{T(FLOAT),  OF(CNT_t, value_avg),.read_only=1},
[_(factor)]=	{T(FLOAT),  OF(CNT_t, factor), 	 .read_only=1},
[_(offset)]=	{T(FLOAT),  OF(CNT_t, offset), 	 .read_only=1},
[_(units)]=		{T(ENUM),   OF(CNT_t, units), 	 .read_only=1},
};
#undef  _
#define _(x) #x
static volatile int cnt_unique=0;
static Object_t*  cnt_gpio_ctor(Object_t* object, void *config_list);
static Object_t*  cnt_gpio_dtor(Object_t* object);
OBJECT_CLASS(cnt){
	.rt  = "cnt", .ns = (const char*[]){CNT_NS}, .sz = CNT_COUNT, .rep=_cnt,
	.ins_unique = &cnt_unique, .size=sizeof(CNT_t),
	.ctor=cnt_gpio_ctor,
	.dtor=cnt_gpio_dtor,
};
#undef  _

#define ID(x) g_quark_from_static_string(#x)
/* конструктор класса */
static Object_t* cnt_gpio_ctor(Object_t* object, void* args)
{
	GSList * config = args; 
	CNT_t* cnt = (CNT_t*)object;
	if (cnt==NULL) cnt = g_new0(CNT_t, 1);

	const char* path = json_get_string(config, ID(path),  "/dev/gpiochip0");
	const char* name = json_get_string(config, ID(name),  NULL);
	const char* units= json_get_string(config, ID(units), "rpm");
	cnt->instance.name = name;
	cnt->units  = g_quark_from_string(units);
	cnt->factor = json_get_float (config, ID(factor),30.0);// коэффициент пересчета 2 импульса на оборот
	cnt->offset = json_get_float (config, ID(offset), 0.0);
	unsigned    gpio = 0;
	GSList * list = json_get_array(config, ID(port));
	while (list){
		JsonNode* node = list->data;
		if (node->type==JSON_UINT)
			gpio = node->value.u;
		else if (node->type==JSON_INT)
			gpio = node->value.i;
		list = list->next;
	}
	//"/dev/gpiochip0";
	int  req_fd = cnt_gpio_open(path, name, (uint8_t[1]){gpio&31},1);
	//printf("-- CNT '%s' %d\n", path, gpio);
	cnt->req_fd = req_fd;
	if ( req_fd>0 ) {
		float freq;
		struct gpio_v2_line_event event;
		int res, count=4;
		do {
			usleep(5000);
			res = read(cnt->req_fd, &event, sizeof(struct gpio_v2_line_event));
		} while(res==0 && --count);
		
		cnt->line_seqno   = 0;//event.line_seqno;
		cnt->value_avg = 1000;//(cnt->factor*1.e9f)/freq;
		cnt->timestamp_ns = clock_timestamp();
	} else {
		printf("-- CNT not opened\n");
	}
	return &cnt->instance;
}
/*! \brief деструктор класса */
static Object_t* cnt_gpio_dtor(Object_t* object)
{
	CNT_t* cnt = (CNT_t*)object;
	cnt_gpio_close(cnt->req_fd);
	cnt->req_fd = -1;
	return object;
}
int cnt_gpio_value(Object_t* object, int idx)
{
	CNT_t* cnt = (CNT_t*)object;
	struct gpio_v2_line_event event;
	int res = read(cnt->req_fd, &event, sizeof(struct gpio_v2_line_event));
//	int cnt_gpio_read(int req_fd, struct _cnt_gpio *cnt, float* diff);
	if (res>0) {
		uint64_t timestamp_ns = clock_timestamp();
		if (cnt->line_seqno<event.line_seqno && timestamp_ns > cnt->timestamp_ns) {
			double freq = (double)((uint32_t)(event.line_seqno-cnt->line_seqno))/(timestamp_ns - cnt->timestamp_ns);
			cnt->value_avg    = average(cnt->value_avg, freq*(cnt->factor*1.e9f), 0.1f); 
			cnt->timestamp_ns = timestamp_ns;
			cnt->line_seqno   = event.line_seqno;
		}
	}
	return res;
}