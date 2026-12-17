/* n-ary дерево как GLib GNode (glib/gnode.c), без g_return_if_fail.
 * Данные узла не освобождаются.
 */
#include "glib.h"

static void nodes_free(GNode *node)
{
	while (node) {
		GNode *next = node->next;
		node->next = NULL;
		if (node->children) {
			GNode* children = node->children;
			node->children = NULL;
			nodes_free(children);
		}
		g_slice_free(GNode, node);
		node = next;
	}
}

GNode *g_node_new(void *data)
{
	GNode *node = g_slice_new0(GNode);

	node->data = data;
	return node;
}

/* node не NULL. Отцепляет узел от родителя и братьев; дети остаются. Узел — корень своего поддерева. */
void g_node_unlink(GNode *node)
{
	if (node->prev)
		node->prev->next = node->next;
	else if (node->parent)
		node->parent->children = node->next;
	node->parent = NULL;
	if (node->next) {
		node->next->prev = node->prev;
		node->next = NULL;
	}
	node->prev = NULL;
}

/* root не NULL. Снимает с родителя, если не корень, и освобождает узел и всех потомков. */
void g_node_destroy(GNode *root)
{
	if (root->parent || root->prev || root->next)
		g_node_unlink(root);
	nodes_free(root);
}

/* node не NULL. Копия структуры, те же указатели data. */
GNode *g_node_copy(GNode *node)
{
	GNode *n = g_node_new(node->data);
	GNode *child;

	for (child = g_node_last_child(node); child; child = child->prev)
		g_node_prepend(n, g_node_copy(child));
	return n;
}

/* parent, node не NULL. node — корень (parent, prev, next пусты).
 * position < 0 — последним ребёнком, 0 — первым, иначе перед ребёнком с этим индексом;
 * индекса нет — последним. */
GNode *g_node_insert(GNode *parent, int position, GNode *node)
{
	if (position > 0)
		return g_node_insert_before(parent, g_node_nth_child(parent, (unsigned)position), node);
	if (position == 0)
		return g_node_prepend(parent, node);
	return g_node_append(parent, node);
}

/* parent, node не NULL. node — корень. sibling NULL — последним ребёнком.
 * Иначе sibling->parent == parent. */
GNode *g_node_insert_before(GNode *parent, GNode *sibling, GNode *node)
{
	node->parent = parent;
	if (sibling) {
		if (sibling->prev) {
			node->prev = sibling->prev;
			node->prev->next = node;
			node->next = sibling;
			sibling->prev = node;
		} else {
			node->parent->children = node;
			node->next = sibling;
			sibling->prev = node;
		}
	} else if (parent->children) {
		sibling = parent->children;
		while (sibling->next)
			sibling = sibling->next;
		node->prev = sibling;
		sibling->next = node;
	} else
		node->parent->children = node;
	return node;
}

/* parent, node не NULL. node — корень. sibling NULL — первым ребёнком.
 * Иначе sibling->parent == parent. */
GNode *g_node_insert_after(GNode *parent, GNode *sibling, GNode *node)
{
	node->parent = parent;
	if (sibling) {
		if (sibling->next)
			sibling->next->prev = node;
		node->next = sibling->next;
		node->prev = sibling;
		sibling->next = node;
	} else {
		if (parent->children) {
			node->next = parent->children;
			parent->children->prev = node;
		}
		parent->children = node;
	}
	return node;
}

/* parent, node не NULL. node — корень. */
GNode *g_node_prepend(GNode *parent, GNode *node)
{
	return g_node_insert_before(parent, parent->children, node);
}

/* node не NULL. */
GNode *g_node_get_root(GNode *node)
{
	while (node->parent)
		node = node->parent;
	return node;
}

/* node и descendant не NULL. */
bool g_node_is_ancestor(GNode *node, GNode *descendant)
{
	while (descendant) {
		if (descendant->parent == node)
			return true;
		descendant = descendant->parent;
	}
	return false;
}

/* node не NULL. Корень — глубина 1. */
uint32_t g_node_depth(GNode *node)
{
	uint32_t depth = 0;

	while (node) {
		depth++;
		node = node->parent;
	}
	return depth;
}

/* node не NULL. Порядок детей, не внуков. */
void g_node_reverse_children(GNode *node)
{
	GNode *child = node->children;
	GNode *last = NULL;

	while (child) {
		last = child;
		child = last->next;
		last->next = last->prev;
		last->prev = child;
	}
	node->children = last;
}

/**
 * @brief Возвращает количество непосредственных дочерних узлов.
 *
 * Проходит по односвязному списку дочерних элементов узла @p node 
 * и подсчитывает их общее число. Сложность выполнения — O(n).
 *
 * @param[in] node Указатель на родительский узел (не должен быть NULL).
 * @return Количество дочерних узлов.
 */
uint32_t g_node_n_children(GNode *node)
{
	uint32_t n = 0;

	node = node->children;
	while (node) {
		n++;
		node = node->next;
	}
	return n;
}

/* node не NULL. Нет такого индекса — NULL. */
GNode *g_node_nth_child(GNode *node, unsigned n)
{
	node = node->children;
	if (node)
		while (n-- > 0 && node)
			node = node->next;
	return node;
}

/* node не NULL. */
GNode *g_node_last_child(GNode *node)
{
	node = node->children;
	if (node)
		while (node->next)
			node = node->next;
	return node;
}

/* node и child не NULL. child — ребёнок node. Нет в списке — (uint32_t)-1. */
uint32_t g_node_child_position(GNode *node, GNode *child)
{
	uint32_t n = 0;

	node = node->children;
	while (node) {
		if (node == child)
			return n;
		n++;
		node = node->next;
	}
	return (uint32_t)-1;
}

/* node не NULL. Нет data — -1. */
int g_node_child_index(GNode *node, void *data)
{
	int n = 0;

	node = node->children;
	while (node) {
		if (node->data == data)
			return n;
		n++;
		node = node->next;
	}
	return -1;
}
