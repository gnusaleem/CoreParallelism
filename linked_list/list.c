#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/list.h>
#include <linux/slab.h>
#include <linux/mutex.h>

static DEFINE_MUTEX(my_mutex);
typedef struct node {
	int val;
	struct list_head list;
} node_t;

LIST_HEAD(my_list);

static int __init init_list(void) {
	int i = 1;
	node_t *node1, *node2, *temp;

	node1 = kmalloc(sizeof(*node1), GFP_KERNEL);
	if (!node1) {
		return -ENOMEM;
	}

	node1->val = 10;
	mutex_lock(&my_mutex);
	list_add_tail(&node1->list, &my_list);
	mutex_unlock(&my_mutex);
	node2 = kmalloc(sizeof(*node2), GFP_KERNEL);
	if (!node2) {
		return -ENOMEM;
	}

	node2->val = 20;
	mutex_lock(&my_mutex);
	list_add_tail(&node2->list, &my_list);
	mutex_unlock(&my_mutex);

	mutex_lock(&my_mutex);
	pr_info("Acquired lock\n");
	list_for_each_entry(temp, &my_list, list) {
		pr_info("pos = %d, val = %d\n", i, temp->val);
		i++;
	}
	pr_info("Releasing the lock\n");
	mutex_unlock(&my_mutex);


	pr_info("List: Nodes added\n");

	return 0;
}

static void __exit list_exit(void) {
	node_t *temp, *node;

	mutex_lock(&my_mutex);
	list_for_each_entry_safe(node, temp, &my_list, list) {
		pr_info("Deleting the elements %d\n", node->val);
		list_del(&node->list);
		kfree(node);
	}
	mutex_unlock(&my_mutex);
}

module_init(init_list);
module_exit(list_exit);

MODULE_LICENSE("GPL");
