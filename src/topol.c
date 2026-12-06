/*! Отображение топологии платы в интерфейсе
    \author Anatoly Georgievskii <anatoly.georgievski@gmail.com> 
    \see (https://github.com/AnatolyGeorgievski)
Сборка:
    $ gcc -DTEST_TOPOL -o test topol.c `pkgconf --libs --cflags glib-2.0`
Тест:

 */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
//#include <glib.h>
/*! Печать топологии платы псевдографикой UTF-8

    ┌┐└┘├┤┬┴─│

Char Dec	Hex	    Name	
▀	9600	2580	UPPER HALF BLOCK
▄	9604	2584	LOWER HALF BLOCK	
█	9608	2588	FULL BLOCK	
▌	9612	258C	LEFT HALF BLOCK	
▐	9616	2590	RIGHT HALF BLOCK	
1
░░	9617	2591	LIGHT SHADE	
2
▒▒	9618	2592	MEDIUM SHADE	
3
▓▓	9619	2593	DARK SHADE	

Печать гистограммы
█	9608	2588	FULL BLOCK	
▉	9609	2589	LEFT SEVEN EIGHTHS BLOCK	
▊	9610	258A	LEFT THREE QUARTERS BLOCK	
▋	9611	258B	LEFT FIVE EIGHTHS BLOCK	
▌	9612	258C	LEFT HALF BLOCK	
▍	9613	258D	LEFT THREE EIGHTHS BLOCK	
▎	9614	258E	LEFT ONE QUARTER BLOCK	
▏	9615	258F	LEFT ONE EIGHTH BLOCK
Печать топологии по квадрантам:
▖	9622	2596	QUADRANT LOWER LEFT	
▗	9623	2597	QUADRANT LOWER RIGHT	
▘	9624	2598	QUADRANT UPPER LEFT	
▙	9625	2599	QUADRANT UPPER LEFT AND LOWER LEFT AND LOWER RIGHT	
▚	9626	259A	QUADRANT UPPER LEFT AND LOWER RIGHT	
▛	9627	259B	QUADRANT UPPER LEFT AND UPPER RIGHT AND LOWER LEFT	
▜	9628	259C	QUADRANT UPPER LEFT AND UPPER RIGHT AND LOWER RIGHT	
▝	9629	259D	QUADRANT UPPER RIGHT	
▞	9630	259E	QUADRANT UPPER RIGHT AND LOWER LEFT	
▟	9631	259F	QUADRANT UPPER RIGHT AND LOWER LEFT AND LOWER RIGHT

☐	U+2610	BALLOT BOX
☑   U+2611  BALLOT BOX WITH CHECK
☒	U+2612	BALLOT BOX WITH X
✓   U+2713  CHECK MARK
✗	U+2717	BALLOT X

24-bit True Color
    ESC[38;2;⟨r⟩;⟨g⟩;⟨b⟩m Select RGB foreground color
    ESC[48;2;⟨r⟩;⟨g⟩;⟨b⟩m Select RGB background color
 */
#include <math.h>
static inline float crop(float x, float v_min, float v_max){
    return fminf(fmaxf(x, v_min), v_max);
}
typedef float color_t __attribute__((__vector_size__(16)));
static inline color_t lerp(color_t a, color_t b, float t){
    return a*(1.f-t)+b*t;
}
#define RGB(r,g,b) {r,g,b}
const color_t color_lo=RGB(0,0,1), color_hi=RGB(1,0,0);
/*! \brief Отобразить в псевдографике карту температур
    \param topology_map топология платы, нулями отображаются позиции без чипов
    \param cols  - число колонок в топологии
    \param rows  - число строк в топологии
    \param pos_x - положение номер позиции в строке (1,N)
    \param pos_y - положение номер строки 
    \param data  - таблица температур
    \param count - число элементов в массиве data
    \param range_min - минимальная температура (для выбора цвета)
    \param range_max - максимальная температура (для выбора цвета)
    \return длина строки
    \note отображение в SVG выполняется аналогично
 */
