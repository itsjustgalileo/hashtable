#include "hashtable.h"

#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>

#define SLOT_EMPTY 0x0
#define SLOT_LIVE 0x1
#define SLOT_DELETED 0x2

typedef struct HashItem {
    void *key;
    void *value;
    uint32_t meta;
    uint32_t hash;
} HashItem;

typedef struct Hashtable {
    HashItem *items;
    size_t capacity;
    size_t count;
    compare_func cmp_fn;
    hash_func hash_fn;
} Hashtable;

static size_t clamp_initial_capacity(size_t capacity)
{
    return capacity == 0 ? 8 : capacity;
}

Hashtable *hashtable_create(size_t initial_capacity, compare_func cmp_fn,
                            hash_func hash_fn)
{
    if (!cmp_fn || !hash_fn)
        return NULL;

    initial_capacity = clamp_initial_capacity(initial_capacity);

    Hashtable *ht = (Hashtable *)calloc(1, sizeof(Hashtable));
    if (!ht)
        return NULL;

    ht->items = (HashItem *)calloc(initial_capacity, sizeof(HashItem));
    if (!ht->items) {
        free(ht);
        return NULL;
    }

    ht->capacity = initial_capacity;
    ht->count = 0;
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

static bool hashtable_resize(Hashtable *ht, size_t new_capacity)
{
    assert(ht && new_capacity >= ht->count);

    HashItem *new_items = (HashItem *)calloc(new_capacity, sizeof(HashItem));
    if (!new_items)
        return false;

    for (size_t i = 0; i < ht->capacity; ++i) {
        HashItem *old = &ht->items[i];
        if (!(old->meta & SLOT_LIVE))
            continue;

        uint32_t index = old->hash % new_capacity;
        for (size_t j = 0; j < new_capacity; ++j) {
            size_t candidate = (index + j) % new_capacity;
            HashItem *item = &new_items[candidate];
            if (item->meta == SLOT_EMPTY) {
                item->key = old->key;
                item->value = old->value;
                item->hash = old->hash;
                item->meta = SLOT_LIVE;
                break;
            }
        }
    }

    free(ht->items);
    ht->items = new_items;
    ht->capacity = new_capacity;
    return true;
}

bool hashtable_insert(Hashtable *ht, void *key, void *value, bool replace)
{
    assert(ht && key);

    // Resize if load factor > 0.7
    if (ht->count + 1 > (size_t)(ht->capacity * 0.7)) {
        if (!hashtable_resize(ht, ht->capacity * 2))
            return false;
    }

    uint32_t hash = ht->hash_fn(key);
    uint32_t index = hash % ht->capacity;

    HashItem *first_deleted = NULL;

    for (size_t i = 0; i < ht->capacity; ++i) {
        size_t candidate_index = (index + i) % ht->capacity;
        HashItem *item = &ht->items[candidate_index];

        if (item->meta == SLOT_EMPTY) {
            HashItem *target = first_deleted ? first_deleted : item;
            target->key = key;
            target->value = value;
            target->hash = hash;
            target->meta = SLOT_LIVE;
            ht->count++;
            return true;
        } else if (item->meta == SLOT_DELETED) {
            if (!first_deleted)
                first_deleted = item;
        } else if (item->meta & SLOT_LIVE) {
            if (item->hash == hash && ht->cmp_fn(item->key, key)) {
                if (replace)
                    item->value = value;
                return replace;
            }
        }
    }

    if (first_deleted) {
        first_deleted->key = key;
        first_deleted->value = value;
        first_deleted->hash = hash;
        first_deleted->meta = SLOT_LIVE;
        ht->count++;
        return true;
    }

    return false;
}

void *hashtable_lookup(Hashtable *ht, void *key)
{
    assert(ht && key);

    uint32_t hash = ht->hash_fn(key);
    uint32_t index = hash % ht->capacity;

    for (size_t i = 0; i < ht->capacity; ++i) {
        size_t candidate_index = (index + i) % ht->capacity;
        HashItem *item = &ht->items[candidate_index];

        if (item->meta == SLOT_EMPTY)
            return NULL;
        if (item->meta == SLOT_DELETED)
            continue;
        if ((item->meta & SLOT_LIVE) && item->hash == hash
            && ht->cmp_fn(item->key, key))
            return item->value;
    }

    return NULL;
}

bool hashtable_delete(Hashtable *ht, void *key)
{
    assert(ht && key);

    uint32_t hash = ht->hash_fn(key);
    uint32_t index = hash % ht->capacity;

    for (size_t i = 0; i < ht->capacity; ++i) {
        size_t candidate_index = (index + i) % ht->capacity;
        HashItem *item = &ht->items[candidate_index];

        if (item->meta == SLOT_EMPTY)
            return false;
        if (item->meta == SLOT_DELETED)
            continue;
        if ((item->meta & SLOT_LIVE) && item->hash == hash
            && ht->cmp_fn(item->key, key)) {
            item->meta = SLOT_DELETED;
            ht->count--;
            return true;
        }
    }

    return false;
}
