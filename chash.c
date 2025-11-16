#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <pthread.h>
#include <sys/time.h>
#include "hash.h"
#include "rwlock.h"

#define MAX_LINE 256
#define MAX_COMMANDS 1000

typedef struct {
    char command[20];
    char name[50];
    uint32_t salary;
    int priority;
} Command;

typedef struct {
    Command cmd;
    hashRecord **head;
    rwlock_t *lock;
    FILE *logfile;
} ThreadArgs;

Command commands[MAX_COMMANDS];
int command_count = 0;
pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t priority_mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t priority_cond = PTHREAD_COND_INITIALIZER;
int current_priority = 1;

long long current_timestamp() {
    struct timeval te;
    gettimeofday(&te, NULL);
    long long microseconds = (te.tv_sec * 1000000) + te.tv_usec;
    return microseconds;
}

void log_message(FILE *logfile, int priority, const char *message) {
    pthread_mutex_lock(&log_mutex);
    fprintf(logfile, "%lld: THREAD %d %s\n", current_timestamp(), priority, message);
    fflush(logfile);
    pthread_mutex_unlock(&log_mutex);
}

void wait_for_turn(int priority, FILE *logfile) {
    pthread_mutex_lock(&priority_mutex);
    
    char msg[100];
    snprintf(msg, sizeof(msg), "WAITING FOR MY TURN");
    log_message(logfile, priority, msg);
    
    while (current_priority != priority) {
        pthread_cond_wait(&priority_cond, &priority_mutex);
    }
    
    snprintf(msg, sizeof(msg), "AWAKENED FOR WORK");
    log_message(logfile, priority, msg);
    
    pthread_mutex_unlock(&priority_mutex);
}

void signal_next_thread() {
    pthread_mutex_lock(&priority_mutex);
    current_priority++;
    pthread_cond_broadcast(&priority_cond);
    pthread_mutex_unlock(&priority_mutex);
}

void* execute_command(void* arg) {
    ThreadArgs *args = (ThreadArgs*)arg;
    Command cmd = args->cmd;
    hashRecord **head = args->head;
    rwlock_t *lock = args->lock;
    FILE *logfile = args->logfile;
    
    wait_for_turn(cmd.priority, logfile);
    
    char log_msg[200];
    
    if (strcmp(cmd.command, "insert") == 0) {
        snprintf(log_msg, sizeof(log_msg), "INSERT,%s,%u", cmd.name, cmd.salary);
        log_message(logfile, cmd.priority, log_msg);
        
        log_message(logfile, cmd.priority, "WRITE LOCK ACQUIRED");
        rwlock_acquire_writelock(lock);
        
        int result = hash_insert(head, cmd.name, cmd.salary);
        
        rwlock_release_writelock(lock);
        log_message(logfile, cmd.priority, "WRITE LOCK RELEASED");
        
        if (result == 0) {
            uint32_t hash = jenkins_one_at_a_time_hash(cmd.name);
            printf("Inserted %u,%s,%u\n", hash, cmd.name, cmd.salary);
        } else {
            uint32_t hash = jenkins_one_at_a_time_hash(cmd.name);
            printf("Insert failed. Entry %u is a duplicate.\n", hash);
        }
        
    } else if (strcmp(cmd.command, "delete") == 0) {
        snprintf(log_msg, sizeof(log_msg), "DELETE,%s", cmd.name);
        log_message(logfile, cmd.priority, log_msg);
        
        log_message(logfile, cmd.priority, "WRITE LOCK ACQUIRED");
        rwlock_acquire_writelock(lock);
        
        hashRecord *deleted = hash_delete(head, cmd.name);
        
        rwlock_release_writelock(lock);
        log_message(logfile, cmd.priority, "WRITE LOCK RELEASED");
        
        if (deleted != NULL) {
            printf("Deleted record for %u,%s,%u\n", deleted->hash, deleted->name, deleted->salary);
            free(deleted);
        } else {
            uint32_t hash = jenkins_one_at_a_time_hash(cmd.name);
            printf("Entry %u not deleted. Not in database.\n", hash);
        }
        
    } else if (strcmp(cmd.command, "update") == 0) {
        snprintf(log_msg, sizeof(log_msg), "UPDATE,%s,%u", cmd.name, cmd.salary);
        log_message(logfile, cmd.priority, log_msg);
        
        log_message(logfile, cmd.priority, "WRITE LOCK ACQUIRED");
        rwlock_acquire_writelock(lock);
        
        uint32_t old_salary;
        int result = hash_update(head, cmd.name, cmd.salary, &old_salary);
        
        rwlock_release_writelock(lock);
        log_message(logfile, cmd.priority, "WRITE LOCK RELEASED");
        
        if (result == 0) {
            uint32_t hash = jenkins_one_at_a_time_hash(cmd.name);
            printf("Updated record %u from %u,%s,%u to %u,%s,%u\n", 
                   hash, hash, cmd.name, old_salary, hash, cmd.name, cmd.salary);
        } else {
            uint32_t hash = jenkins_one_at_a_time_hash(cmd.name);
            printf("Update failed. Entry %u not found.\n", hash);
        }
        
    } else if (strcmp(cmd.command, "search") == 0) {
        snprintf(log_msg, sizeof(log_msg), "SEARCH,%s", cmd.name);
        log_message(logfile, cmd.priority, log_msg);
        
        log_message(logfile, cmd.priority, "READ LOCK ACQUIRED");
        rwlock_acquire_readlock(lock);
        
        hashRecord *result = hash_search(head, cmd.name);
        
        rwlock_release_readlock(lock);
        log_message(logfile, cmd.priority, "READ LOCK RELEASED");
        
        if (result != NULL) {
            printf("Found: %u,%s,%u\n", result->hash, result->name, result->salary);
        } else {
            printf("Not Found: %s not found.\n", cmd.name);
        }
        
    } else if (strcmp(cmd.command, "print") == 0) {
        snprintf(log_msg, sizeof(log_msg), "PRINT");
        log_message(logfile, cmd.priority, log_msg);
        
        log_message(logfile, cmd.priority, "READ LOCK ACQUIRED");
        rwlock_acquire_readlock(lock);
        
        hash_print(head);
        
        rwlock_release_readlock(lock);
        log_message(logfile, cmd.priority, "READ LOCK RELEASED");
    }
    
    signal_next_thread();
    free(args);
    return NULL;
}

