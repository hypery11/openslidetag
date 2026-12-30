/* Only the inactive index page and free frame may be erased or written. */
#ifndef OST_FLASH_ONLY
#define _POSIX_C_SOURCE 200809L
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
#include "gallery.h"

#include <errno.h>
#include <stdbool.h>
#include <string.h>

#define EMPTY GALLERY_NONE

struct slot {
    uint8_t block;
    uint8_t crc[4];
};

/* Byte fields only. The checksum covers everything before crc, including
 * the format version, generation, current selection and frame checksums. */
struct directory {
    uint8_t magic[4];
    uint8_t generation;
    uint8_t current;
    struct slot slots[OST_MAX_IMAGES];
    uint8_t crc[4];
};

_Static_assert(sizeof(struct directory) == 10 + 5 * OST_MAX_IMAGES, "index padding");
_Static_assert(sizeof(struct directory) <= OST_FLASH_PAGE_BYTES, "index must fit in one page");
_Static_assert(OST_FRAME_BYTES % OST_FLASH_WORD_BYTES == 0, "frame must end on a word");

static struct ost_flash_port storage;
static struct directory live;
static struct {
    uint8_t index, block;
    uint32_t expected;
    size_t written;
    uint8_t tail[OST_FLASH_WORD_BYTES];
} pending = {.index = EMPTY};

static uint32_t crc32_update(uint32_t crc, const uint8_t *p, size_t len)
{
    crc = ~crc;
    while (len--) {
        crc ^= *p++;
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xedb88320u : 0u);
    }
    return ~crc;
}

static void put_crc(uint8_t p[4], uint32_t crc)
{
    for (unsigned i = 0; i < 4; ++i)
        p[i] = (uint8_t)(crc >> (8u * i));
}

static uint32_t get_crc(const uint8_t p[4])
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint32_t index_crc(const struct directory *dir)
{
    return crc32_update(0, (const uint8_t *)dir, offsetof(struct directory, crc));
}

static size_t frame_offset(uint8_t block)
{
    return 2u * OST_FLASH_PAGE_BYTES + block * GALLERY_STRIDE;
}

static int read_at(size_t offset, void *data, size_t len)
{
    return storage.read(storage.ctx, offset, data, len);
}

static int write_at(size_t offset, const void *data, size_t len)
{
    return storage.write(storage.ctx, offset, data, len);
}

static int erase_at(size_t offset, size_t len)
{
    return storage.erase ? storage.erase(storage.ctx, offset, len) : 0;
}

static int sync_storage(void)
{
    return storage.sync ? storage.sync(storage.ctx) : 0;
}

static bool valid_index(const struct directory *dir, unsigned page)
{
    if (memcmp(dir->magic, "OSG1", 4) || (dir->generation & 1u) != page ||
        get_crc(dir->crc) != index_crc(dir))
        return false;

    bool used[OST_MAX_IMAGES + 1] = {false};
    bool any = false;
    for (unsigned i = 0; i < OST_MAX_IMAGES; ++i) {
        uint8_t block = dir->slots[i].block;
        if (block == EMPTY) continue;
        if (block > OST_MAX_IMAGES || used[block]) return false;
        used[block] = true;
        any = true;
    }
    if (!any) return dir->current == EMPTY;
    return dir->current < OST_MAX_IMAGES && dir->slots[dir->current].block != EMPTY;
}

static int initialize_if_erased(void);

static int restore(bool allow_init)
{
    struct directory pages[2];
    bool valid[2];
    for (unsigned i = 0; i < 2; ++i) {
        int rc = read_at(i * OST_FLASH_PAGE_BYTES, &pages[i], sizeof pages[i]);
        if (rc) return rc;
        valid[i] = valid_index(&pages[i], i);
    }
    /* Only consider initialization after both reads succeeded. A backend
     * can itself return -EBADMSG, e.g. for an uncorrectable read error. */
    if (!valid[0] && !valid[1])
        return allow_init ? initialize_if_erased() : -EBADMSG;

    /* Successful commits alternate pages, so valid generations are adjacent
     * even at the 255 -> 0 wrap. */
    unsigned newest = valid[1] ? 1u : 0u;
    if (valid[0] && valid[1]) {
        if ((uint8_t)(pages[1].generation + 1u) == pages[0].generation)
            newest = 0;
        else if ((uint8_t)(pages[0].generation + 1u) != pages[1].generation)
            return -EBADMSG;
    }
    live = pages[newest];
    return 0;
}

static int commit(struct directory *next)
{
    next->generation = (uint8_t)(live.generation + 1u);
    put_crc(next->crc, index_crc(next));
    size_t offset = (next->generation & 1u) * OST_FLASH_PAGE_BYTES;
    /* Pad the final word with erased bytes. The OSG1 CRC and layout still
     * cover only the original directory, including its 4-byte checksum. */
    uint32_t words[(sizeof *next + sizeof(uint32_t) - 1u) / sizeof(uint32_t)];
    memset(words, 0xff, sizeof words);
    memcpy(words, next, sizeof *next);
    int rc = erase_at(offset, OST_FLASH_PAGE_BYTES);
    if (!rc) rc = write_at(offset, words, sizeof words);
    if (!rc) rc = sync_storage();
    if (rc) {
        /* The new page might already be durable. Reopen before reusing a block. */
        gallery_close();
        return rc;
    }
    live = *next;
    return 0;
}