int print_temperature_map(char* buf, const uint8_t *topology_map, int cols, int rows, 
    // int pos_x, int pos_y, int dx, int dy, int width,
    const float* data, int count, float range_min, float range_max, float scale, char* units)
{
    const char shape[] = "███▌";
    const char empty[] = "    ";
    int offs = 0;
    float delta = 1.f/(range_max - range_min);
    for (int y=0; y<rows; y++){
        for (int x=0; x<cols; x++){
            //offs+=sprintf(buf+offs, "\e[%d;%dH", pos_y+y*dy, pos_x+x*dx);
            uint8_t idx = topology_map[cols*y+x];
            if (idx==0 || idx>count) {
                offs+=sprintf(buf+offs, "%s", empty);
                continue;
            }
            float t = crop((data[idx-1]-range_min)*delta, 0.f, 1.f);
            color_t color = lerp(color_lo, color_hi, t);
            offs+=sprintf(buf+offs, "\e[38;2;%d;%d;%dm%s", 
                (int)(255.*color[0]), (int)(255.*color[1]), (int)(255.*color[2]), shape);
        }
        offs+=sprintf(buf+offs, "\e[%dm\n",0);
        for (int x=0; x<cols; x++){
            uint8_t idx = topology_map[cols*y+x];
            if (idx==0 || idx>count) {
                offs+=sprintf(buf+offs, "%s", empty);
                continue;
            }
            offs+=sprintf(buf+offs, "%3.0f%s", data[idx-1]*scale, units);
        }
        offs+=sprintf(buf+offs, "\n");
    }
    return offs;
}
int print_histogram_map(char* buf, 
    const uint8_t *topology_map, int cols, int rows, 
    int pos_x, int pos_y, int dx, int dy, int width,
    float* data, int count, float range_min, float range_max)
{
    const char shape[] = "██";
    const char empty[] = "  ";
    char  bar[] = "████████████";
    //char* frac[8] ={"", "\u258F", "\u258E", "\u258D", "\u258C", "\u258B", "\u258A","\u2589"};
    char* frac[2] ={"", "\u258C"};
    const int L = strlen("\u258C");
    int offs = 0;
    float delta = (float)(width*2)/(range_max - range_min);
    // "\e[38;2;%d;%d;%dm%s", fg, bg
    for (int y=0; y<rows; y++)
    for (int x=0; x<cols; x++){
        offs+=sprintf(buf+offs, "\e[%d;%dH", pos_y+y*dy, pos_x+x*dx);
        uint8_t idx = topology_map[cols*y+x];
        if (idx==0 || idx>=count) {
            offs+=sprintf(buf+offs, "%s", empty);
            continue;
        }
        float t = (data[idx]-range_min)*delta;
        uint32_t value = (int)crop(t, 0, width*2-1);
        offs+=sprintf(buf+offs, "%-*.*s%s\n", L*(value>>1), L*(value>>1), bar, frac[value&1]);
    }
    offs+=sprintf(buf+offs, "\e[%dm",0);
    return offs;
}
int print_topology_map(char* buf, const uint8_t *topology_map, int cols, int rows)
{
    const uint8_t *topo = topology_map;
    int offs = 0;
    for (int j=0; j< rows; j++) {
        for (int i=0; i< cols; i++)
            if (topo[i]==0) {
                offs+=sprintf(buf+offs, "     "); 
            } else {
                int tt = j>0 && (topo[i]==topo[i-cols]+1 || topo[i]==topo[i-cols]-1);
                offs+=sprintf(buf+offs, "┌─%s─┐", tt?"┴":"─"); 
            }
        offs+=sprintf(buf+offs, "\n");
        for (int i=0; i< cols; i++)
            if (topo[i]==0) {
                offs+=sprintf(buf+offs, "     "); 
            } else {
                unsigned int value = topo[i];//topo[i]>=count? data[topo[i]-1]:-1;
                int tl = i>0      && (topo[i]==topo[i-1]+1 || topo[i]==topo[i-1]-1);
                int tr = i<cols-1 && (topo[i]==topo[i+1]+1 || topo[i]==topo[i+1]-1);
                offs+=sprintf(buf+offs, "%s%3d%s", tl?"┤":"│", value, tr?"├":"│"); 
            }
        offs+=sprintf(buf+offs, "\n");
        for (int i=0; i< cols; i++)
            if (topo[i]==0) {
                offs+=sprintf(buf+offs, "     "); 
            } else {
                int tb = j<rows-1 && (topo[i]==topo[i+cols]+1 || topo[i]==topo[i+cols]-1);
                offs+=sprintf(buf+offs, "└─%s─┘", tb?"┬":"─"); 
            }
        offs+=sprintf(buf+offs, "\n");
        topo+=cols;
    }
    return offs;
}
void print_topol(const uint8_t *topology_map, int cols, int rows){
    char buffer[2*4096];//64*128?
    print_topology_map(buffer, topology_map, cols, rows);
    puts(buffer);
}
void print_therm(const uint8_t *topology_map, int cols, int rows, const float* data){
    char buffer[2*4096];//64*128?
    print_temperature_map(buffer, topology_map, cols, rows,
    data, cols*rows, 30.f, 90.f, 1.f, "°");
    puts(buffer);
}
/*! предлагает создать топологию по числу чипов
    * топология может содержать несколько разворотов: один или три разворота
    * в начале и/или в конце цепочки может отсутствовать домен питания. 
    * топология может быть транспонированная и зеркально отраженная по осям. 
    \return cols, rows
 */
