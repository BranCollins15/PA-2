#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hash.h"

uint32_t jenkins_one_at_a_time_hash(const char *key) {
    uint32_t hash = 0;
    size_t len = strlen(key);
    
    for (size_t i = 0; i < len; i++) {
        hash += key[i];
        hash += (hash << 10);
        hash ^= (hash >> 6);
    }
    hash += (hash << 3);
    hash ^= (hash >> 11);
    hash += (hash << 15);
    
    return hash;
}

int hash_insert(hashRecord **head, const char *name, uint32_t salary) {
    uint32_t hash = jenkins_one_at_a_time_hash(name);
    
    // Check for duplicate
    hashRecord *current = *head;
    while (current != NULL) {
        if (current->hash == hash && strcmp(current->name, name) == 0) {
            return -1; // Duplicate found
        }
        current = current->next;
    }
    
    // Create new node
    hashRecord *new_node = malloc(sizeof(hashRecord));
    if (new_node == NULL) {
        return -1;
    }
    
    new_node->hash = hash;
    strncpy(new_node->name, name, 49);
    new_node->name[49] = '\0';
    new_node->salary = salary;
    new_node->next = *head;
    *head = new_node;
    
    return 0;
}

hashRecord* hash_delete(hashRecord **head, const char *name) {
    uint32_t hash = jenkins_one_at_a_time_hash(name);
    
    hashRecord *current = *head;
    hashRecord *prev = NULL;
    
    while (current != NULL) {
        if (current->hash == hash && strcmp(current->name, name) == 0) {
            if (prev == NULL) {
                *head = current->next;
            } else {
                prev->next = current->next;
            }
            return current;
        }
        prev = current;
        current = current->next;
    }
    
    return NULL;
}

int hash_update(hashRecord **head, const char *name, uint32_t new_salary, uint32_t *old_salary) {
    uint32_t hash = jenkins_one_at_a_time_hash(name);
    
    hashRecord *current = *head;
    while (current != NULL) {
        if (current->hash == hash && strcmp(current->name, name) == 0) {
            *old_salary = current->salary;
            current->salary = new_salary;
            return 0;
        }
        current = current->next;
    }
    
    return -1;
}

hashRecord* hash_search(hashRecord **head, const char *name) {
    uint32_t hash = jenkins_one_at_a_time_hash(name);
    
    hashRecord *current = *head;
    while (current != NULL) {
        if (current->hash == hash && strcmp(current->name, name) == 0) {
            return current;
        }
        current = current->next;
    }
    
    return NULL;
}

// Comparison function for qsort
int compare_records(const void *a, const void *b) {
    const hashRecord *ra = *(const hashRecord**)a;
    const hashRecord *rb = *(const hashRecord**)b;
    
    if (ra->hash < rb->hash) return -1;
    if (ra->hash > rb->hash) return 1;
    return 0;
}

void hash_print(hashRecord **head) {
    // Count nodes
    int count = 0;
    hashRecord *current = *head;
    while (current != NULL) {
        count++;
        current = current->next;
    }
    
    if (count == 0) {
        printf("Current Database:\n(empty)\n");
        return;
    }
    
    // Create array of pointers
    hashRecord **records = malloc(count * sizeof(hashRecord*));
    current = *head;
    for (int i = 0; i < count; i++) {
        records[i] = current;
        current = current->next;
    }
    
    // Sort by hash
    qsort(records, count, sizeof(hashRecord*), compare_records);
    
    // Print
    printf("Current Database:\n");
    for (int i = 0; i < count; i++) {
        printf("%u,%s,%u\n", records[i]->hash, records[i]->name, records[i]->salary);
    }
    
    free(records);
}

void hash_destroy(hashRecord **head) {
    hashRecord *current = *head;
    while (current != NULL) {
        hashRecord *next = current->next;
        free(current);
        current = next;
    }
    *head = NULL;
}