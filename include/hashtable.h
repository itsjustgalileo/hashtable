#ifndef HASHTABLE_H_
#define HASHTABLE_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Set up for C function definitions, even when using C++ */
#ifdef __cplusplus
extern "C" {
#endif

    typedef struct HashItem HashItem;
    typedef struct Hashtable Hashtable;

    typedef bool (*compare_func)(const void *, const void *);
    typedef uint32_t (*hash_func)(const void *);

    extern Hashtable *hashtable_create(size_t initial_capacity,
                                       compare_func cmp_fn, hash_func hash_fn);
    extern void hashtable_destroy(Hashtable *ht);

    extern bool hashtable_insert(Hashtable *ht, void *key, void *value,
                                 bool replace);
    extern void *hashtable_lookup(Hashtable *ht, void *key);
    extern bool hashtable_delete(Hashtable *ht, void *key);

    extern bool hashtable_empty(Hashtable *ht);

/* Ends C function definitions when using C++ */
#ifdef __cplusplus
}
#endif

#endif /* !HASHTABLE_H_ */
