#define _POSIX_C_SOURCE 200809L
#include "gallery.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#define CHECK(expr) do {                                                    \
    if (!(expr)) {                                                         \
        fprintf(stderr, "%s:%d: failed: %s\n", __FILE__, __LINE__, #expr);  \
        exit(EXIT_FAILURE);                                                \
    }                                                                      \
} while (0)

#define TEST_PATH "gallery-test-XXXXXX"
enum { PAGE_BYTES = 4096, INDEX_BYTES = 2 * PAGE_BYTES }; /* host OSG1 format */
static char path[] = TEST_PATH;
static int has_file;
static uint8_t white[OST_FRAME_BYTES], colors[OST_FRAME_BYTES], output[OST_FRAME_BYTES];
/* Python zlib.crc32 on 28,800 white bytes and 9,600 repetitions of 01 23 56. */
#define WHITE_CRC UINT32_C(0x775b27d9)
#define COLORS_CRC UINT32_C(0x7bfd5c2c)

static void cleanup(void)
{
    gallery_close();
    if (has_file) remove(path);
}

static void reopen(void)
{
    gallery_close();
    CHECK(gallery_open(path) == 0);
}

static void test_promotion_survives_restart(void)
{
    CHECK(gallery_save(11, white, WHITE_CRC) == 0);
    reopen();
    CHECK(gallery_load(11, output) == 0);
    CHECK(memcmp(white, output, sizeof white) == 0);
}

static void test_bad_crc_keeps_old_frame(void)
{
    CHECK(gallery_save(3, white, WHITE_CRC) == 0);
    CHECK(gallery_save(3, colors, COLORS_CRC ^ 1u) == -EBADMSG);
    CHECK(gallery_stage_begin(8, WHITE_CRC) == 0);
    CHECK(gallery_stage_write(colors, sizeof colors) == 0);
    CHECK(gallery_promote() == -EBADMSG);
    reopen();
    CHECK(gallery_count() == 1 && gallery_current() == 3);
    CHECK(gallery_load(8, output) == -ENOENT);
    CHECK(gallery_load(3, output) == 0);
    CHECK(memcmp(output, white, sizeof output) == 0);
}

static void test_interrupted_write(size_t bytes)
{
    CHECK(gallery_save(4, white, WHITE_CRC) == 0);
    gallery_close();
    pid_t child = fork();
    CHECK(child >= 0);
    if (child == 0) {
        if (gallery_open(path) || gallery_stage_begin(4, COLORS_CRC) ||
            gallery_stage_write(colors, bytes))
            _exit(1);
        _exit(0); /* No promotion, abort, close, or atexit cleanup. */
    }
    int status;
    CHECK(waitpid(child, &status, 0) == child);
    CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    CHECK(gallery_open(path) == 0);
    CHECK(gallery_promote() < 0);
    CHECK(gallery_load(4, output) == 0);
    CHECK(memcmp(output, white, sizeof output) == 0);
}

static void test_interruption(void)
{
    test_interrupted_write(OST_FRAME_BYTES / 2u);
    test_interrupted_write(OST_FRAME_BYTES);
}

static void test_full_gallery_replacement(void)
{
    CHECK(gallery_count() == 0);
    CHECK(gallery_current() == GALLERY_NONE);
    for (uint8_t i = 0; i < OST_MAX_IMAGES; ++i) {
        CHECK(gallery_save(i, white, WHITE_CRC) == 0);
        CHECK(gallery_count() == i + 1u);
        CHECK(gallery_current() == i);
    }
    CHECK(gallery_stage_begin(5, COLORS_CRC) == 0);
    CHECK(gallery_stage_write(colors, 123) == 0);
    CHECK(gallery_stage_write(colors + 123, sizeof colors - 123) == 0);
    CHECK(gallery_load(5, output) == 0);
    CHECK(memcmp(output, white, sizeof output) == 0);
    CHECK(gallery_count() == 12 && gallery_current() == 11);
    CHECK(gallery_promote() == 0);
    reopen();
    CHECK(gallery_count() == 12 && gallery_current() == 5);
    for (uint8_t i = 0; i < OST_MAX_IMAGES; ++i) {
        CHECK(gallery_load(i, output) == 0);
        CHECK(memcmp(output, i == 5 ? colors : white, sizeof output) == 0);
    }
}