static int initialize(void)
{
    struct directory blank = {.magic = {'O', 'S', 'G', '1'}, .current = EMPTY};
    for (unsigned i = 0; i < OST_MAX_IMAGES; ++i)
        blank.slots[i].block = EMPTY;
    live.generation = 0;
    return commit(&blank);
}

static int initialize_if_erased(void)
{
    uint8_t buf[512];
    for (size_t pos = 0; pos < GALLERY_FLASH_BYTES; pos += sizeof buf) {
        int rc = read_at(pos, buf, sizeof buf);
        if (rc) return rc;
        for (size_t i = 0; i < sizeof buf; ++i)
            if (buf[i] != UINT8_MAX) return -EBADMSG;
    }
    return initialize();
}

int gallery_open_flash(const struct ost_flash_port *port)
{
    if (storage.read) return -EBUSY;
    if (!port || !port->read || !port->write || !port->erase) return -EINVAL;
    if (port->size < GALLERY_FLASH_BYTES) return -ENOSPC;
    storage = *port;
    int rc = restore(true);
    if (rc) gallery_close();
    return rc;
}

#ifndef OST_FLASH_ONLY
/* The host backend retains file locking and durability barriers. Regular
 * files allow an overwrite without a separate erase operation. */
static int file_read(void *ctx, size_t offset, void *data, size_t len)
{
    ssize_t n = pread(*(int *)ctx, data, len, (off_t)offset);
    if (n < 0) return -errno;
    return (size_t)n == len ? 0 : -EIO;
}

static int file_write(void *ctx, size_t offset, const void *data, size_t len)
{
    ssize_t n = pwrite(*(int *)ctx, data, len, (off_t)offset);
    if (n < 0) return -errno;
    return (size_t)n == len ? 0 : -EIO;
}

static int file_sync(void *ctx)
{
    return fsync(*(int *)ctx) < 0 ? -errno : 0;
}

static void file_close(void *ctx)
{
    close(*(int *)ctx);
}

int gallery_open(const char *path)
{
    if (!path || !*path) return -EINVAL;
    if (storage.read) return -EBUSY;
    static int flash;
    flash = open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0600);
    if (flash < 0) return -errno;
    storage = (struct ost_flash_port){
        .ctx = &flash, .size = GALLERY_FLASH_BYTES, .read = file_read,
        .write = file_write, .sync = file_sync, .close = file_close,
    };

    struct stat st;
    struct flock lock = {.l_type = F_WRLCK, .l_whence = SEEK_SET};
    int rc;
    if (fcntl(flash, F_SETLK, &lock) < 0 || fstat(flash, &st) < 0) {
        rc = -errno;
    } else if (!S_ISREG(st.st_mode)) {
        rc = -EINVAL;
    } else if (st.st_size == 0) {
        rc = ftruncate(flash, GALLERY_FLASH_BYTES) < 0 ? -errno : initialize();
    } else {
        rc = st.st_size == GALLERY_FLASH_BYTES ? restore(false) : -EBADMSG;
    }
    if (rc) gallery_close();
    return rc;
}
#else
int gallery_open(const char *path)
{
    (void)path;
    return -ENOTSUP;
}
#endif

void gallery_close(void)
{
    gallery_abort();
    if (storage.close) storage.close(storage.ctx);
    storage = (struct ost_flash_port){0};
}

static uint8_t free_block(void)
{
    bool used[OST_MAX_IMAGES + 1] = {false};
    for (unsigned i = 0; i < OST_MAX_IMAGES; ++i) {
        uint8_t block = live.slots[i].block;
        if (block != EMPTY) used[block] = true;
    }
    uint8_t block = 0;
    while (used[block]) ++block; /* 12 references, 13 blocks */
    return block;
}

/* Read the staged bytes back from storage, not from the sender's buffer. */
static int verify_frame(uint8_t block, uint32_t expected)
{
    uint8_t buf[512];
    uint32_t crc = 0;
    for (size_t pos = 0; pos < OST_FRAME_BYTES; pos += sizeof buf) {
        size_t len = OST_FRAME_BYTES - pos;
        if (len > sizeof buf) len = sizeof buf;
        int rc = read_at(frame_offset(block) + pos, buf, len);
        if (rc) return rc;
        crc = crc32_update(crc, buf, len);
    }
    return crc == expected ? 0 : -EBADMSG;
}

