// What KaiPlayer's decoders (decoder.c) need from the rest of KaiPlayer:
// card files only (no network), and no FFmpeg (no AAC, ALAC, Opus).
#include <stdio.h>
#include <stdlib.h>

#include "ffaudio.h"
#include "kfile.h"

struct KFile {
    FILE *f;
};

KFile *kfileOpen(const char *path, KFileMode mode)
{
    (void)mode;
    KFile *file = malloc(sizeof(*file));
    if (file && !(file->f = fopen(path, "rb"))) {
        free(file);
        return NULL;
    }
    return file;
}

void kfileClose(KFile *file)
{
    if (file) {
        fclose(file->f);
        free(file);
    }
}

size_t kfileRead(KFile *file, void *to, size_t size) { return fread(to, 1, size, file->f); }
bool kfileSeek(KFile *file, int64_t offset, int whence) { return !fseeko(file->f, offset, whence); }
int64_t kfileTell(const KFile *file) { return ftello(file->f); }
FILE *kfileStdio(KFile *file) { return file->f; }

int64_t kfileSize(KFile *file)
{
    const off_t at = ftello(file->f);
    if (at < 0 || fseeko(file->f, 0, SEEK_END))
        return -1;
    const off_t size = ftello(file->f);
    fseeko(file->f, at, SEEK_SET);
    return size;
}

bool ffaudioIsFile(const char *path) { (void)path; return false; }
bool ffaudioOggIsOpus(KFile *f) { (void)f; return false; }
FfAudio *ffaudioOpen(KFile *f) { (void)f; return NULL; }
void ffaudioClose(FfAudio *a) { (void)a; }
uint32_t ffaudioChannels(const FfAudio *a) { (void)a; return 0; }
uint32_t ffaudioSampleRate(const FfAudio *a) { (void)a; return 0; }
uint64_t ffaudioTotalFrames(const FfAudio *a) { (void)a; return 0; }
uint64_t ffaudioRead(FfAudio *a, float *out, uint64_t frames) { (void)a; (void)out; (void)frames; return 0; }
bool ffaudioSeek(FfAudio *a, uint64_t frame) { (void)a; (void)frame; return false; }
void ffaudioFormat(const FfAudio *a, AudioFormat *out) { (void)a; (void)out; }
