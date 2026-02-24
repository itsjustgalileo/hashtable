#include "hashtable.h"

#include <assert.h>
#include <stdlib.h>
#include <string.h>

struct HashItem {
    void *key;
    void *value;
    uint32_t hash;
    uint32_t dist; /* probe distance */
};

struct Hashtable {
    HashItem *items;
    size_t capacity;
    size_t count;
    compare_func cmp_fn;
    hash_func hash_fn;
};

static size_t clamp_initial_capacity(size_t cap)
{
    return cap < 8 ? 8 : cap;
}

Hashtable *hashtable_create(size_t initial_capacity, compare_func cmp_fn,
                            hash_func hash_fn)
{
    if (!cmp_fn || !hash_fn)
        return NULL;

    Hashtable *ht = calloc(1, sizeof *ht);
    if (!ht)
        return NULL;

    ht->capacity = clamp_initial_capacity(initial_capacity);
    ht->items = calloc(ht->capacity, sizeof *ht->items);
    if (!ht->items) {
        free(ht);
        return NULL;
    }

    ht->cmp_fn = cmp_fn;
    ht->hash_fn = hash_fn;
    return ht;
}

void hashtable_destroy(Hashtable *ht)
{
    if (!ht)
        return;
    free(ht->items);
    free(ht);
}

static bool hashtable_resize(Hashtable *ht, size_t new_cap)
{
    HashItem *old_items = ht->items;
    size_t old_cap = ht->capacity;

    HashItem *new_items = calloc(new_cap, sizeof *new_items);
    if (!new_items)
        return false;

    ht->items = new_items;
    ht->capacity = new_cap;
    ht->count = 0;

    for (size_t i = 0; i < old_cap; ++i) {
        if (old_items[i].key) {
            hashtable_insert(ht, old_items[i].key, old_items[i].value, true);
        }
    }

    free(old_items);
    return true;
}

bool hashtable_insert(Hashtable *ht, void *key, void *value, bool replace)
{
    assert(ht && key);

    if ((ht->count + 1) * 100 >= ht->capacity * 85) {
        if (!hashtable_resize(ht, ht->capacity * 2))
            return false;
    }

    uint32_t hash = ht->hash_fn(key);
    size_t idx = hash % ht->capacity;

    HashItem incoming = {.key = key, .value = value, .hash = hash, .dist = 0};

    for (;;) {
        HashItem *slot = &ht->items[idx];

        /* Empty slot */
        if (!slot->key) {
            *slot = incoming;
            ht->count++;
            return true;
        }

        /* Same key */
        if (slot->hash == hash && ht->cmp_fn(slot->key, key)) {
            if (replace) {
                slot->value = value;
                return true;
            }
            return false;
        }

        /* Robin Hood condition */
        if (slot->dist < incoming.dist) {
            HashItem tmp = *slot;
            *slot = incoming;
            incoming = tmp;
        }

        incoming.dist++;
        idx = (idx + 1) % ht->capacity;
    }
}

void *hashtable_lookup(Hashtable *ht, void *key)
{
    assert(ht && key);

    uint32_t hash = ht->hash_fn(key);
    size_t idx = hash % ht->capacity;
    uint32_t dist = 0;

    for (;;) {
        HashItem *slot = &ht->items[idx];

        if (!slot->key)
            return NULL;

        if (slot->dist < dist)
            return NULL;

        if (slot->hash == hash && ht->cmp_fn(slot->key, key))
            return slot->value;

        dist++;
        idx = (idx + 1) % ht->capacity;
    }
    return NULL;
}

bool hashtable_delete(Hashtable *ht, void *key)
{
    assert(ht && key);

    uint32_t hash = ht->hash_fn(key);
    size_t idx = hash % ht->capacity;
    uint32_t dist = 0;

    for (;;) {
        HashItem *slot = &ht->items[idx];

        if (!slot->key)
            return false;

        if (slot->dist < dist)
            return false;

        if (slot->hash == hash && ht->cmp_fn(slot->key, key))
            break;

        dist++;
        idx = (idx + 1) % ht->capacity;
    }

    /* Backward shift */
    size_t cur = idx;
    for (;;) {
        size_t next = (cur + 1) % ht->capacity;
        HashItem *n = &ht->items[next];

        if (!n->key || n->dist == 0) {
            memset(&ht->items[cur], 0, sizeof(HashItem));
            break;
        }

        ht->items[cur] = *n;
        ht->items[cur].dist--;
        cur = next;
    }

    ht->count--;
    return true;
}

bool hashtable_empty(Hashtable *ht)
{
    assert(ht);
    return (ht->count == 0);
}