int gallery_stage_begin(uint8_t index, uint32_t crc32)
{
    if (!storage.read || index >= OST_MAX_IMAGES) return -EINVAL;
    if (pending.index != EMPTY) return -EBUSY;
    pending.block = free_block();
    int rc = erase_at(frame_offset(pending.block), GALLERY_STRIDE);
    if (rc) return rc;
    pending.index = index;
    pending.expected = crc32;
    pending.written = 0;
    return 0;
}

void gallery_abort(void)
{
    pending.index = EMPTY;
}

/* Hold an incomplete word between chunks, so no flash word needs to be
 * programmed twice. A complete frame has no remaining partial word. */
static int append(const uint8_t *data, size_t len)
{
    size_t off = frame_offset(pending.block) + pending.written;
    size_t tail = pending.written % OST_FLASH_WORD_BYTES;
    if (tail) {
        size_t need = OST_FLASH_WORD_BYTES - tail;
        if (len < need) {
            memcpy(pending.tail + tail, data, len);
            return 0;
        }
        memcpy(pending.tail + tail, data, need);
        int rc = write_at(off - tail, pending.tail, sizeof pending.tail);
        if (rc) return rc;
        data += need;
        len -= need;
        off += need;
    }
    size_t complete = len - len % OST_FLASH_WORD_BYTES;
    if (complete) {
        int rc = write_at(off, data, complete);
        if (rc) return rc;
    }
    if (complete < len) memcpy(pending.tail, data + complete, len - complete);
    return 0;
}

int gallery_stage_write(const uint8_t *data, size_t len)
{
    if (pending.index == EMPTY) return -EINVAL;
    if (!data || !len || len > OST_FRAME_BYTES - pending.written) {
        gallery_abort();
        return -EINVAL;
    }
    int rc = append(data, len);
    if (rc) gallery_abort();
    else pending.written += len;
    return rc;
}

static int promote(bool select)
{
    uint8_t index = pending.index;
    if (index == EMPTY) return -EINVAL;
    pending.index = EMPTY;
    if (pending.written != OST_FRAME_BYTES) return -ENODATA;
    int rc = sync_storage();
    if (rc) return rc;
    rc = verify_frame(pending.block, pending.expected);
    if (rc) return rc;
    struct directory next = live;
    next.slots[index].block = pending.block;
    put_crc(next.slots[index].crc, pending.expected);
    if (select || next.current == EMPTY) next.current = index;
    return commit(&next);
}

int gallery_promote(void)
{
    return promote(true);
}

static int save_frame(uint8_t index, const uint8_t *frame, uint32_t crc32, bool select)
{
    int rc = gallery_stage_begin(index, crc32);
    if (rc) return rc;
    rc = gallery_stage_write(frame, OST_FRAME_BYTES);
    return rc ? rc : promote(select);
}

int gallery_save(uint8_t index, const uint8_t *frame, uint32_t crc32)
{
    return save_frame(index, frame, crc32, true);
}

int gallery_store_frame(uint8_t index, const uint8_t *frame, bool select)
{
    if (!frame) return -EINVAL;
    return save_frame(index, frame, crc32_update(0, frame, OST_FRAME_BYTES), select);
}

int gallery_load(uint8_t index, uint8_t *out)
{
    if (!storage.read || index >= OST_MAX_IMAGES || !out) return -EINVAL;
    const struct slot *slot = &live.slots[index];
    if (slot->block == EMPTY) return -ENOENT;
    int rc = read_at(frame_offset(slot->block), out, OST_FRAME_BYTES);
    if (rc) return rc;
    return crc32_update(0, out, OST_FRAME_BYTES) == get_crc(slot->crc) ? 0 : -EBADMSG;
}

uint8_t gallery_count(void)
{
    if (!storage.read) return 0;
    uint8_t count = 0;
    for (unsigned i = 0; i < OST_MAX_IMAGES; ++i)
        if (live.slots[i].block != EMPTY) ++count;
    return count;
}

uint8_t gallery_current(void)
{
    return storage.read ? live.current : GALLERY_NONE;
}

static uint8_t next_occupied(const struct directory *dir)
{
    for (unsigned step = 1; step <= OST_MAX_IMAGES; ++step) {
        uint8_t i = (uint8_t)((dir->current + step) % OST_MAX_IMAGES);
        if (dir->slots[i].block != EMPTY) return i;
    }
    return GALLERY_NONE;
}

int gallery_delete(uint8_t index)
{
    if (!storage.read || index >= OST_MAX_IMAGES) return -EINVAL;
    if (pending.index != EMPTY) return -EBUSY;
    if (live.slots[index].block == EMPTY) return -ENOENT;
    struct directory next = live;
    next.slots[index] = (struct slot){.block = EMPTY};
    if (next.current == index) next.current = next_occupied(&next);
    return commit(&next);
}

int gallery_show_next(void)
{
    if (!storage.read) return -EINVAL;
    if (pending.index != EMPTY) return -EBUSY;
    if (live.current == EMPTY) return -ENOENT;
    struct directory next = live;
    next.current = next_occupied(&live);
    return next.current == live.current ? 0 : commit(&next);
}