uint8_t* topol_suggest(uint8_t* topology_map, int voltage_domains, int chain){
    int n_block = 1;// 1 2 3 4 - число блоков
    uint32_t mask = 0;
    unsigned na = chain/voltage_domains;
    unsigned rows = voltage_domains;
    unsigned cols = na;
    if (topology_map==NULL)
        topology_map = malloc(cols*rows*sizeof(uint8_t));
    uint8_t* map = topology_map;
    for (int r=0; r<rows;  r++)
    for (int i=0; i<na; i++) {
        *map++ = r*na + (r&1? na-1 - i:i) +1; 
    }
    return topology_map;
}

/*! Печать топологии ядра  
    \todo Надо выбрать палитру!
ESC[38:5:⟨n⟩m Select foreground color      where n is a number from the table below
ESC[48:5:⟨n⟩m Select background color
232-255:  grayscale from dark to light in 24 steps
*/
void print_core_mask(uint16_t *mask, unsigned num_cores){
    const char* frac[4] = {" ","\u258C", "\u2590", "\u2588"};
    char buffer[4096];
    int  offs=0;
    int color_prev = -1;
    for (int i=0; i<num_cores; i+=2){
        uint8_t cnt=0;
        if (mask[i+0]>0) cnt |= 0x1;
        if (mask[i+1]>0) cnt |= 0x2;
        float t = (float)(__builtin_popcount(mask[i+0])+__builtin_popcount(mask[i+1]))/32;
        const char* shape = frac[cnt];
        // 232-255:  grayscale from dark to light in 24 steps
        if (0) {//true color
            color_t color = lerp(color_lo, color_hi, t);
            offs+=sprintf(buffer+offs, "\e[38;2;%d;%d;%dm%s", 
                    (int)(255.*color[0]), (int)(255.*color[1]), (int)(255.*color[2]), shape);
        } else {
            int color_id = 232+(int)(23*t);
            if (color_id == color_prev) {
                offs+=sprintf(buffer+offs, "%s", shape);
            } else
                offs+=sprintf(buffer+offs, "\e[38;5;%dm%s", color_id, shape);
            color_prev = color_id;
        }
        
    }
    offs+=sprintf(buffer+offs, "\e[%dm",0);
    puts(buffer);
}

/*! \brief печать топологии в формате XML (SVG) 

    в шаблоне использовать позиционные ссылки "%1$d"
    размер буфера резервируется как размер шаблона умножить на число элементов (cols*rows)

    шаблон см. (images/topol.svg)

    <g id="c1" transform="translate(0,40)"> -- координаты блока задаются тут
      <path d="m 12,0 v -15"/> - путь может содержать маркеры начала и конца пути (кружочки и стрелочки) описываются в стилях
      <use xlink:href="#chip"/> - используется символ, символы могут быть разные ориентации символа, задается классом или трансформациями
      <text class=\"chipid\" x="10" y="15">2</text> -- текст, размер выравнивание и положение задаются в стилях
   </g>
*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define SCALE_X  40  // Шаг сетки по горизонтали
#define SCALE_Y  40  // Шаг сетки по вертикали

static const char *port_names[] = {"none", "left", "right", "top", "bottom"};

/**
 * @brief Динамический синтез SVG-карты топологии для передачи по HTTP/REST.
 * 
 * @param buf        Целевой буфер для записи XML/SVG текста
 * @param buf_end    Верхний лимит буфера памяти
 * @param template   Шаблон XML-ноды (use href, text, координаты)
 * @param data       Карта топологии узлов (индексы)
 * @param cols       Число колонок в сетке
 * @param rows       Число строк в сетке
 * @return int       Количество записанных байт или -1 при переполнении
 */
