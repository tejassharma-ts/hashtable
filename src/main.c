#include <ctype.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "./hashtable.c"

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

/* container of key and value */
typedef struct {
    char key[MAX_TOKEN];
    size_t value;
    SNode node;
} Cell;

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

Cell *get_structure(SNode *node) { return (Cell *)((char *)node - offsetof(Cell, node)); }

void initTokenContainer(TokenInit *container) {
    container->token = NULL;
    container->pos = 0;
    container->finished = 0;
}

/* though our data structure shouldn't be knowing what is the data we are
 * storing in it but, how we supposed to find the node containing the key
 * without sending one? It's intrusive but I guess not generic? IDK
 * */

int eq(SNode *n, SNode *m) {
    Cell *nStruct = get_structure(n);
    Cell *mStruct = get_structure(m);
    return !strcmp(nStruct->key, mStruct->key);
}

int compare(const void *p1, const void *p2) {
    SNode *a = *(SNode **)p1;
    SNode *b = *(SNode **)p2;

    Cell *p = get_structure(a);
    Cell *q = get_structure(b);

    return (p->value < q->value) - (p->value > q->value);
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

    clock_t begin = clock();

    HashTable db;
    ht_init(&db, 16);

    size_t ntokens = 0;
    for (; ntokens < 70000; ++ntokens) {
        if (get_token(&tokenContainer, file)) {
            break;
        };

        /* Temp cell just for for searching */
        Cell target;
        strcpy(target.key, tokenContainer.token);
        target.node.hcode = hash((unsigned char *)tokenContainer.token);
        SNode **found = ht_search(&db, &target.node, eq);

        if (found != NULL) {
            SNode *node = *found; /* since (*)found points to the actuall node */
            Cell *nodeStruct = get_structure(node);
            nodeStruct->value++;
        }

        else {
            /* insertion */
            Cell *cell = (Cell *)malloc(sizeof(Cell));
            strcpy(cell->key, tokenContainer.token);
            cell->value = 1;
            cell->node.hcode = hash((unsigned char *)cell->key);
            ht_insert(&db, &cell->node);
        }
    }

    printf("Number of Tokens: %zu\n", ntokens);

    SNode **kvs = calloc(db.capacity, sizeof(SNode *));

    int j = 0;
    for (size_t i = 0; i < db.size; ++i) {
        SNode *node = db.table[i];
        while (node) {
            Cell *nstruct = get_structure(node);
            if (nstruct) {
                kvs[j++] = &nstruct->node;
            }
            node = node->next;
        }
    }

    qsort(kvs, db.capacity, sizeof(SNode *), compare);

    size_t top = 10;
    for (size_t i = 0; i < top; ++i) {
        if (kvs[i]) {
            Cell *nstruct = get_structure(kvs[i]);
            printf("Key %s, Freq %zu\n", nstruct->key, nstruct->value);
        }
    }

    clock_t end = clock();
    double time_spent = (double)(end - begin) / CLOCKS_PER_SEC;
    printf("Time Elapased %.03fs", time_spent);

    /* TODO: fix memory leaks */
    /* Use hashtable instead of linked list */

    free(tokenContainer.token);
    fclose(file);
    return 0;
}
