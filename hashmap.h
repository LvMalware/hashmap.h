/*
 *  hashmap.h - Header-only implementation of dynamic hash table/map data structure
 *  Copyright (C) 2025  Lucas V. Araujo <root@lva.sh>
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * // Example usage:
 *
 * #include <stdio.h>
 * #define HASHMAP_IMPLEMENTATION
 * #incude "hashmap.h"
 *
 * struct item {
 *      s_hashkey  key;
 *      int value;
 * };
 *
 * int main() {
 *      s_hashmap hm;
 *      hashmap_init(&hm);
 *      struct item some_item = {
 *          .key = HASHMAP_KEY("foo"),
 *          .value = 1337,
 *      };
 *
 *      hashmap_put(&hm, &some_item.key);
 *
 *      s_hashkey *found;
 *      if ((found = hashmap_get(&hm, HASHMAP_KEY("foo"))) != NULL) {
 *          struct item *foo = HASHMAP_ITEM(found, struct item, key); // <- key pointer, container struct, key field
 *          printf("Key foo has value %d\n", foo->value);
 *      } else {
 *          printf("Key foo was not found\n");
 *      }
 *
 *      hashmap_deinit(&hm);
 *
 *      return 0;
 * }
 */

#ifndef __HASHMAP_H
#define __HASHMAP_H

#include <stdio.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

/* HMAP_DEF -> you can define 'static inline' if you want */
#ifndef HMAP_DEF
#define HMAP_DEF
#endif /* HMAP_DEF */

/* maximum load factor -> insertion becomes slower as the load factor increases */
#ifndef HASHMAP_LOAD_FACTOR
#define HASHMAP_LOAD_FACTOR 0.8
#endif /* HASHMAP_LOAD_FACTOR */

/* initial size of the hashmap, set as a power of 2 for convenience. */
#define HASHMAP_CAP_DEFAULT ((size_t)8)
/* helper macro to cast a s_hashkey * into the containing item structure */
#define HASHMAP_ITEM(keyptr, type, field) (type *)((char *)keyptr-offsetof(type, field))
/* helper macro to cast a cstr into an hashmap_key struct */
#define HASHMAP_KEY(cstr) (s_hashkey){ .size = strlen(cstr), .data = (char *)cstr }
/* helper macro to check if two keys match */
#define HASHMAP_MATCHES(key_a, key_b) ((key_a).size == (key_b).size && \
                                       (key_a).data[0] == (key_b).data[0] && \
                                       memcmp((key_a).data, (key_b).data, (key_a).size) == 0)

typedef struct hashmap_key {
    size_t  size;
    char *  data;
} s_hashkey;

typedef struct hashmap {
    size_t          size;
    size_t          max_col;
    size_t          capacity;
    s_hashkey **    items;
} s_hashmap;

/* FNV-1a hash */
static inline size_t hashmap_hash(s_hashkey key) {
    size_t i, hash = 0xcbf29ce484222325;
    for (i = 0; i < key.size; ++ i) {
        hash ^= key.data[i];
        hash *= 0x100000001b3;
    }
    return hash;
}

void hashmap_init(s_hashmap *const);
void hashmap_deinit(s_hashmap *const);
void hashmap_init_cap(s_hashmap *const, size_t);
s_hashkey *hashmap_get(s_hashmap *const, s_hashkey);
void hashmap_put(s_hashmap *const, s_hashkey *const);
void hashmap_resize(s_hashmap *const, size_t);
s_hashkey *hashmap_remove(s_hashmap *const, s_hashkey);

#endif /* hashmap.h */

#ifdef HASHMAP_IMPLEMENTATION

#ifndef HASHMAP_IMPLEMENTATION_PRESENT
#define HASHMAP_IMPLEMENTATION_PRESENT

