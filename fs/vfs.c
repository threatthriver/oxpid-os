#include <oxpid/vfs.h>
#include <oxpid/console.h>
#include <oxpid/string.h>

static struct vfs_node g_nodes[VFS_MAX_NODES];

static void str_copy(char *dst, const char *src, size_t max_len) {
    size_t i = 0;
    while (i + 1 < max_len && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static struct vfs_node *find_node(const char *path) {
    for (size_t i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].used && strcmp(g_nodes[i].path, path) == 0) {
            return &g_nodes[i];
        }
    }
    return NULL;
}

static struct vfs_node *alloc_node(const char *path, enum vfs_type type) {
    const char *slash = path;
    const char *name = path;
    while (*slash) {
        if (*slash == '/') {
            name = slash + 1;
        }
        slash++;
    }
    if (name[0] == '\0' && strcmp(path, "/") == 0) {
        name = "/";
    }

    for (size_t i = 0; i < VFS_MAX_NODES; i++) {
        if (!g_nodes[i].used) {
            memset(&g_nodes[i], 0, sizeof(g_nodes[i]));
            g_nodes[i].used = true;
            g_nodes[i].type = type;
            str_copy(g_nodes[i].path, path, sizeof(g_nodes[i].path));
            str_copy(g_nodes[i].name, name, sizeof(g_nodes[i].name));
            return &g_nodes[i];
        }
    }
    return NULL;
}

static bool parent_matches(const char *node_path, const char *dir_path) {
    size_t dlen = strlen(dir_path);
    if (strcmp(node_path, dir_path) == 0) {
        return false;
    }
    if (strcmp(dir_path, "/") == 0) {
        if (node_path[0] != '/') {
            return false;
        }
        /* Direct child has no second '/' */
        for (size_t i = 1; node_path[i] != '\0'; i++) {
            if (node_path[i] == '/') {
                return false;
            }
        }
        return true;
    }
    if (strncmp(node_path, dir_path, dlen) != 0 || node_path[dlen] != '/') {
        return false;
    }
    for (size_t i = dlen + 1; node_path[i] != '\0'; i++) {
        if (node_path[i] == '/') {
            return false;
        }
    }
    return true;
}

void vfs_init(void) {
    memset(g_nodes, 0, sizeof(g_nodes));
    alloc_node("/", VFS_DIR);
}

bool vfs_mkdir(const char *path) {
    if (find_node(path) != NULL) {
        return true;
    }
    return alloc_node(path, VFS_DIR) != NULL;
}

bool vfs_create(const char *path, const char *initial_data) {
    struct vfs_node *n = find_node(path);
    if (n != NULL) {
        return n->type == VFS_FILE;
    }
    n = alloc_node(path, VFS_FILE);
    if (n == NULL) {
        return false;
    }
    if (initial_data != NULL) {
        str_copy(n->data, initial_data, sizeof(n->data));
        n->size = strlen(n->data);
    }
    return true;
}

bool vfs_register_proc(const char *path, vfs_read_fn reader) {
    struct vfs_node *n = find_node(path);
    if (n == NULL) {
        n = alloc_node(path, VFS_FILE);
    }
    if (n == NULL) {
        return false;
    }
    n->dyn_read = reader;
    return true;
}

bool vfs_write(const char *path, const char *data) {
    struct vfs_node *n = find_node(path);
    if (n == NULL) {
        return vfs_create(path, data);
    }
    if (n->type != VFS_FILE || n->dyn_read != NULL) {
        return false;
    }
    str_copy(n->data, data, sizeof(n->data));
    n->size = strlen(n->data);
    return true;
}

bool vfs_append(const char *path, const char *data) {
    struct vfs_node *n = find_node(path);
    if (n == NULL) {
        return vfs_create(path, data);
    }
    if (n->type != VFS_FILE || n->dyn_read != NULL) {
        return false;
    }
    size_t cur = strlen(n->data);
    size_t i = 0;
    while (data[i] != '\0' && cur + 1 < sizeof(n->data)) {
        n->data[cur++] = data[i++];
    }
    n->data[cur] = '\0';
    n->size = cur;
    return true;
}

bool vfs_is_dir(const char *path) {
    struct vfs_node *n = find_node(path);
    return (n != NULL && n->type == VFS_DIR);
}

int vfs_read(const char *path, char *out_buf, size_t max_len) {
    struct vfs_node *n = find_node(path);
    if (n == NULL || n->type != VFS_FILE) {
        return -1;
    }
    if (n->dyn_read != NULL) {
        return n->dyn_read(out_buf, max_len);
    }
    str_copy(out_buf, n->data, max_len);
    return (int)strlen(out_buf);
}

