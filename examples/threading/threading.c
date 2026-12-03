  #include "threading.h"
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

// Optional: use these functions to add debug or error prints to your application
#define DEBUG_LOG(msg,...)
//#define DEBUG_LOG(msg,...) printf("threading: " msg "\n" , ##__VA_ARGS__)
#define ERROR_LOG(msg,...) printf("threading ERROR: " msg "\n" , ##__VA_ARGS__)

void* threadfunc(void* thread_param)
{

    struct thread_data* thread_func_args = (struct thread_data *) thread_param;

    // wait before obtaining the mutex
    usleep(thread_func_args->wait_to_obtain_ms * 1000);

    // acquire mutex
    if (pthread_mutex_lock(thread_func_args->mutex) != 0)
    {
        ERROR_LOG("failed to lock mutex");
        return thread_param;
    }

    // hold the mutex
    usleep(thread_func_args->wait_to_release_ms * 1000);

    // release the mutex
    if (pthread_mutex_unlock(thread_func_args->mutex) != 0)
    {
        ERROR_LOG("failed to unlock mutex");
        return thread_param;
    }

    thread_func_args->thread_complete_success = true;
    return thread_param;
}


bool start_thread_obtaining_mutex(pthread_t *thread, pthread_mutex_t *mutex,int wait_to_obtain_ms, int wait_to_release_ms)
{
    // the joiner thread frees this, so it has to be heap allocated
    struct thread_data *thread_args = malloc(sizeof(struct thread_data));
    if (thread_args == NULL)
    {
        ERROR_LOG("no memory for thread_data");
        return false;
    }

    // set thread args
    thread_args->mutex = mutex;
    thread_args->wait_to_obtain_ms = wait_to_obtain_ms;
    thread_args->wait_to_release_ms = wait_to_release_ms;
    thread_args->thread_complete_success = false;

    // start the thread only, do not block waiting for it here
    if (pthread_create(thread, NULL, threadfunc, thread_args) != 0)
    {
        ERROR_LOG("failed to create thread");
        free(thread_args);
        return false;
    }

    return true;
}

