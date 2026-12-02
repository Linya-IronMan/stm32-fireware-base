/* Newlib hooks for the GCC build. UART output reuses the existing fputc. */
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/stat.h>

extern char __HeapBase;
extern char __HeapLimit;

void *_sbrk(ptrdiff_t increment)
{
    static char *cursor = &__HeapBase;
    if ((increment >= 0 && (uintptr_t)increment > (uintptr_t)&__HeapLimit - (uintptr_t)cursor) ||
        (increment < 0 && increment < -(ptrdiff_t)((uintptr_t)cursor - (uintptr_t)&__HeapBase)))
    {
        errno = ENOMEM;
        return (void *)-1;
    }
    char *previous = cursor;
    cursor += increment;
    return previous;
}

int _write(int fd, const char *buffer, int length)
{
    if (fd != 1 && fd != 2)
    {
        errno = EBADF;
        return -1;
    }
    for (int i = 0; i < length; ++i)
        fputc((unsigned char)buffer[i], stdout);
    return length;
}

int _read(int fd, char *buffer, int length)
{
    (void)buffer;
    (void)length;
    errno = fd == 0 ? ENOSYS : EBADF;
    return -1;
}

int _close(int fd)
{
    (void)fd;
    errno = EBADF;
    return -1;
}

int _fstat(int fd, struct stat *status)
{
    if (fd < 0 || fd > 2)
    {
        errno = EBADF;
        return -1;
    }
    *status = (struct stat){0};
    status->st_mode = S_IFCHR;
    return 0;
}

int _isatty(int fd)
{
    if (fd >= 0 && fd <= 2)
        return 1;
    errno = EBADF;
    return 0;
}

int _lseek(int fd, int offset, int whence)
{
    (void)fd;
    (void)offset;
    (void)whence;
    errno = ESPIPE;
    return -1;
}

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int signal)
{
    (void)pid;
    (void)signal;
    errno = EINVAL;
    return -1;
}

__attribute__((noreturn)) void _exit(int status)
{
    (void)status;
    for (;;)
        __asm volatile ("wfi");
}