int main() {
    FILE *file = fopen("commands.txt", "r");
    if (!file) {
        fprintf(stderr, "Error: Cannot open commands.txt\n");
        return 1;
    }
    
    FILE *logfile = fopen("hash.log", "w");
    if (!logfile) {
        fprintf(stderr, "Error: Cannot open hash.log\n");
        fclose(file);
        return 1;
    }
    
    char line[MAX_LINE];
    while (fgets(line, sizeof(line), file)) {
        line[strcspn(line, "\n")] = 0;
        
        char *token = strtok(line, ",");
        if (!token) continue;
        
        strcpy(commands[command_count].command, token);
        
        token = strtok(NULL, ",");
        if (!token) continue;
        strcpy(commands[command_count].name, token);
        
        if (strcmp(commands[command_count].command, "delete") == 0 ||
            strcmp(commands[command_count].command, "search") == 0) {
            token = strtok(NULL, ",");
            if (!token) continue;
            commands[command_count].priority = atoi(token);
        } else if (strcmp(commands[command_count].command, "print") == 0) {
            commands[command_count].priority = atoi(commands[command_count].name);
            commands[command_count].name[0] = '\0';
        } else {
            token = strtok(NULL, ",");
            if (!token) continue;
            commands[command_count].salary = atoi(token);
            
            token = strtok(NULL, ",");
            if (!token) continue;
            commands[command_count].priority = atoi(token);
        }
        
        command_count++;
    }
    fclose(file);
    
    hashRecord *head = NULL;
    rwlock_t lock;
    rwlock_init(&lock);
    
    pthread_t threads[MAX_COMMANDS];
    
    for (int i = 0; i < command_count; i++) {
        ThreadArgs *args = malloc(sizeof(ThreadArgs));
        args->cmd = commands[i];
        args->head = &head;
        args->lock = &lock;
        args->logfile = logfile;
        
        pthread_create(&threads[i], NULL, execute_command, args);
    }
    
    for (int i = 0; i < command_count; i++) {
        pthread_join(threads[i], NULL);
    }
    
    printf("\n");
    hash_print(&head);
    
    hash_destroy(&head);
    fclose(logfile);
    
    return 0;
}