#include "stdio.h"
#include <assert.h>
#include <stddef.h>
#include <stdlib.h>

typedef struct SNode {
    struct SNode *next;
    int hcode; /* the hashcode which will be returned by a hash func */
} SNode;

typedef struct {
    SNode **table;
    size_t size;
    size_t capacity;
} HashTable;

// https://mojoauth.com/security-guides/sha-256-vs-bernsteins-hash-djb2
unsigned long hash(unsigned char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = *str++))
        hash = ((hash << 5) + hash) + c; /* hash * 33 + c */
    return hash;
}

void ht_init(HashTable *htable, size_t n) {
    assert(n > 0 && ((n - 1) & n) == 0); /* n should be power of 2 */
    htable->table = (SNode **)calloc(n, sizeof(SNode));
    htable->size = n;
    htable->capacity = 0;
}

/* insert a node to the hashtable */
void ht_insert(HashTable *htable, SNode *node) {
    /* incase hashmap is not initialized */
    if (!htable->table) {
        ht_init(htable, htable->size);
    }
    size_t pos = node->hcode % htable->size;
    SNode **existing_node = &htable->table[pos];
    node->next = *existing_node; /* insert at the beginning of the linked list */
    *existing_node = node;
    htable->capacity++;
}

SNode **ht_search(HashTable *htable, SNode *needle, int (*eq)(SNode *, SNode *)) {
    size_t pos = needle->hcode % htable->size;
    SNode **existing_node = &htable->table[pos];
    SNode *cur = *existing_node;

    while (cur) {
        if (cur->hcode == needle->hcode && eq(cur, needle)) {
            return existing_node; /* returning the parent node could be use for deletion */
        }
        existing_node = &cur->next;
        cur = cur->next;
    }

    return NULL;
}

/* Not tested */
SNode *ht_delete(HashTable *htable, SNode *key, int (*eq)(SNode *, SNode *)) {
    SNode **parent_next = ht_search(htable, key, eq);
    SNode *cur = *parent_next;
    *parent_next = cur->next;
    return cur;
}