/* initialize the hashmap with the specified capacity */
HMAP_DEF void hashmap_init_cap(s_hashmap *const hm, size_t cap) {
    hm->size = 0;
    hm->max_col = 0;
    hm->capacity = cap;
    if ((hm->items = malloc(cap * sizeof(hm->items[0]))) == NULL) {
        fprintf(stderr, "%s:%d: Failed to allocate %lu bytes.\n", __FILE__, __LINE__, sizeof(hm->items[0]) * cap);
        abort();
    }
    memset(hm->items, 0, sizeof(hm->items[0]) * cap);
}

/* initialize the hashmap with a capacity of HASHMAP_CAP_DEFAULT items */
HMAP_DEF void hashmap_init(s_hashmap *const hm) {
    hashmap_init_cap(hm, HASHMAP_CAP_DEFAULT);
}

/* free the memory used by the hashmap. Note that this will not free the memory used by keys, so you must handle that
 * youself if necessary */
HMAP_DEF void hashmap_deinit(s_hashmap *const hm) {
    free(hm->items);
    memset(hm, 0, sizeof(*hm));
}

/* inserts the key into the hashmap. Initialization and resizing is performed as needed */
HMAP_DEF void hashmap_put(s_hashmap *const hm, s_hashkey *const item) {
    size_t hash, i;

    if (hm->capacity == 0) {
        hashmap_init(hm);
    } else if ((double)hm->size/(double)hm->capacity >= HASHMAP_LOAD_FACTOR) {
        hashmap_resize(hm, hm->capacity << 1);
    }

    i = 0;
    hash = hashmap_hash(*item) % hm->capacity;
    while (hm->items[hash] != NULL && !HASHMAP_MATCHES(*hm->items[hash], *item)) {
        ++ i;
        hash = (hash + 1) % hm->capacity;
    }

    if (i > hm->max_col) {
        hm->max_col = i;
    }

    if (hm->items[hash] == NULL) {
        ++ hm->size;
    }

    hm->items[hash] = item;
}

/* search and return a given key (or NULL if the key isn't found) */
HMAP_DEF s_hashkey *hashmap_get(s_hashmap *const hm, s_hashkey key) {
    size_t hash, i;

    hash = hashmap_hash(key) % hm->capacity;

    for (i = 0; i <= hm->max_col; ++ i) {
        if (hm->items[hash] != NULL && HASHMAP_MATCHES(key, *hm->items[hash])) {
            return hm->items[hash];
        }
        hash = (hash + 1) % hm->capacity;
    }

    return NULL;
}

/* re-hash and re-insert all items, changing the current hash capacity. The new capacity cannot be decreased if this 
 * would cause the load factor to increase beyond HASHMAP_LOAD_FACTOR */
HMAP_DEF void hashmap_resize(s_hashmap *const hm, size_t capacity) {
    if ((HASHMAP_LOAD_FACTOR * capacity) >= hm->size) {
        s_hashmap new_hm;
        hashmap_init_cap(&new_hm, capacity);

        size_t i;
        for (i = 0; i < hm->capacity; ++ i) {
            if (hm->items[i] != NULL) {
                hashmap_put(&new_hm, hm->items[i]);
            }
        }

        hashmap_deinit(hm);
        *hm = new_hm;
    }
}

/* removes and returns the specified key. Note that key removals may leave holes in the hashmap that would make the
 * search less efficient. It is recommended to use hashmap_resize() afterwards if many keys are being removed */
HMAP_DEF s_hashkey *hashmap_remove(s_hashmap *const hm, s_hashkey key) {
    size_t hash, i;
    s_hashkey *found;

    hash = hashmap_hash(key) % hm->capacity;

    for (i = 0; i <= hm->max_col; ++ i) {
        if ((found = hm->items[hash]) != NULL && HASHMAP_MATCHES(key, *found)) {
            -- hm->size;
            hm->items[hash] = NULL;
            return found;
        }
        hash = (hash + 1) % hm->capacity;
    }

    return NULL;
}

#endif /* HASHMAP_IMPLEMENTATION_PRESENT */

#endif /* HASHMAP_IMPLEMENTATION */
