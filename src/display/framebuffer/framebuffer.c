#define _GNU_SOURCE

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <sys/mman.h>

#include <linux/fb.h>

#include <cdp/db.h>

#include "framebuffer.h"

static int fb_fd = -1;
static void *fb_memory = MAP_FAILED;
static size_t fb_memory_size;

static struct fb_fix_screeninfo fb_fixed;
static struct fb_var_screeninfo fb_variable;

static uint32_t fb_bytes_per_pixel;

static int framebuffer_initialize(void)
{
    fb_fd = open("/dev/fb0", O_RDWR);

    if (fb_fd < 0) {
        perror("[libdb:fb] open");
        return -1;
    }

    if (ioctl(fb_fd, FBIOGET_FSCREENINFO, &fb_fixed) < 0) {
        perror("[libdb:fb] FBIOGET_FSCREENINFO");
        goto error;
    }

    if (ioctl(fb_fd, FBIOGET_VSCREENINFO, &fb_variable) < 0) {
        perror("[libdb:fb] FBIOGET_VSCREENINFO");
        goto error;
    }

    if (fb_fixed.type != FB_TYPE_PACKED_PIXELS ||
        fb_fixed.visual != FB_VISUAL_TRUECOLOR) {
        fprintf(stderr, "[libdb:fb] Unsupported framebuffer visual or type\n");
        errno = ENOTSUP;
        goto error;
    }

    if (fb_variable.bits_per_pixel != 16 &&
        fb_variable.bits_per_pixel != 24 &&
        fb_variable.bits_per_pixel != 32) {
        fprintf(stderr, "[libdb:fb] Unsupported pixel depth: %u\n",
                fb_variable.bits_per_pixel);
        errno = ENOTSUP;
        goto error;
    }

    if (!fb_variable.xres || !fb_variable.yres ||
        !fb_fixed.line_length || !fb_fixed.smem_len) {
        errno = EINVAL;
        goto error;
    }

    fb_bytes_per_pixel = fb_variable.bits_per_pixel / 8;
    fb_memory_size = fb_fixed.smem_len;

    fb_memory = mmap(
        NULL,
        fb_memory_size,
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        fb_fd,
        0
    );

    if (fb_memory == MAP_FAILED) {
        perror("[libdb:fb] mmap");
        goto error;
    }

    printf("[libdb:fb] Initialized /dev/fb0\n");
    printf("[libdb:fb] Resolution: %ux%u\n",
           fb_variable.xres, fb_variable.yres);
    printf("[libdb:fb] Depth: %u bpp\n",
           fb_variable.bits_per_pixel);

    return 0;

error:
    if (fb_fd >= 0)
        close(fb_fd);

    fb_fd = -1;
    fb_memory = MAP_FAILED;
    fb_memory_size = 0;

    return -1;
}

static void framebuffer_shutdown(void)
{
    if (fb_memory != MAP_FAILED) {
        munmap(fb_memory, fb_memory_size);
        fb_memory = MAP_FAILED;
    }

    if (fb_fd >= 0) {
        close(fb_fd);
        fb_fd = -1;
    }

    fb_memory_size = 0;
    fb_bytes_per_pixel = 0;

    printf("[libdb:fb] Shutdown complete\n");
}

static int framebuffer_get_mode(DBMode *mode)
{
    if (!mode) {
        errno = EINVAL;
        return -1;
    }

    if (fb_fd < 0) {
        errno = ENODEV;
        return -1;
    }

    mode->width = fb_variable.xres;
    mode->height = fb_variable.yres;
    mode->refresh_rate = 0;

    return 0;
}

static int framebuffer_create_buffer(DBBuffer *buffer)
{
    if (!buffer) {
        errno = EINVAL;
        return -1;
    }

    if (fb_fd < 0) {
        errno = ENODEV;
        return -1;
    }

    memset(buffer, 0, sizeof(*buffer));

    if (fb_variable.xres > UINT32_MAX / fb_bytes_per_pixel) {
        errno = EOVERFLOW;
        return -1;
    }

    buffer->width = fb_variable.xres;
    buffer->height = fb_variable.yres;
    buffer->bpp = fb_variable.bits_per_pixel;
    buffer->pitch = buffer->width * fb_bytes_per_pixel;

    if (buffer->height > SIZE_MAX / buffer->pitch) {
        errno = EOVERFLOW;
        return -1;
    }

    buffer->size = (size_t)buffer->pitch * buffer->height;
    buffer->pixels = calloc(1, buffer->size);

    if (!buffer->pixels) {
        buffer->size = 0;
        return -1;
    }

    return 0;
}

static void framebuffer_destroy_buffer(DBBuffer *buffer)
{
    if (!buffer)
        return;

    free(buffer->pixels);
    memset(buffer, 0, sizeof(*buffer));
}

static int framebuffer_present(DBBuffer *buffer)
{
    if (!buffer || !buffer->pixels) {
        errno = EINVAL;
        return -1;
    }

    if (fb_fd < 0 || fb_memory == MAP_FAILED) {
        errno = ENODEV;
        return -1;
    }

    if (buffer->width != fb_variable.xres ||
        buffer->height != fb_variable.yres ||
        buffer->bpp != fb_variable.bits_per_pixel ||
        buffer->pitch < buffer->width * fb_bytes_per_pixel) {
        errno = EINVAL;
        return -1;
    }

    uint64_t x_offset = (uint64_t)fb_variable.xoffset * fb_bytes_per_pixel;
    uint64_t y_offset = (uint64_t)fb_variable.yoffset * fb_fixed.line_length;

    for (uint32_t y = 0; y < buffer->height; y++) {
        uint64_t destination_offset =
            y_offset + (uint64_t)y * fb_fixed.line_length + x_offset;

        uint64_t source_offset = (uint64_t)y * buffer->pitch;

        size_t copy_size = (size_t)buffer->width * fb_bytes_per_pixel;

        if (destination_offset > fb_memory_size ||
            copy_size > fb_memory_size - destination_offset) {
            errno = EOVERFLOW;
            return -1;
        }

        memcpy(
            (uint8_t *)fb_memory + destination_offset,
            (uint8_t *)buffer->pixels + source_offset,
            copy_size
        );
    }

    return 0;
}

DBBackend framebuffer_backend = {
    .name = "framebuffer",
    .initialize = framebuffer_initialize,
    .shutdown = framebuffer_shutdown,
    .get_mode = framebuffer_get_mode,
    .create_buffer = framebuffer_create_buffer,
    .destroy_buffer = framebuffer_destroy_buffer,
    .present = framebuffer_present
};