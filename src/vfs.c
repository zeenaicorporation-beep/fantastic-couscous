/* ============================================================================
 * Kerkil OS - Virtual File System (vfs.c)
 * ============================================================================
 */

#include "kernel.h"

#define MAX_FILES 32
#define MAX_PATH_LEN 256

typedef struct {
    char path[MAX_PATH_LEN];
    u32 size;
    u32 pos;
    bool in_use;
} vfs_file_t;

static vfs_file_t g_files[MAX_FILES];

void vfs_init(void) {
    for (u32 i = 0; i < MAX_FILES; i++) {
        g_files[i].in_use = false;
    }
    serial_puts("[VFS] Inicializado\n");
}

s32 vfs_open(const char* path) {
    for (u32 i = 0; i < MAX_FILES; i++) {
        if (!g_files[i].in_use) {
            strcpy(g_files[i].path, path);
            g_files[i].pos = 0;
            g_files[i].size = 0; /* Implementação futura com initramfs */
            g_files[i].in_use = true;
            return i;
        }
    }
    return -1;
}

s32 vfs_read(s32 fd, void* buf, u32 len) {
    if (fd < 0 || fd >= MAX_FILES || !g_files[fd].in_use) {
        return -1;
    }
    /* Implementação futura */
    (void)buf;
    (void)len;
    return 0;
}

void vfs_close(s32 fd) {
    if (fd >= 0 && fd < MAX_FILES) {
        g_files[fd].in_use = false;
    }
}
