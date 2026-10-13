/*! Дерево, предназначено для управления объектами. 
Объекты имеют уникальные идентификаторы OID см. IOT/
Добавление в дерево должно быть сбалансированным. Для этого применяется хитрый способ нумерации, 
который при последовательном назначении идентификаторов дает балансировку.

Треды ходят по дереву параллельно. Атомарно можно менять только value в узле
(tree_replace_data / g_tree_remove / g_tree_replace). Структуру (prev/next/root)
атомарно менять нельзя без карантина фрагмента — этого механизма нет.
Пока: remove = value:=NULL, нода живёт.
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdatomic.h>
#include <glib.h>
#include "atomic.h"
#define BALANCED 1

typedef struct _GTree GTree;
typedef struct _GTreeNode GTreeNode;
struct _GTreeNode {
    void* key;
    void* value;
    struct _GTreeNode *prev;
    struct _GTreeNode *next;
#if BALANCED
	uint16_t prev_depth;
	uint16_t next_depth;
#endif

};
#if BALANCED
/*! \brief функция фактически возвращает число элементов
    в дереве
*/
static inline uint16_t _depth(GTreeNode* node)
{
	return node->next_depth + node->prev_depth +1;
//	return node->prev_depth >= node->next_depth? node->prev_depth+1: node->next_depth+1;
}
static inline int16_t _balance(GTreeNode *node) {
	return node->next_depth - node->prev_depth;
}
#endif
/*! \brief вращение дерева вправо
    [n]        [p]
	/ \        / \
  [p] [c] => [a] [n]
  / \            / \
[a] [b]        [b] [c]
*/
static inline GTreeNode* tree_rotate_right(GTreeNode* node)
{
	GTreeNode * pivot = node->prev;
	node->prev = pivot->next;
	pivot->next = node;
#if BALANCED
	node->prev_depth = pivot->next_depth;
	pivot->next_depth = _depth(node);
#endif
	return pivot;
}
/*! \brief вращение дерева влево
    [n]          [p]
	/ \          / \
  [a] [p]  =>  [n] [c]
	  / \      / \
	[b] [c]  [a] [b]
*/
static inline GTreeNode* tree_rotate_left(GTreeNode* node)
{
	GTreeNode* pivot = node->next;
	node->next = pivot->prev;
	pivot->prev = node;
#if BALANCED
	node->next_depth = pivot->prev_depth;
	pivot->prev_depth = _depth(node);
#endif
	return pivot;
}


// struct _GTreeNode
// {
//   gpointer   key;         /* key for this node */
//   gpointer   value;       /* value stored at this node */
//   GTreeNode *left;        /* left subtree */
//   GTreeNode *right;       /* right subtree */
//   gint8      balance;     /* height (right) - height (left) */
//   guint8     left_child;
//   guint8     right_child;
// };

