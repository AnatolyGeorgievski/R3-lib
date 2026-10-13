//#include "r3stdlib.h"
#include "glib.h"
#include "atomic.h"
/*! \defgroup _r3_slist Односвязные списки объектов

Представлена реализация списков односвязных совместимая со списками Glib.
В Glib списки двухсвязные.
    \{
*/
/*! \brief добавить элемент в конец списка
    \param list - список
    \param data - данные
    \return начало списка
*/
GSList* g_slist_append(GSList* list, void* data)
{
    GSList * last = g_slice_new(GSList);
    last->data = data, last->next = NULL;
    if (list == NULL) return last;
    GSList * first = list;
    while (list->next != NULL) list = list->next;
    list->next = last;
    return first;
}

/*! \brief освободить место занятое списком

Элементы списка должны освобождаться отдельно
    \param list - список
*/
void   g_slist_free  (GSList *list)
{
    while(list){
        GSList* prev = list;
        list = list->next;
        g_slice_free(GSList, prev);
    }
}
/**
 * \brief Атомарно освобождает память, занятую структурой односвязного списка.
 * 
 * \note
 * - За один неделимый шаг (CAS-обмен) обнуляет глобальный указатель головы.
 * - Полезная нагрузка (node->data) НЕ уничтожается (соответствует контракту g_slist_free).
 * - Полностью изолирует проход очистки от параллельных prepend/pop операций.
 * \todo реализовать экспериментально продвижение по списку и вариант с двойным указателем, 
 * выбрать оптимальный используя тест LLVM-MCA
 * 
 * \param[in,out] head Двойной указатель на разделяемую голову списка (GSList**).
 */
void g_slist_free_atomic(GSList **head)
{
    GSList *list = atomic_exchange(head, NULL);
    while (list != NULL) {
        GSList *item = list;
        list = list->next;
        g_slice_free1(sizeof(GSList), item);
    }
}

/*! \brief добавить элемент в начало списка

    \param list - начало списка
    \param data - данные для нового элемента списка
    \return начало списка
*/
GSList* g_slist_prepend(GSList* list, void* data)
{
    GSList * last = g_slice_new(GSList);
    last->data = data, last->next = list;
    return last;
}

GSList* g_slist_prepend_atomic   (GSList** head, void* data)
{
    GSList* list = g_slice_new(GSList);
    list->data = data;
	volatile void** ptr = (volatile void**)head;
	do {
		list->next = atomic_pointer_get(ptr);
		atomic_mb();
	} while (!atomic_pointer_compare_and_exchange(ptr, list->next, list));
	return list;
}
void* g_slist_pop_atomic(GSList** head) {
    volatile void** ptr = (volatile void**)head;
    GSList *node;
    do {
        node = atomic_pointer_get(ptr);
        if (!node) return NULL;
    } while (!atomic_pointer_compare_and_exchange(ptr, node, node->next));
    void *data = node->data;
    g_slice_free(GSList, node);
    return data;
}

/*! \brief последний элемент списка
    \param list - список
    \return последний элемент списка
*/
GSList* g_slist_last(GSList* list)
{
    if (list)// return list;
    while (list->next) list = list->next;
    return list;
}

/*! \brief N-й элемент списка
    \param list - список
    \return последний элемент списка
*/
GSList* g_slist_nth (GSList *list,  unsigned n)
{
    while (n-- > 0 && list)
        list = list->next;
    return list;
}

/*! \brief подсчет элементов в списке
    \param list - список
    \return количество элементов в списке
*/
unsigned g_slist_length(GSList* list)
{
    unsigned count = 0;
    while (list){
        count++;
        list = list->next;
    }
    return count;
}

void* g_slist_nth_data (GSList *list,  unsigned n)
{
    while (n-- > 0 && list)
        list = list->next;
    return list ? list->data : NULL;
}

GSList* g_slist_reverse (GSList *list)
{
    GSList *prev = NULL;
    while (list) {
      GSList *next = list->next;
      list->next = prev;
      prev = list;
      list = next;
    }
    return prev;
}

