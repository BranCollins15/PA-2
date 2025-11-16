
#ifndef HASH_H
#define HASH_H

#include <stdint.h>

typedef struct hash_struct {
    uint32_t hash;
    char name[50];
    uint32_t salary;
    struct hash_struct *next;
} hashRecord;

uint32_t jenkins_one_at_a_time_hash(const char *key);
int hash_insert(hashRecord **head, const char *name, uint32_t salary);
hashRecord* hash_delete(hashRecord **head, const char *name);
int hash_update(hashRecord **head, const char *name, uint32_t new_salary, uint32_t *old_salary);
hashRecord* hash_search(hashRecord **head, const char *name);
void hash_print(hashRecord **head);
void hash_destroy(hashRecord **head);

#endif