/*! \brief поиск по дереву
    \return значение
*/
void* tree_lookup(GTreeNode *node, const void* key, GCompareFunc key_compare)
{
    while(node) {
		int32_t cmp = key_compare((void*)key, node->key);
		if(cmp==0) return node->value;
        node = (cmp < 0)? node->prev: node->next;
    }
    return NULL;
}
GTreeNode* tree_lookup_node(GTreeNode *node, const void* key, GCompareFunc key_compare)
{
    while(node) {
		int32_t cmp = key_compare((void*)key, node->key);
		if(cmp==0) return node;
        node = (cmp < 0)? node->prev: node->next;
    }
    return NULL;
}
/*! \brief выполнить замену данных в узле дерева
    \param key - идентификатор узла дерева, для которого выполняется замена
    \return значение до замены
*/
void* tree_replace_data(GTreeNode *node, const void* key, void* value, GCompareFunc key_compare)
{
    while(node) {
		int32_t cmp =key_compare(key, node->key);
		if(cmp==0) 
            return atomic_exchange(&node->value, value);
        node = (cmp < 0)? node->prev: node->next;
    }
    return NULL;
}
/*! \brief функция вставки с балансировкой на последнем элементе */
GTreeNode* tree_insert(GTreeNode** root, GTreeNode* elem, GCompareFunc key_compare)
{
    GTreeNode* node = *root;
    GTreeNode* grande = NULL;
    GTreeNode* parent = NULL;
    while(node) {
        int32_t cmp = key_compare(elem->key, node->key);
		if (cmp== 0){ // добавляем без изменения структуры дерева
			void* value = node->value;
			node->value = elem->value;
			elem->value = value; 
//			elem->value = atomic_exchange(&node->value, elem->value);
			return elem;// элемент надо удалить или использовать повторно
		}
        if (cmp < 0) {
            if (node->prev==NULL) {// добавить слева
                if (node->next!=NULL || parent==NULL) {// не удлиняем дерево
                    node->prev = elem;
                } else if (parent->prev==NULL) {    // вставка слава от node
                    parent->next = NULL;            //   [p]        [e]
                    elem->prev = parent;            //   / \   =>   / \   .
                    elem->next = node;              //     [n]    [p] [n]
                    if (grande==NULL)
                        *root = elem;
                    else if (grande->prev==parent)
                        grande->prev = elem;
                    else //if (grande->next==parent)
                        grande->next = elem;
                    return NULL;
                } else if (parent->next==NULL) {    // вставка слава от node
                    parent->prev = NULL;            //   [p]        [n]
                    node->next = parent;            //   / \   =>   / \   .
                    node->prev = elem;              // [n]        [e] [p]
                    if (grande==NULL)
                        *root = node;
                    else if (grande->prev==parent)
                        grande->prev = node;
                    else //if (grande->next==parent)
                        grande->next = node;
                    return NULL;
                } else {
                    node->prev = elem;
                }
				break;
            } else {
                grande = parent;
                parent = node;
                node = node->prev;
            }
        }
		else {// if (cmp>0)
            if (node->next==NULL) {
                if (node->prev!=NULL || parent==NULL) {// удлиняем дерево
                    node->next = elem;
                } else if (parent->prev==NULL) {    // вставка справа от node
                    parent->next = NULL;            //  [p]        [n]
                    node->prev = parent;            //  / \   =>   / \   .
                    node->next = elem;              //    [n]    [p] [e]
                    if (grande==NULL)
                        *root = node;
                    else if (grande->prev==parent)
                        grande->prev = node;
                    else//if (grande->next==parent)
                        grande->next = node;
                    return NULL;
                } else if (parent->next==NULL) {    // вставка справа от node
                    parent->prev = NULL;            //   [p]       [e]
                    elem->next = parent;            //   / \  =>   / \  .
                    elem->prev = node;              // [n]       [n] [p]
                    if (grande==NULL)
                        *root = elem;
                    else if (grande->prev==parent)
                        grande->prev = elem;
                    else//if (grande->next==parent)
                        grande->next = elem;
                    return NULL;
                } else {// этот вариант не реализуется, не должен
                    node->next = elem;
                }
				break;
            } else {
                grande = parent;
                parent = node;
                node = node->next;
            }
        }
//		depth++;
    }
	return NULL;
}
struct _GTree {
  GTreeNode        *root;
  GCompareFunc      key_compare;
  GDestroyNotify    value_destroy;
};
GTree*   g_tree_new (GCompareFunc      key_compare_func)
{
    GTree *tree = g_new0(GTree,1);
    tree->root = NULL;
    tree->key_compare = (GCompareFunc)key_compare_func;
    tree->value_destroy = NULL;
    return tree;
}
GTree*   g_tree_new_full        (GCompareDataFunc  key_compare_func,
                                 void*             key_compare_data,
                                 GDestroyNotify    key_destroy_func,
                                 GDestroyNotify    value_destroy_func)
{
    GTree *tree = g_slice_new(GTree);

    tree->root = NULL;
    tree->key_compare = (GCompareFunc)key_compare_func;
    tree->value_destroy = value_destroy_func;
    tree->value_destroy = NULL;
    return tree;
}
/*! \brief поиск по дереву
    \return значение
*/
void* g_tree_lookup(GTree *tree, const void* key)
{
    GTreeNode *node = tree->root;
    return tree_lookup(node, (void*)key, tree->key_compare);
}
void  g_tree_insert (GTree *tree, void* key, void* value){
    GTreeNode *node = g_slice_new(GTreeNode);
    node->key = key;
    node->value = value;
    node->next = node->prev = NULL;
#if BALANCED
    node->next_depth = node->prev_depth = 0;
#endif
    if (tree->root==NULL) {
        tree->root = node;
        return;
    }
    node = tree_insert(&tree->root, node, tree->key_compare);
    if (node) g_slice_free(GTreeNode, node);
}
void  g_tree_replace(GTree *tree, void* key, void* value){
    value = tree_replace_data(tree->root, key, value, tree->key_compare);
    if (value) 
        tree->value_destroy(value);
}
int   g_tree_remove (GTree *tree, const void* key){
    /* value:=NULL, нода живёт. Снять фрагмент — только в карантин (нет). */
    GTreeNode* value = tree_replace_data(tree->root, key, NULL, tree->key_compare);
    if (value) {
        if (tree->value_destroy) tree->value_destroy(value);
        return TRUE;
    } else 
        return FALSE;
}

GTreeNode* g_tree_lookup_node(GTree *tree, const void* key){
    return tree_lookup_node(tree->root, (void*)key, tree->key_compare);
}
GTreeNode* g_tree_node_next(GTreeNode *node){
    return node->next;
}
GTreeNode* g_tree_node_previous(GTreeNode *node){
    return node->prev;
}
void* g_tree_node_key(GTreeNode *node){
    return node->key;
}
void* g_tree_node_value(GTreeNode *node){
    return node->value;
}
// Внутренний рекурсивный обход узлов
static bool tree_node_foreach(GTreeNode *node, GTraverseFunc func, void* user_data) {
	if (!node) return false;
	if (tree_node_foreach(node->prev, func, user_data)) return true;
	if (func(node->key, node->value, user_data)) return true;
	return tree_node_foreach(node->next, func, user_data);
}

void g_tree_foreach(GTree *tree, GTraverseFunc traverse_func, void* user_data) {
	if (!tree || !traverse_func) return;
	tree_node_foreach(tree->root, traverse_func, user_data);
}

static int tree_node_count(GTreeNode *node) {
	if (!node) return 0;
#if BALANCED
	return node->prev_depth + node->next_depth + 1;
#else
	return tree_node_count(node->prev) + tree_node_count(node->next) + 1;
#endif
}

int g_tree_nnodes(GTree *tree) {
	if (!tree) return 0;
	return tree_node_count(tree->root);
}
