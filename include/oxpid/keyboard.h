#ifndef OXPID_KEYBOARD_H
#define OXPID_KEYBOARD_H

#include <oxpid/types.h>

void keyboard_init(void);
char keyboard_getchar(void);
bool keyboard_try_getchar(char *out);

#endif /* OXPID_KEYBOARD_H */
