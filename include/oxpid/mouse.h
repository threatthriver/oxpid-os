#ifndef OXPID_MOUSE_H
#define OXPID_MOUSE_H

#include <oxpid/types.h>

struct mouse_state {
    int32_t x;
    int32_t y;
    bool    left;
    bool    right;
    bool    middle;
};

void mouse_init(int32_t max_w, int32_t max_h);
void mouse_get_state(struct mouse_state *out);

#endif /* OXPID_MOUSE_H */
