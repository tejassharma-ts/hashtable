#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BUFFER_SIZE 256
#define MAX_TOKEN 50

void die(char *name) {
    printf("die %s\n", name);
    exit(0);
}

typedef struct {
    char *token; /* point to the memory in heap to store token */
    int pos;
    int finished;
} TokenInit;

typedef struct SNode {
    struct SNode *next;
} SNode;

/* container of key and value */
typedef struct {
    char key[MAX_TOKEN];
    size_t value;
    int taken; /* 1 = already picked for the top list */
    SNode next;
} Cell;

/* list of Cell (key-value) pairs */
typedef struct {
    SNode *root;
    SNode *last;
    size_t size;
} Store;

int get_token(TokenInit *container, FILE *file) {

    if (container->finished) {
        return -1;
    }

    /* set null to byte array on subsequent calls */
    if (container->token) {
        memset(container->token, '\0', MAX_TOKEN);
    }

    /* initial allocate memory on the head for first call */
    if (container->token == NULL) {
        container->token = (char *)calloc(MAX_TOKEN, sizeof(char));
        if (container->token == NULL) {
            return -1;
        }
    }

    int ch;
    while (1) {
        /*  token size limit exceed */
        if (container->pos > MAX_TOKEN) {
            printf("Token size limit exceed\n");
            return -1;
        }

        ch = fgetc(file);
        if (ch == EOF) {
            container->token[container->pos] = '\0';
            container->pos = 0;
            container->finished = 1;
            break;
        }

        if (!isgraph(ch)) {
            int c;
            while ((c = fgetc(file))) {
                if (c == EOF) {
                    container->finished = 1;
                    break;
                }
                /* Printable characters, excluding spaces */
                if (isgraph(c)) {
                    ungetc(c, file);
                    break;
                }
            }
            container->token[container->pos] = '\0';
            container->pos = 0;
            break;
        } else {
            container->token[container->pos++] = ch;
        }
    }

    return 0;
}

Cell *get_structure(SNode *node) { return (Cell *)((char *)node - offsetof(Cell, next)); }

void initTokenContainer(TokenInit *container) {
    container->token = NULL;
    container->pos = 0;
    container->finished = 0;
}

void s_insert(Store *store, SNode *node) {
    store->size++;
    /* root is null */
    if (store->root == NULL) {
        node->next = NULL;
        store->root = node;
        store->last = node;
        return;
    }
    node->next = NULL;
    store->last->next = node;
    store->last = node;
}

/* though our data structure shouldn't be knowing what is the data we are
 * storing in it but, how we supposed to find the node containing the key
 * without sending one? It's intrusive but I guess not generic? IDK
 * */
SNode *s_search(Store *store, char *key) {
    SNode *cur = store->root;

    Cell *structure = NULL;
    while (cur) {
        structure = get_structure(cur);
        if (strcmp(structure->key, key) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

int main() {
    FILE *file = fopen("file.txt", "r");
    char buffer[BUFFER_SIZE];
    memset(buffer, 0, BUFFER_SIZE);

    if (!file) {
        die("fopen()");
    }

    TokenInit tokenContainer;
    initTokenContainer(&tokenContainer);

    Store store = {.root = NULL, .size = 0};

    int ntoken = 1;
    while (ntoken) {
        if (get_token(&tokenContainer, file)) {
            break;
        };

        SNode *target;
        Cell *structure;
        if ((target = s_search(&store, tokenContainer.token))) {
            structure = get_structure(target);
            structure->value++;
        } else {
            Cell *cell = (Cell *)malloc(sizeof(Cell));
            strcpy(cell->key, tokenContainer.token);
            cell->value = 1;
            s_insert(&store, &cell->next);
        }
    }
    /* TODO: fix memory leaks */
    /* Use hashtable instead of linked list */

    free(tokenContainer.token);
    fclose(file);
    return 0;
}
