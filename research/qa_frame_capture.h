/* SPDX-License-Identifier: MPL-2.0
 * Private, frame-exact QA capture. One lightweight raw RGBA stream per run.
 * The same writer is used by the independent stock and HD processes.
 *
 * A QA run owns an isolated file path. O_EXCL prevents overwriting any
 * existing recording. Capture occurs AFTER core->runFrame and, for HD,
 * AFTER all presentation layers are composed. No core/video/game mutation.
 */
#ifndef SMERALDO_QA_FRAME_CAPTURE_H
#define SMERALDO_QA_FRAME_CAPTURE_H
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <limits.h>
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#include <sys/stat.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

typedef struct SmQaFrameCapture {
    FILE *stream;
    unsigned start, step, count, written, width, height;
} SmQaFrameCapture;

static int sm_qa_capture_open(SmQaFrameCapture *cap, const char *path,
        unsigned start, unsigned step, unsigned count, unsigned width, unsigned height) {
    if (!cap || !path || !*path || !start || !step || !count || count > 180u ||
        !width || !height || width > 4096u || height > 4096u ||
        (size_t)width*height > SIZE_MAX / 4u ||
        step > 4u || start > UINT_MAX-(count-1u)*step)
        return -1;
#ifdef _WIN32
    int fd = _open(path, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY,
                   _S_IREAD | _S_IWRITE);
    if (fd == -1) return -2;
    FILE *stream = _fdopen(fd, "wb");
    if (!stream) { _close(fd); return -2; }
#else
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    if (fd == -1) return -2;
    FILE *stream = fdopen(fd, "wb");
    if (!stream) { close(fd); return -2; }
#endif
    *cap = (SmQaFrameCapture) {
        .stream = stream, .start = start, .step = step, .count = count,
        .width = width, .height = height
    };
    fprintf(stderr,"QA_CAPTURE_START first=%u step=%u count=%u size=%ux%u\n",
            start,step,count,width,height);
    return 0;
}
static int sm_qa_capture_due(const SmQaFrameCapture *cap, unsigned frame) {
    return cap && cap->stream && cap->written < cap->count &&
        frame == cap->start + cap->written * cap->step;
}
static int sm_qa_capture_frame(SmQaFrameCapture *cap, unsigned frame, const void *rgba) {
    if (!cap || !cap->stream || !rgba) return -1;
    if (!sm_qa_capture_due(cap,frame)) return 0;
    size_t pixels = (size_t)cap->width*cap->height;
    if (fwrite(rgba,4u,pixels,cap->stream)!=pixels) {
        fprintf(stderr,"QA_CAPTURE_WRITE_FAILED frame=%u\n",frame);
        return -2;
    }
    cap->written++;
    return 0;
}
/* Undo sm_qa_capture_open after a later startup failure: the file is one this
 * run created exclusively and has not written to, so removing it restores the
 * previous state and lets a retry reuse the path. */
static inline void sm_qa_capture_discard(SmQaFrameCapture *cap, const char *path) {
    if (!cap || !cap->stream) return;
    fclose(cap->stream);
    cap->stream = NULL;
    remove(path);
}
static int sm_qa_capture_close(SmQaFrameCapture *cap) {
    if (!cap || !cap->stream) return 0;
    int err = fclose(cap->stream);
    cap->stream = NULL;
    fprintf(stderr,"QA_CAPTURE_END recorded=%u expected=%u io_error=%d\n",
            cap->written,cap->count,err!=0);
    return err || cap->written!=cap->count ? -1 : 0;
}
#endif