static void test_delete_and_rotate(void)
{
    CHECK(gallery_show_next() == -ENOENT);
    CHECK(gallery_delete(3) == -ENOENT);
    CHECK(gallery_save(1, colors, COLORS_CRC) == 0);
    CHECK(gallery_save(7, white, WHITE_CRC) == 0);
    CHECK(gallery_save(11, colors, COLORS_CRC) == 0);
    CHECK(gallery_show_next() == 0 && gallery_current() == 1);
    reopen();
    CHECK(gallery_current() == 1);
    CHECK(gallery_delete(7) == 0 && gallery_current() == 1);
    CHECK(gallery_show_next() == 0 && gallery_current() == 11);
    CHECK(gallery_delete(11) == 0 && gallery_current() == 1);
    reopen();
    CHECK(gallery_count() == 1 && gallery_current() == 1);
    CHECK(gallery_load(7, output) == -ENOENT);
    CHECK(gallery_load(11, output) == -ENOENT);
    CHECK(gallery_show_next() == 0 && gallery_current() == 1);
    CHECK(gallery_delete(1) == 0);
    reopen();
    CHECK(gallery_load(1, output) == -ENOENT);
    CHECK(gallery_current() == GALLERY_NONE && gallery_count() == 0);
    CHECK(gallery_save(1, white, WHITE_CRC) == 0);
    CHECK(gallery_load(1, output) == 0 && memcmp(output, white, sizeof output) == 0);
}

static void test_incomplete_or_invalid_upload(void)
{
    CHECK(gallery_save(0, white, WHITE_CRC) == 0);
    CHECK(gallery_stage_begin(0, COLORS_CRC) == 0);
    CHECK(gallery_stage_write(colors, sizeof colors - 1) == 0);
    CHECK(gallery_promote() == -ENODATA);
    CHECK(gallery_stage_begin(0, COLORS_CRC) == 0);
    CHECK(gallery_stage_write(colors, 1) == 0);
    CHECK(gallery_stage_write(colors, SIZE_MAX) == -EINVAL);
    CHECK(gallery_promote() < 0);
    CHECK(gallery_stage_begin(0, COLORS_CRC) == 0);
    CHECK(gallery_save(1, colors, COLORS_CRC) == -EBUSY);
    CHECK(gallery_delete(0) == -EBUSY);
    CHECK(gallery_show_next() == -EBUSY);
    gallery_abort();
    CHECK(gallery_promote() < 0);
    CHECK(gallery_save(OST_MAX_IMAGES, colors, COLORS_CRC) == -EINVAL);
    CHECK(gallery_load(UINT8_MAX, output) == -EINVAL);
    CHECK(gallery_delete(OST_MAX_IMAGES) == -EINVAL);
    CHECK(gallery_save(0, NULL, WHITE_CRC) == -EINVAL);
    CHECK(gallery_load(0, NULL) == -EINVAL);
    reopen();
    CHECK(gallery_count() == 1 && gallery_current() == 0);
    CHECK(gallery_load(0, output) == 0 && memcmp(output, white, sizeof output) == 0);
}

static void test_index_wraparound(void)
{
    CHECK(gallery_save(0, white, WHITE_CRC) == 0);
    CHECK(gallery_save(9, colors, COLORS_CRC) == 0);
    for (unsigned i = 0; i < 260; ++i) {
        CHECK(gallery_show_next() == 0);
        if (i >= 250) reopen();
        CHECK(gallery_current() == (i % 2 == 0 ? 0 : 9));
    }
}