int xml_topol(char *buf, char *buf_end, const char *template, const uint8_t *data, int cols, int rows)
{
    // Если кастомный шаблон не передан, используем встроенный компактный SVG-контракт
    if (!template) {
        template = "<g transform=\"translate(%d,%d)\">\n"
                   "  <use href=\"#chip-%s\" />\n"
                   "  <use href=\"#port-%s\" />\n"
                   "  <text class=\"chipid\" x=\"12\" y=\"16\">%d</text>\n"
                   "</g>\n";
    }

    char *p = buf;
    int w = cols;

    for (int j = 0; j < rows; j++) {
        for (int i = 0; i < cols; i++) {
            // Оставляем безопасный запас под одну развернутую ноду шаблона (~256 байт)
            if (p + 256 >= buf_end) return -1;

            uint8_t current_val = data[i];
            if (current_val == 0) continue;

            // 1. Направление входящего порта (поиск предыдущего по значению соседа)
            const char *port_in = port_names[0]; // none
            if      (i > 0        && (current_val == data[i - 1] + 1)) port_in = port_names[1]; // left
            else if (i < cols - 1 && (current_val == data[i + 1] + 1)) port_in = port_names[2]; // right
            else if (j > 0        && (current_val == data[i - w] + 1)) port_in = port_names[3]; // top
            else if (j < rows - 1 && (current_val == data[i + w] + 1)) port_in = port_names[4]; // bottom

            // 2. Направление исходящего порта (поиск следующего по значению соседа)
            const char *port_out = port_names[0]; // none
            if      (i > 0        && (current_val == data[i - 1] - 1)) port_out = port_names[1]; // left
            else if (i < cols - 1 && (current_val == data[i + 1] - 1)) port_out = port_names[2]; // right
            else if (j > 0        && (current_val == data[i - w] - 1)) port_out = port_names[3]; // top
            else if (j < rows - 1 && (current_val == data[i + w] - 1)) port_out = port_names[4]; // bottom

            // Вычисляем физические координаты ноды на SVG-холсте
            int coord_x = i * SCALE_X;
            int coord_y = j * SCALE_Y;

            // Подставляем параметры в позиционный шаблон без аллокаций
            p += snprintf(p, (size_t)(buf_end - p), template, 
                          coord_x, coord_y, (int)current_val, port_in, port_out);
        }
        data += w; // Сдвигаем указатель на следующую строку карты
    }

    if (p < buf_end) *p = '\0';
    return (int)(p - buf);
}
#ifdef TEST_TOPOL
#include <locale.h>
int main(int argc, char* argv[]){
    setlocale(LC_ALL, "ru_RU.UTF-8");
    //setlocale(LC_ALL, "en_US.UTF-8");
    uint8_t test[] = {
        0,  3,  4,  9,  10, 15, 16, 21, 22, 27, 28,
        0,  2,  5,  8,  11, 14, 17, 20, 23, 26, 29,
        0,  1,  6,  7,  12, 13, 18, 19, 24, 25, 30,
        61, 60, 55, 54, 49, 48, 43, 42, 37, 36, 31,
        62, 59, 56, 53, 50, 47, 44, 41, 38, 35, 32,
        63, 58, 57, 52, 51, 46, 45, 40, 39, 34, 33,
        64, 69, 70, 75, 76, 81, 82, 87, 88, 93, 94,
        65, 68, 71, 74, 77, 80, 83, 86, 89, 92, 95,
        66, 67, 72, 73, 78, 79, 84, 85, 90, 91, 96,
        0,  126,121,120,115,114,109,108,103,102,97,
        0,  125,122,119,116,113,110,107,104,101,98,
        0,  124,123,118,117,112,111,106,105,100,99,
        0
    };
    int rows = 12;
    int cols = 11;
    printf("\e[2J\e[H"); // очистка экрана
    printf("topology\n");
    print_topol(test, cols, rows);

    float data[128] = {
 0.28, 0.27, 0.28, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27,
 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27,
 0.27, 0.26, 0.26, 0.27, 0.26, 0.27, 0.26, 0.27, 0.26,
 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27,
 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27, 0.27,
 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26,
 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26,
 0.26, 0.26, 0.26, 0.26, 0.25, 0.26, 0.26, 0.26, 0.26,
 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26,
 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.27, 0.26,
 0.25, 0.25, 0.25, 0.25, 0.25, 0.28, 0.25, 0.32, 0.25,
 0.26, 0.27, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26, 0.26,};
    char buffer[2*4096];
    buffer[0] = 0;
    int len = print_histogram_map(buffer, test, cols, rows, 
        1, 24, 9, 1, 8,
        data, 128, 0.24f, 0.32f);
//    printf("\e[s"); -- сохранить позицию
    len = print_temperature_map(buffer, test, cols, rows, 
//        80, 2, 4, 2, 2,
        data, 128, 0.24f, 0.32f, 1000.f, "°");
    puts(buffer);
//    printf("\e[u"); -- восстановить курсор
    return 0;
}
#endif
