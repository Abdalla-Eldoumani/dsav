// Random inserts and deletes on the red-black tree and the search tree, with
// the rules of both checked from C after every one.
#include <stdio.h>
#include <stdlib.h>

#define VALUES 100
#define ROUNDS 60
#define STEPS  3000

// The node layouts at the top of rbt_viz.asm and bst_viz.asm
struct rb {
    int value;
    struct rb *left, *right, *parent;
    char red;
    long seen;
};

struct bst {
    int value;
    struct bst *left, *right;
    long seen;
};

extern struct rb *rb_root;
struct rb *rb_create_node(int value);
struct rb *rb_insert(struct rb **root, int value);
struct rb *rb_search(struct rb *node, int value);
int rb_delete(struct rb **root, int value);
void rb_free_all(struct rb **root);

int bst_insert(struct bst **root, int value);
struct bst *bst_search(struct bst *node, int value);
void bst_delete(struct bst **root, int value);
void bst_free_all(struct bst **root);

static struct rb *nil;          // the shared black leaf
static char member[VALUES];     // what both trees should be holding
static int met;                 // nodes the walk under way has met
static long step;
static const char *doing;
static int value;

static void broken(const char *rule) {
    printf("step %ld, %s %d: %s\n", step, doing, value, rule);
    exit(1);
}

// Returns how many black nodes every path from here down goes through
static int walk_rb(struct rb *n, struct rb *parent, int low, int high) {
    if (n == nil) return 1;
    met++;
    if (n->value <= low || n->value >= high) broken("red-black tree out of order");
    if (!member[n->value]) broken("red-black tree holds a deleted value");
    if (n->parent != parent) broken("a node points at the wrong parent");
    if (n->red && (n->left->red || n->right->red)) broken("a red node has a red child");

    int left = walk_rb(n->left, n, low, n->value);
    int right = walk_rb(n->right, n, n->value, high);
    if (left != right) broken("two paths pass different numbers of black nodes");
    return left + !n->red;
}

static void walk_bst(struct bst *n, int low, int high) {
    if (!n) return;
    met++;
    if (n->value <= low || n->value >= high) broken("search tree out of order");
    if (!member[n->value]) broken("search tree holds a deleted value");
    walk_bst(n->left, low, n->value);
    walk_bst(n->right, n->value, high);
}

int main(void) {
    struct bst *plain = NULL;
    struct rb *first = rb_create_node(0);
    nil = first->left;
    free(first);

    srandom(7);
    for (int round = 0; round < ROUNDS; round++) {
        int range = 5 + random() % (VALUES - 5);
        int inserts = 30 + random() % 45;       // out of 100
        int size = 0;

        for (int i = 0; i < STEPS; i++) {
            step++;
            value = random() % range;
            if (random() % 100 < inserts) {
                doing = "insert";
                rb_insert(&rb_root, value);
                if (bst_insert(&plain, value) == member[value]) broken("search tree kept a repeat");
                size += !member[value];
                member[value] = 1;
            } else {
                doing = "delete";
                if (rb_delete(&rb_root, value) != member[value]) broken("red-black tree deleted the wrong thing");
                bst_delete(&plain, value);
                size -= member[value];
                member[value] = 0;
            }

            met = 0;
            if (rb_root && rb_root != nil) {
                if (rb_root->red) broken("the root is red");
                walk_rb(rb_root, NULL, -1, VALUES);
            }
            if (met != size) broken("red-black tree lost a value");

            met = 0;
            walk_bst(plain, -1, VALUES);
            if (met != size) broken("search tree lost a value");

            if (!rb_search(rb_root, value) != !member[value]) broken("red-black search is wrong");
            if (!bst_search(plain, value) != !member[value]) broken("search tree search is wrong");
        }

        rb_free_all(&rb_root);
        bst_free_all(&plain);
        for (int v = 0; v < VALUES; v++) member[v] = 0;
    }

    printf("%ld random inserts and deletes, and both trees kept their rules after every one\n", step);
    return 0;
}
