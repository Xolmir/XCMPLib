// SPDX-License-Identifier: MIT
#include "xcmplib.h"
#include <assert.h>
#include <string.h>

enum { N = 1024 * 300, STRIP = 256 * 1024 };
static uint8_t raw[N], packet[N+128], restored[N];

typedef struct {
    const uint8_t *src;
    uint8_t *dst;
    size_t size, capacity, read, written, first_pixel;
} pipe_state;

static size_t pull(void *user, uint8_t *out, size_t n) {
    pipe_state *s = user;
    if (n > 31) n = 31;
    if (n > s->size - s->read) n = s->size - s->read;
    memcpy(out, s->src + s->read, n);
    s->read += n;
    return n;
}
static size_t push(void *user, const uint8_t *data, size_t n) {
    pipe_state *s = user;
    if (!s->written) s->first_pixel = s->read;
    if (n > 29) n = 29;
    if (n > s->capacity - s->written) return 0;
    memcpy(s->dst + s->written, data, n);
    s->written += n;
    return n;
}

int main(void) {
    for (size_t i = 0; i < N; ++i) raw[i] = (uint8_t)(i * 37);
    for (unsigned engine = XCMP_R16; engine <= XCMP_A16; ++engine) {
        xcmp_shape shape = {1024, 300, 1}, out = {0};
        pipe_state enc = {raw, packet, N, sizeof packet, 0, 0, 0};
        assert(xcmp_stream_encode(shape, engine, pull, push, &enc));
        assert(enc.read == N);
        pipe_state dec = {packet, restored, enc.written, N, 0, 0, 0};
        assert(xcmp_stream_decode(&out, N, pull, push, &dec));
        assert(out.width == 1024 && out.height == 300 && out.channels == 1);
        assert(dec.read == enc.written && dec.written == N && !memcmp(raw, restored, N));
        assert(dec.first_pixel < enc.written);
        dec.read = dec.written = 0;
        assert(!xcmp_stream_decode(&out, N-1, pull, push, &dec));
        assert(!dec.written);
        dec.read = 0;
        dec.size = dec.first_pixel;
        assert(!xcmp_stream_decode(&out, N, pull, push, &dec));
        assert(dec.written == STRIP);
        enc.read = enc.written = 0;
        enc.capacity = 16;
        assert(!xcmp_stream_encode(shape, engine, pull, push, &enc));
        assert(enc.read == STRIP);
    }
    return 0;
}
