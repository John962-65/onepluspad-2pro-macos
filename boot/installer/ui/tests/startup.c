/* SPDX-License-Identifier: BSD-2-Clause-Patent */
/* Keep the device UI in the test directory until it starts drawing. */
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <linux/fb.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#include "ui.h"

int __real_glob(const char *, int, int (*)(const char *, int), glob_t *);
int __real_open(const char *, int, ...);

int __wrap_glob(const char *pattern, int flags, int (*error)(const char *, int), glob_t *paths)
{
    /* Search the mock sysfs below the working directory. */
    return __real_glob(pattern + 1, flags, error, paths);
}

int __wrap_open(const char *path, int flags, ...)
{
    if (!strcmp(path, "/dev/fb0"))
        return __real_open("fb", flags);
    /* Keep each write so a second one cannot hide the first. */
    if (!strncmp(path, "sys/", 4))
        return __real_open(path, (flags & ~O_TRUNC) | O_APPEND, 0644);
    errno = ENOENT;
    return -1;
}

int __wrap_ioctl(int fd, unsigned long request, ...)
{
    (void)fd;
    va_list args;
    va_start(args, request);
    if (request == FBIOGET_FSCREENINFO)
        *va_arg(args, struct fb_fix_screeninfo *) = (struct fb_fix_screeninfo){
            .line_length = 800 * 4, .smem_len = 800 * 480 * 4
        };
    else if (request == FBIOGET_VSCREENINFO)
        *va_arg(args, struct fb_var_screeninfo *) = (struct fb_var_screeninfo){
            .xres = 800, .yres = 480, .bits_per_pixel = 32
        };
    else {
        /* efifb has no fb_blank operation. */
        va_end(args);
        errno = EINVAL;
        return -1;
    }
    va_end(args);
    return 0;
}

int __wrap_ui_init(lv_display_t *disp, const char *font_path, int english)
{
    (void)disp;
    (void)font_path;
    (void)english;
    exit(0);
}