static void test_flash_readback(void)
{
    /* The first frame in an empty image follows the two index pages. */
    int fd = open(path, O_RDWR);
    CHECK(fd >= 0);
    CHECK(gallery_stage_begin(4, WHITE_CRC) == 0);
    CHECK(gallery_stage_write(white, sizeof white) == 0);
    CHECK(pwrite(fd, "\0", 1, INDEX_BYTES) == 1);
    CHECK(gallery_promote() == -EBADMSG);
    CHECK(gallery_count() == 0 && gallery_load(4, output) == -ENOENT);

    CHECK(gallery_save(4, white, WHITE_CRC) == 0);
    CHECK(pwrite(fd, "\0", 1, INDEX_BYTES + OST_FRAME_BYTES - 1) == 1);
    CHECK(gallery_load(4, output) == -EBADMSG);
    CHECK(close(fd) == 0);
}

static void test_torn_index(void)
{
    /* OSG1 has two 4 KiB index pages. Replay only the first eight bytes
     * of the update, preserving the previous contents of each page's tail.
     * This models a torn write without relying on which copy is active. */
    enum { PREFIX = 8 };
    uint8_t before[INDEX_BYTES];
    CHECK(gallery_save(2, white, WHITE_CRC) == 0);
    gallery_close();
    int fd = open(path, O_RDWR);
    CHECK(fd >= 0);
    CHECK(pread(fd, before, sizeof before, 0) == (ssize_t)sizeof before);
    CHECK(gallery_open(path) == 0);
    CHECK(gallery_save(2, colors, COLORS_CRC) == 0);
    gallery_close();
    for (off_t start = PREFIX; start < INDEX_BYTES; start += PAGE_BYTES) {
        CHECK(pwrite(fd, before + start, PAGE_BYTES - PREFIX, start) == PAGE_BYTES - PREFIX);
    }
    CHECK(close(fd) == 0);
    CHECK(gallery_open(path) == 0);
    CHECK(gallery_current() == 2 && gallery_count() == 1);
    CHECK(gallery_load(2, output) == 0 && memcmp(output, white, sizeof output) == 0);
    CHECK(gallery_save(2, colors, COLORS_CRC) == 0);
    reopen();
    CHECK(gallery_load(2, output) == 0 && memcmp(output, colors, sizeof output) == 0);
}

static void test_unreadable_indexes(void)
{
    CHECK(gallery_save(8, white, WHITE_CRC) == 0);
    gallery_close();
    int fd = open(path, O_RDWR);
    CHECK(fd >= 0);
    CHECK(pwrite(fd, "\0", 1, 0) == 1);
    CHECK(pwrite(fd, "\0", 1, PAGE_BYTES) == 1);
    CHECK(close(fd) == 0);
    CHECK(gallery_open(path) == -EBADMSG);
    CHECK(gallery_current() == GALLERY_NONE && gallery_count() == 0);
    CHECK(gallery_save(8, colors, COLORS_CRC) < 0);
    CHECK(gallery_open(path) == -EBADMSG); /* no implicit reformat */
}

static void run_test(void (*test)(void))
{
    memcpy(path, TEST_PATH, sizeof path);
    int fd = mkstemp(path);
    CHECK(fd >= 0);
    has_file = 1;
    CHECK(close(fd) == 0);
    CHECK(gallery_open(path) == 0);
    test();
    gallery_close();
    CHECK(remove(path) == 0);
    has_file = 0;
}

int main(void)
{
    CHECK(atexit(cleanup) == 0);
    memset(white, 0x11, sizeof white);
    for (size_t i = 0; i < sizeof colors; i += 3) {
        colors[i] = 0x01;
        colors[i + 1] = 0x23;
        colors[i + 2] = 0x56;
    }
    void (*const tests[])(void) = {
        test_promotion_survives_restart,
        test_bad_crc_keeps_old_frame,
        test_interruption,
        test_full_gallery_replacement,
        test_delete_and_rotate,
        test_incomplete_or_invalid_upload,
        test_index_wraparound,
        test_flash_readback,
        test_torn_index,
        test_unreadable_indexes,
    };
    const size_t count = sizeof tests / sizeof tests[0];
    for (size_t i = 0; i < count; ++i) run_test(tests[i]);
    printf("Gallery host tests passed (%zu cases)\n", count);
    return EXIT_SUCCESS;
}