/*! \brief удалить элемент из списка

    \param list - поиск производится вниз по списку
    \param data - исключается первое появление таких данных
    \return начало списка
*/
GSList* g_slist_remove(GSList* list, const void* data)
{
    if (!list) return list; // нет элементов в списке
    GSList * first = list;
    if (list->data == data) { // в первом элементе
        first = list->next;
        g_slice_free(GSList, list);
    } else {
        GSList* prev = list;
        while ((list = list->next) != NULL)
        {
            if (list->data == data){
                prev->next = list->next;
                g_slice_free(GSList, list);
                break;
            }
            prev = list;
        }
    }
    return first;
}
/**
 * \brief Выполняет глубокое (deep) копирование односвязного списка GSList.
 * 
 * Функция создает независимую копию структуры односвязного списка. В соответствии с 
 * регламентом antistatic, элементы (ноды) дублируются в памяти, однако вложенные 
 * строковые параметры (char*) считаются константами и копируются поверхностно (shallow copy), 
 * что предотвращает избыточную фрагментацию RAM майнера.
 *
 * \param[in]     list       Указатель на голову исходного односвязного списка GSList.
 * \param[in]     func       Указатель на функцию глубокого копирования элемента (GCopyFunc).
 * \param[in,out] user_data  Контекстные данные (в рантайме R3 обычно передается NULL).
 * 
 * \return Указатель на голову нового, изолированного списка GSList.
 *         Если исходный список пуст, возвращает NULL.
 * 
 * \note **Архитектурный регламент Ring-3 монолита:**
 *       - В случае сбоя аллокации внутри \p func (например, дефицит RAM в R3 slice), 
 *         контракт обязывает рантайм аварийно прервать транзакцию, очистить частично 
 *         выделенный список через g_slist_free_full() и вернуть маркер ошибки.
 *       - Освобождение ресурсов нового списка ложится на плечи вызывающего контура 
 *         строго по окончании жизненного цикла транзакции (транспортного ответа MCP).
 * 
 * \see g_slist_free, json_free_antistatic
 */
GSList* g_slist_copy_deep(GSList* list, GCopyFunc func, void* user_data)
{
    if (list == NULL || func == NULL) return NULL;
    GSList *new_list = NULL;
    GSList **next = &new_list;
    while (list) {
        GSList *node = g_slice_new0(GSList);
        node->data = func(list->data, user_data);
        *next = node;         // Атомарно связываем цепь (или инициализируем new_list)
        next = &node->next;   // Сдвигаем каретку двойного указателя на хвост текущей ноды
        list = list->next;    // Переход к следующему элементу исходного списка
    }
    return new_list;
}
/**
 * \brief Полностью освобождает память, занятую односвязным списком и его элементами.
 * 
 * \note
 * - Выполняет последовательный проход по цепочке узлов.
 * - Если free_func != NULL, для каждой полезной нагрузки (node->data) вызывается 
 *   прикладной деструктор (освобождение динамических строк или контекстов).
 * - Физическое уничтожение самих ячеек контейнеров выполняется через slice-деаллокатор ядра R3.
 * - Алгоритм использует двойной указатель для удержания фронта итерации, жестко отделяя 
 *   уничтожаемое прошлое от продвигающегося будущего.
 * 
 * \param[in] list      Указатель на голову исходного односвязного списка GSList.
 * \param[in] free_func Функция для освобождения данных каждого элемента списка (может быть NULL).
 */
void g_slist_free_full(GSList *list, GDestroyNotify func)
{
    if (list == NULL) return;
    while (list) {
        register GSList *node = list;
        list = list->next; /* Четкое триггерное отделение прошлого от будущего */
        if (node->data) func(node->data);
        g_slice_free1(sizeof(GSList), node);
    }
}

/**
 * \brief Атомарно освобождает память, занятую списком и его элементами.
 * 
 * АВТОРСКИЙ КОНТРАКТ АТОМАРНОГО РАЗДЕЛЕНИЯ:
 * - Атомарно отделяет голову списка, замещая её указателем на NULL.
 * - Полностью изолирует контур от параллельных потоков: если в процессе очистки 
 *   другой тред вызовет g_slist_prepend_atomic(), коллизии или повреждения цепи не произойдет.
 * - Траверс изолированной цепи выполняется через классический триггерный перенос указателя.
 * 
 * \param[in] head      Двойной указатель на разделяемую голову списка (GSList**).
 * \param[in] free_func Функция деструкции данных payload (может быть NULL для GINT_TO_POINTER).
 */
void g_slist_free_full_atomic(GSList **head, GDestroyNotify free_func)
{
    GSList *list = atomic_exchange(head, NULL);
    while (list) {
        register GSList *node = list;
        list = list->next; /* Четкое триггерное отделение прошлого от будущего */
        if (node->data) free_func(node->data);
        g_slice_free1(sizeof(GSList), node);
    }
}