bool vfs_remove(const char *path) {
    struct vfs_node *n = find_node(path);
    if (n == NULL || strcmp(path, "/") == 0) {
        return false;
    }
    if (n->dyn_read != NULL) {
        return false;
    }
    n->used = false;
    return true;
}

void vfs_list(const char *dir_path) {
    struct vfs_node *dir = find_node(dir_path);
    bool any = false;
    if (dir == NULL || dir->type != VFS_DIR) {
        kprintf("ls: cannot access '%s': No such directory\n", dir_path);
        return;
    }
    for (size_t i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].used && parent_matches(g_nodes[i].path, dir_path)) {
            if (g_nodes[i].type == VFS_DIR) {
                vga_set_color(VGA_LIGHT_BLUE, VGA_BLACK);
                kprintf("%s/  ", g_nodes[i].name);
                vga_set_color(VGA_LIGHT_GREY, VGA_BLACK);
            } else {
                kprintf("%s  ", g_nodes[i].name);
            }
            any = true;
        }
    }
    if (any) {
        kprintf("\n");
    }
}

int vfs_list_to_buf(const char *dir_path, char *out, size_t max_len) {
    struct vfs_node *dir = find_node(dir_path);
    size_t pos = 0;
    if (max_len == 0) {
        return 0;
    }
    out[0] = '\0';
    if (dir == NULL || dir->type != VFS_DIR) {
        return -1;
    }
    for (size_t i = 0; i < VFS_MAX_NODES; i++) {
        if (g_nodes[i].used && parent_matches(g_nodes[i].path, dir_path)) {
            const char *s = g_nodes[i].name;
            while (*s && pos + 3 < max_len) {
                out[pos++] = *s++;
            }
            if (g_nodes[i].type == VFS_DIR && pos + 2 < max_len) {
                out[pos++] = '/';
            }
            if (pos + 2 < max_len) {
                out[pos++] = '\n';
            }
        }
    }
    out[pos] = '\0';
    return (int)pos;
}

/* Persist all non-dynamic (regular file & directory) VFS nodes */
struct vfs_disk_entry {
    char          name[VFS_NAME_MAX];
    char          path[64];
    uint32_t      type;
    uint32_t      size;
    char          data[VFS_DATA_MAX];
};

struct vfs_disk_header {
    uint32_t count;
};

uint32_t vfs_export_snapshot(uint8_t *buf, uint32_t max_len) {
    struct vfs_disk_header hdr;
    uint32_t pos = (uint32_t)sizeof(hdr);
    hdr.count = 0;

    for (size_t i = 0; i < VFS_MAX_NODES; i++) {
        if (!g_nodes[i].used || g_nodes[i].dyn_read != NULL) {
            continue;
        }
        if (pos + sizeof(struct vfs_disk_entry) > max_len) {
            break;
        }
        struct vfs_disk_entry e;
        memset(&e, 0, sizeof(e));
        str_copy(e.name, g_nodes[i].name, sizeof(e.name));
        str_copy(e.path, g_nodes[i].path, sizeof(e.path));
        e.type = (uint32_t)g_nodes[i].type;
        e.size = (uint32_t)g_nodes[i].size;
        str_copy(e.data, g_nodes[i].data, sizeof(e.data));
        memcpy(buf + pos, &e, sizeof(e));
        pos += (uint32_t)sizeof(e);
        hdr.count++;
    }
    memcpy(buf, &hdr, sizeof(hdr));
    return pos;
}

bool vfs_import_snapshot(const uint8_t *buf, uint32_t len) {
    if (len < sizeof(struct vfs_disk_header)) {
        return false;
    }
    struct vfs_disk_header hdr;
    memcpy(&hdr, buf, sizeof(hdr));
    if (hdr.count > VFS_MAX_NODES) {
        return false;
    }
    uint32_t expected = (uint32_t)sizeof(hdr) + hdr.count * (uint32_t)sizeof(struct vfs_disk_entry);
    if (len < expected) {
        return false;
    }
    uint32_t pos = (uint32_t)sizeof(hdr);
    for (uint32_t i = 0; i < hdr.count; i++) {
        struct vfs_disk_entry e;
        memcpy(&e, buf + pos, sizeof(e));
        pos += (uint32_t)sizeof(e);
        if (e.type == (uint32_t)VFS_DIR) {
            vfs_mkdir(e.path);
        } else if (e.type == (uint32_t)VFS_FILE) {
            vfs_write(e.path, e.data);
        }
    }
    return true;
}
