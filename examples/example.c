#include "hashtable.h"

#include <stdio.h>
#include <string.h>

static bool string_cmp(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b) == 0;
}

static uint32_t string_hash(const void *p)
{
    const char *s = (const char *)p;
    uint32_t h = 0;
    while (*s)
        h = h * 31 + (unsigned char)(*s++);
    return h;
}

int main(void)
{
    Hashtable *ht = hashtable_create(8, string_cmp, string_hash);

    hashtable_insert(ht, "Kinto", "Demi-God", true);
    hashtable_insert(ht, "Alice", "Priest", true);

    printf("Kinto: %s\n", (char *)hashtable_lookup(ht, "Kinto"));
    printf("Alice: %s\n", (char *)hashtable_lookup(ht, "Alice"));

    hashtable_delete(ht, "Kinto");
    printf("Kinto after delete: %s\n", (char *)hashtable_lookup(ht, "Kinto"));

    hashtable_destroy(ht);
    return 0;
}
