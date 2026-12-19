#ifndef OXPID_VFS_H
#define OXPID_VFS_H

#include <oxpid/types.h>

#define VFS_NAME_MAX  32
#define VFS_DATA_MAX  256
#define VFS_MAX_NODES 48

enum vfs_type {
    VFS_FILE = 1,
    VFS_DIR  = 2
};

typedef int (*vfs_read_fn)(char *buf, size_t max_len);

struct vfs_node {
    char          name[VFS_NAME_MAX];
    char          path[64];
    enum vfs_type type;
    size_t        size;
    char          data[VFS_DATA_MAX];
    vfs_read_fn   dyn_read; /* Optional dynamic generator (e.g. /proc/uptime) */
    bool          used;
};

void vfs_init(void);
bool vfs_mkdir(const char *path);
bool vfs_create(const char *path, const char *initial_data);
bool vfs_register_proc(const char *path, vfs_read_fn reader);
bool vfs_write(const char *path, const char *data);
bool vfs_append(const char *path, const char *data);
bool vfs_is_dir(const char *path);
int  vfs_read(const char *path, char *out_buf, size_t max_len);
bool vfs_remove(const char *path);
void vfs_list(const char *dir_path);
int  vfs_list_to_buf(const char *dir_path, char *out, size_t max_len);

/* Generic persistence hooks for OXPIDFS */
uint32_t vfs_export_snapshot(uint8_t *buf, uint32_t max_len);
bool     vfs_import_snapshot(const uint8_t *buf, uint32_t len);

#endif /* OXPID_VFS_H */
