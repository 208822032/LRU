/*
key/value 为int 
get/put 为O(1)
双向链表 + 链式哈希

双向链表负责“最近/最久”顺序，哈希表负责 O(1) 定位节点；
get/put 都是「查哈希 → 调链表」；
容量满时从尾部淘汰。
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//定义双向链表
typedef struct LRUNode {
    int key;
    int value;
    struct LRUNode* prev;
    struct LRUNode* next;

    //hash链接
    struct LRUNode* hnext;
} LRUNode;

typedef struct {
    int capacity;
    int size;

    LRUNode* head;
    LRUNode* tail;

    //hash
    int bucket_count;
    LRUNode** buckets;
} LRUCache;

static unsigned lru_hash_int(int key) {
    // A simple integer hash (works fine for interview)
    unsigned x = (unsigned)key;
    x ^= x >> 16;
    x *= 0x7feb352dU;
    x ^= x >> 15;
    x *= 0x846ca68bU;
    x ^= x >> 16;
    return x;
}

static int lru_bucket_index(LRUCache* c, int key) {
    return (int)(lru_hash_int(key) % (unsigned)c->bucket_count);
}

static void list_remove(LRUNode* node) {
    node->prev->next = node->next;
    node->next->prev = node->prev;
    node->prev = node->next = NULL;
}

static void list_push_front(LRUCache* c, LRUNode* node) {
    // insert right after head
    node->next = c->head->next;
    node->prev = c->head;
    c->head->next->prev = node;
    c->head->next = node;
}

static LRUNode* list_pop_back(LRUCache* c) {
    // remove the real last node (before tail)
    LRUNode* node = c->tail->prev;
    if (node == c->head) return NULL; // empty
    list_remove(node);
    return node;
}

static LRUNode* hash_find(LRUCache* c, int key) {
    int idx = lru_bucket_index(c, key);
    LRUNode* cur = c->buckets[idx];
    while (cur) {
        if (cur->key == key) return cur;
        cur = cur->hnext;
    }
    return NULL;
}

static void hash_insert(LRUCache* c, LRUNode* node) {
    int idx = lru_bucket_index(c, node->key);
    node->hnext = c->buckets[idx];
    c->buckets[idx] = node;
}

static void hash_erase(LRUCache* c, int key) {
    int idx = lru_bucket_index(c, key);
    LRUNode* cur = c->buckets[idx];
    LRUNode* prev = NULL;
    while (cur) {
        if (cur->key == key) {
            if (prev) prev->hnext = cur->hnext;
            else c->buckets[idx] = cur->hnext;
            cur->hnext = NULL;
            return;
        }
        prev = cur;
        cur = cur->hnext;
    }
}

LRUCache* lru_create(int capacity) {
    if (capacity <= 0) return NULL;

    LRUCache* c = (LRUCache*)calloc(1, sizeof(LRUCache));
    if (!c) return NULL;

    c->capacity = capacity;
    c->size = 0;

    // choose a bucket count (power-of-two-ish or a prime). Here: 2*cap + 1
    c->bucket_count = capacity * 2 + 1;
    c->buckets = (LRUNode**)calloc((size_t)c->bucket_count, sizeof(LRUNode*));
    if (!c->buckets) {
        free(c);
        return NULL;
    }

    // dummy head/tail
    c->head = (LRUNode*)calloc(1, sizeof(LRUNode));
    c->tail = (LRUNode*)calloc(1, sizeof(LRUNode));
    if (!c->head || !c->tail) {
        free(c->buckets);
        free(c->head);
        free(c->tail);
        free(c);
        return NULL;
    }
    c->head->next = c->tail;
    c->tail->prev = c->head;
    return c;
}

int lru_get(LRUCache* c, int key, int* out_value) {
    if (!c) return 0;
    LRUNode* node = hash_find(c, key);
    if (!node) return 0;

    // move to front (most recent)
    list_remove(node);
    list_push_front(c, node);

    if (out_value) *out_value = node->value;
    return 1;
}

void lru_put(LRUCache* c, int key, int value) {
    if (!c) return;

    LRUNode* node = hash_find(c, key);
    if (node) {
        // update + promote
        node->value = value;
        list_remove(node);
        list_push_front(c, node);
        return;
    }

    // need a new node
    if (c->size == c->capacity) {
        // evict LRU (back)
        LRUNode* victim = list_pop_back(c);
        if (victim) {
            hash_erase(c, victim->key);
            free(victim);
            c->size--;
        }
    }

    LRUNode* nn = (LRUNode*)calloc(1, sizeof(LRUNode));
    nn->key = key;
    nn->value = value;

    list_push_front(c, nn);
    hash_insert(c, nn);
    c->size++;
}

void lru_free(LRUCache* c) {
    if (!c) return;

    // free list nodes (real nodes between head and tail)
    LRUNode* cur = c->head->next;
    while (cur && cur != c->tail) {
        LRUNode* nxt = cur->next;
        free(cur);
        cur = nxt;
    }

    free(c->head);
    free(c->tail);
    free(c->buckets);
    free(c);
}

int main() {
    LRUCache* c = lru_create(2);
    lru_put(c, 1, 10);
    lru_put(c, 2, 20);

    int v;
    printf("get 1: %d\n", lru_get(c, 1, &v) ? v : -1); // 10

    lru_put(c, 3, 30); // evict key 2

    printf("get 2: %d\n", lru_get(c, 2, &v) ? v : -1); // -1
    printf("get 3: %d\n", lru_get(c, 3, &v) ? v : -1); // 30

    lru_free(c);
    return 0;
}