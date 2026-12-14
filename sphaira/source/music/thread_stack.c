// A larger default stack for pthreads (FFmpeg's decoder threads), as KaiVideo does.
// Linked with -Wl,--wrap=__syscall_thread_create.
#include <stddef.h>

struct __pthread_t;

int __real___syscall_thread_create(struct __pthread_t **thread, void *(*func)(void *), void *arg, void *stack_addr, size_t stack_size);

int __wrap___syscall_thread_create(struct __pthread_t **thread, void *(*func)(void *), void *arg, void *stack_addr, size_t stack_size)
{
    if (!stack_addr && !stack_size)
        stack_size = 512 * 1024;
    return __real___syscall_thread_create(thread, func, arg, stack_addr, stack_size);
}
