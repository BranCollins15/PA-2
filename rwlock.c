#include "rwlock.h"

void rwlock_init(rwlock_t *rw) {
    pthread_mutex_init(&rw->lock, NULL);
    pthread_cond_init(&rw->read_cond, NULL);
    pthread_cond_init(&rw->write_cond, NULL);
    rw->readers = 0;
    rw->writers = 0;
    rw->write_waiters = 0;
}

void rwlock_acquire_readlock(rwlock_t *rw) {
    pthread_mutex_lock(&rw->lock);
    
    while (rw->writers > 0 || rw->write_waiters > 0) {
        pthread_cond_wait(&rw->read_cond, &rw->lock);
    }
    
    rw->readers++;
    pthread_mutex_unlock(&rw->lock);
}

void rwlock_release_readlock(rwlock_t *rw) {
    pthread_mutex_lock(&rw->lock);
    rw->readers--;
    
    if (rw->readers == 0) {
        pthread_cond_signal(&rw->write_cond);
    }
    
    pthread_mutex_unlock(&rw->lock);
}

void rwlock_acquire_writelock(rwlock_t *rw) {
    pthread_mutex_lock(&rw->lock);
    rw->write_waiters++;
    
    while (rw->readers > 0 || rw->writers > 0) {
        pthread_cond_wait(&rw->write_cond, &rw->lock);
    }
    
    rw->write_waiters--;
    rw->writers++;
    pthread_mutex_unlock(&rw->lock);
}

void rwlock_release_writelock(rwlock_t *rw) {
    pthread_mutex_lock(&rw->lock);
    rw->writers--;
    
    pthread_cond_broadcast(&rw->read_cond);
    pthread_cond_signal(&rw->write_cond);
    
    pthread_mutex_unlock(&rw->lock);
}