#ifndef OXPID_LOG_H
#define OXPID_LOG_H

#include <oxpid/types.h>

void   klog_init(void);
void   klog_putc(char c);
void   klog_write(const char *s);
size_t klog_read(char *out, size_t max_len);
void   klog_dump(void);

#endif /* OXPID_LOG_H */