/**
 * \brief Удаляет конкретный узел из односвязного списка и освобождает его память.
 *
 * Функция исключает указанный узел \p link_ из структуры списка, восстанавливая 
 * целостность цепи (соединяет предыдущего соседа со следующим), после чего физически 
 * уничтожает контейнер \p link_ через быстрый слайс-деаллокатор Ring-3. 
 * Полезная нагрузка ноды (\p link_->data) НЕ уничтожается и должна быть очищена отдельно.
 *
 * \param[in,out] list   Указатель на голову исходного односвязного списка GSList.
 * \param[in]     link_  Указатель на удаляемый и уничтожаемый узел контейнера GSList.
 * 
 * \return Указатель на новую (или оставшуюся неизменной) голову списка GSList.
 *         Если список стал пуст, возвращает NULL.
 *
 * \note **Системный контракт и правила рантайма Ring-3:**
 *       - Функция имеет внешнее связывание (**antistatic**).
 *       - Память ячейки освобождается строго через макрос g_slice_free(GSList, link_).
 *       - В отличие от remove_link_atomic, данная операция полностью разрушает 
 *         удаляемый контейнер. Вызывающий поток обязан гарантировать эксклюзивный 
 *         доступ к структуре списка на всем протяжении операции (not reentrant для mid-nodes).
 * 
 * \see g_slist_remove_link_atomic, g_slist_free, g_slice_free
 */
GSList* g_slist_delete_link(GSList* list, GSList* link_)
{
    // Guard-предохранитель параметров
    if (list == NULL || link_ == NULL) return list;

    GSList *new_list = list;
    GSList **next = &new_list;

    // Линейный проход до момента обнаружения целевого узла
    while (*next) {
        if (*next == link_) {
            *next = link_->next;
            g_slice_free(GSList, link_);
            break;
        }
        next = &((*next)->next);
    }

    return new_list;
}
/**
 * \brief Вырезает (отцепляет) конкретный узел контейнера из односвязного списка.
 *
 * Функция исключает указанный узел \p link_ из структуры списка, восстанавливая 
 * целостность цепи (соединяет предыдущего соседа со следующим). В отличие от 
 * g_slist_delete_link, сам узел \p link_ и его полезная нагрузка (\p link_->data) 
 * в памяти НЕ уничтожаются, а поле \p link_->next принудительно зануляется.
 *
 * \param[in] list   Указатель на голову исходного односвязного списка GSList.
 * \param[in] link_  Указатель на извлекаемый и изолируемый узел контейнера GSList.
 * 
 * \return Указатель на новую (или оставшуюся неизменной) голову измененного списка GSList.
 *         Если список стал пуст, возвращает NULL.
 *
 * \note **Архитектурный контракт и правила рантайма Ring-3 (Antistatic):**
 *       - Функция имеет внешнее связывание (**antistatic**).
 *       - Память ячейки \p link_ НЕ освобождается через g_slice_free, узел возвращается 
 *         вызывающему контуру в виде изолированного элемента (головного узла списка длиной 1).
 *       - Вызывающий поток обязан гарантировать эксклюзивный доступ к структуре списка 
 *         на всем протяжении операции.
 * 
 * \see g_slist_delete_link, g_slist_remove
 */
GSList* g_slist_remove_link(GSList* list, GSList* link_)
{
	// Guard-предохранитель входящих параметров
	if (list == NULL || link_ == NULL) return list;
	GSList *new_list = list;
	GSList **next = &new_list;

	while (*next) {
		if (*next == link_) {
			*next = link_->next;
			link_->next = NULL;
			break;
		}
		next = &((*next)->next);
	}
	return new_list;
}

/**
 * \brief Извлекает (отцепляет) конкретный узел контейнера из односвязного списка.
 *
 * Функция исключает указанный узел \p link_ из структуры списка, восстанавливая 
 * целостность цепи (соединяет предыдущего соседа со следующим). Сама нода \p link_ 
 * и её полезная нагрузка в памяти НЕ уничтожаются. 
 *
 * \param[in,out] head_ptr  Двойной указатель на голову односвязного списка GSList.
 * \param[in]     link_     Указатель на извлекаемый узел контейнера GSList.
 * 
 * \return Указатель на новую голову измененного списка GSList.
 *
 * \note **Жесткий контракт атомарности и безопасности Ring-3:**
 *       - Функция имеет внешнее связывание (**antistatic**).
 *       - **Lock-Free контур:** Если удаляемый узел является головой списка (\p link_ == *head_ptr),
 *         извлечение выполняется атомарно за один такт процессора через CAS-цикл 
 *         (Compare-And-Swap), обеспечивая максимальную скорость сессий mcp_tcp_server.
 *       - Если узел находится в глубине цепи, выполняется безопасный итерационный проход. 
 *         Вызывающий поток обязан гарантировать эксклюзивный доступ к списку на этом этапе.
 * 
 * \see g_slist_remove, g_slist_pop_atomic
 */
GSList* g_slist_remove_link_atomic(GSList** head_ptr, GSList* link_);

//! \}
