#ifndef OXPID_SYSCALL_H
#define OXPID_SYSCALL_H

#include <oxpid/types.h>
#include <oxpid/arch.h>

/* Classic Linux i386 syscall numbers */
#define SYS_exit    1
#define SYS_read    3
#define SYS_write   4
#define SYS_open    5
#define SYS_close   6
#define SYS_getpid  20
#define SYS_uptime  99
#define SYS_uname   122
#define SYS_yield   158

#define MAX_OPEN_FILES 16

/* open() flags (Linux i386 subset) */
#define O_RDONLY   0x0000
#define O_WRONLY   0x0001
#define O_CREAT    0x0040

void     syscall_init(void);
void     syscall_dispatch(struct int_frame *frame);

/* Inline user/kernel syscall helper invoking int $0x80 */
int32_t  sys_call(uint32_t num, uint32_t a1, uint32_t a2, uint32_t a3);

#endif /* OXPID_SYSCALL_H */
