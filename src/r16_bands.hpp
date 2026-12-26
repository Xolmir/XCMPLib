// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 Xolmir

/*
 * r16_bands.hpp
 *   Independently coded row bands with one shared R16 model.
 *
 * Maintained by:
 *   Xolmir (İsmail Efe Telli) <xolmir@proton.me>
 */

#pragma once
#include "parallel.hpp"

namespace xcmp {
namespace {
using Model = std::vector<Table>;

struct Band {
    size_t offset, rows;
    const B *begin = nullptr, *end = nullptr;
};

// Split only the entropy stream. The MED filter still sees the whole image.
std::vector<Band> partition(size_t w, size_t h, unsigned channels, size_t limit) {
    constexpr size_t target = 512 * 1024;
    size_t count = std::min({h, limit, (w * h * channels + target - 1) / target});
    std::vector<Band> bands;
    for (size_t i = 0; i < count; ++i) {
        size_t start = i * h / count;
        bands.push_back({start * w, (i + 1) * h / count - start});
    }
    return bands;
}

// Reserve one slot per observed symbol and apportion only the excess.
// Cumulative rounding keeps the sum exactly M, even for very rare symbols.
void normalize(Table &t) {
    U total = 0, used = 0;
    for (U f : t.f) {
        total += f;
        used += f != 0;
    }
    if (!used) return;
    auto excess = [total](U f) {
        uint64_t scaled = uint64_t(f) * M;
        return scaled > total ? scaled - total : 0;
    };
    uint64_t mass = 0, sum = 0;
    for (U f : t.f)
        mass += excess(f);
    std::array<U,256> counts{};
    std::copy_n(t.f, 256, counts.begin());
    U pos = 0, previous = 0;
    for (U i = 0; i < 256; ++i) {
        if (!t.f[i]) continue;
        sum += excess(t.f[i]);
        U stop = (sum * (M - used) + mass / 2) / mass;
        t.base[i] = pos;
        t.f[i] = 1 + stop - previous;
        pos += t.f[i];
        previous = stop;
    }

    // A one-count transfer from a to b improves log likelihood if
    // n_b log(1+1/f_b) > n_a log(1+1/(f_a-1)). Approximate log by
    // its midpoint slope, comparing rational scores with integer products.
    // Keep every observed symbol and the exact rANS normalization total.
    if (used < 2 || total < M) return;
    for (U step = 0; step < 16; ++step) {
        U give = 256, take = 256;
        for (U i = 0; i < 256; ++i) {
            if (!counts[i]) continue;
            if (take == 256 || uint64_t(counts[i])*(2*t.f[take]+1) >
                               uint64_t(counts[take])*(2*t.f[i]+1)) take = i;
            if (t.f[i] > 1 && (give == 256 || uint64_t(counts[i])*(2*t.f[give]-1) <
                                               uint64_t(counts[give])*(2*t.f[i]-1))) give = i;
        }
        if (give == 256 || uint64_t(counts[take])*(2*t.f[give]-1) <=
                           uint64_t(counts[give])*(2*t.f[take]+1)) break;
        --t.f[give];
        ++t.f[take];
    }
    pos = 0;
    for (U i = 0; i < 256; ++i) {
        t.base[i] = pos;
        pos += t.f[i];
    }
}

// Older bands share green and alpha statistics. Extended bands use
// separate alpha contexts for RGBA or split RGB by the preceding error.
template <U contexts> struct BandCodec {
    static constexpr U flags_begin = 4 * contexts;
    static constexpr U groups = flags_begin + flag_groups;
    static constexpr size_t max_bands = contexts == 40 ? 6 : 12;

    static U activity(const B *p, size_t x, size_t y, size_t w, size_t plane, unsigned c) {
        U sum = x ? p[-1] : 0;
        if (x >= 2) sum += p[-2] >> 1;
        if (y) {
            const B *up = p - w;
            sum += *up;
            if (x) sum += up[-1] >> 1;
            if (x + 1 < w) sum += up[1] >> 1;
        }
        U base = 0;
        if (c == 1 || c == 2) {
            U green = *(p - c * plane);
            sum += green >> 1;
            base = green == 0 ? 10 : green < 4 ? 20 : 30;
        }
        if constexpr (contexts == 50) {
            if (c == 3) base = 40;
        } else if constexpr (contexts == 80) {
            if (x && p[-1]) base += 40;
        }
        return base + (sum ? std::min(9u, 32u - __builtin_clz(sum)) : 0);
    }

    static U quotient_group(U k, U r) { return 2 * contexts + k + (r >= 4 ? contexts : 0); }

    struct Encoder {
        std::vector<std::array<U, 256>> counts = std::vector<std::array<U, 256>>(groups);
        std::vector<B> context, flags, data;

        void collect(const B *src, size_t w, size_t rows, size_t plane, unsigned channels) {
            context.reserve(w * rows * channels);
            flags.reserve((w / span) * rows * channels);
            for (unsigned c = 0; c < channels; ++c) {
                for (size_t y = 0; y < rows; ++y) {
                    const B *row = src + c * plane + y * w;
                    for (size_t x = 0; x < w; x += 2) {
                        const B *p = row + x;
                        if (x % span == 0 && x + span <= w) {
                            U group = flag_group(p, x, y, w, plane, c) - flag_base;
                            bool zero = zero_block(p);
                            ++counts[flags_begin + group][zero];
                            flags.push_back(B(2 * group + zero));
                            if (zero) {
                                x += span - 2;
                                continue;
                            }
                        }
                        U first = activity(p, x, y, w, plane, c);
                        context.push_back(B(first));
                        ++counts[first][p[0]];
                        if (x + 1 == w) break;
                        U k = activity(p + 1, x + 1, y, w, plane, c);
                        context.push_back(B(k));
                        U r = p[1] & 15;
                        ++counts[contexts + k][r];
                        ++counts[quotient_group(k, r)][p[1] >> 4];
                    }
                }
            }
        }

        void encode(const Model &model, const B *src, size_t w, size_t rows, size_t plane,
                    unsigned channels) {
            U state = L;
            data.reserve(context.size() / 2 + 4);
            auto emit = [&](U group, U symbol) {
                const Table &t = model[group];
                U f = t.f[symbol];
                while (state >= ((L >> SCALE) << 8) * f) {
                    data.push_back(B(state));
                    state >>= 8;
                }
                U q = U((uint64_t(state) * inverse_freq[f]) >> 43);
                state = (q << SCALE) + (state - q * f) + t.base[symbol];
            };
            size_t cursor = context.size();
            for (unsigned c = channels; c-- > 0;) {
                for (size_t y = rows; y-- > 0;) {
                    const B *row = src + c * plane + y * w;
                    size_t x = w;
                    if (w & 1) emit(context[--cursor], row[--x]);
                    auto pair = [&] {
                        x -= 2;
                        U k = context[--cursor], r = row[x + 1] & 15;
                        emit(quotient_group(k, r), row[x + 1] >> 4);
                        emit(contexts + k, r);
                        emit(context[--cursor], row[x]);
                    };
                    while (x % span)
                        pair();
                    while (x) {
                        B flag = flags.back();
                        flags.pop_back();
                        if (flag & 1)
                            x -= span;
                        else
                            for (size_t i = 0; i < span / 2; ++i)
                                pair();
                        emit(flags_begin + (flag >> 1), flag & 1);
                    }
                }
            }
            for (int i = 0; i < 4; ++i) {
                data.push_back(B(state));
                state >>= 8;
            }
        }
    };

    static bool decode_band(const Model &model, const Band &band, B *out, size_t w, size_t plane,
                            unsigned channels) {
        const B *p = band.begin;
        U state = 0;
        for (int i = 0; i < 4; ++i)
            state = (state << 8) | *p++;
        if (state < L || state >= L * 256u) return false;
        auto next = [&](U group, B &v) {
            const Table &t = model[group];
            U z = state & (M - 1);
            v = t.symbol[z];
            if (!t.f[v]) return false;
            state = t.f[v] * (state >> SCALE) + z - t.base[v];
            while (state < L) {
                if (p == band.end) return false;
                state = (state << 8) | *p++;
            }
            return true;
        };
        for (unsigned c = 0; c < channels; ++c) {
            for (size_t y = 0; y < band.rows; ++y) {
                B *row = out + band.offset + c * plane + y * w;
                for (size_t x = 0; x < w; x += 2) {
                    B *a = row + x;
                    if (x % span == 0 && x + span <= w) {
                        B zero;
                        U group = flag_group(a, x, y, w, plane, c) - flag_base;
                        if (!next(flags_begin + group, zero)) return false;
                        if (zero) {
                            std::memset(a, 0, span);
                            x += span - 2;
                            continue;
                        }
                    }
                    if (!next(activity(a, x, y, w, plane, c), a[0])) return false;
                    if (x + 1 == w) break;
                    U k = activity(a + 1, x + 1, y, w, plane, c);
                    B r, low;
                    if (!next(contexts + k, r) || !next(quotient_group(k, r), low)) return false;
                    a[1] = B((low << 4) | r);
                }
            }
        }
        return p == band.end && state == L;
    }

    static std::vector<B> encode(const B *src, size_t w, size_t h, unsigned channels) {
        auto bands = partition(w, h, channels, max_bands);
        std::vector<Encoder> enc(bands.size());
        Model model(groups);
        parallel_for(bands.size(), [&](size_t i) {
            enc[i].collect(src + bands[i].offset, w, bands[i].rows, w * h, channels);
            return true;
        });
        for (U g = 0; g < groups; ++g) {
            for (const auto &e : enc)
                for (U s = 0; s < 256; ++s)
                    model[g].f[s] += e.counts[g][s];
            normalize(model[g]);
        }
        for (auto &e : enc) decltype(e.counts){}.swap(e.counts);
        auto output = pack_tables<contexts>(model);
        parallel_for(bands.size(), [&](size_t i) {
            enc[i].encode(model, src + bands[i].offset, w, bands[i].rows, w * h, channels);
            std::vector<B>().swap(enc[i].context);
            std::vector<B>().swap(enc[i].flags);
            return true;
        });
        size_t total = output.size() + 4 * (bands.size() - 1);
        for (const auto &e : enc)
            total += e.data.size();
        output.reserve(total);
        for (size_t i = 0; i < bands.size(); ++i) {
            const auto &data = enc[i].data;
            if (i + 1 < bands.size())
                for (int shift = 24; shift >= 0; shift -= 8)
                    output.push_back(B(data.size() >> shift));
            output.insert(output.end(), data.rbegin(), data.rend());
        }
        return output;
    }

    static int decode(const B *src, size_t len, size_t w, size_t h, unsigned channels, B *out) {
        auto bands = partition(w, h, channels, max_bands);
        Model model(groups);
        const B *p = src, *end = src + len;
        if (!unpack_tables<contexts>(model, p, end)) return 0;
        for (size_t i = 0; i < bands.size(); ++i) {
            size_t size = end - p;
            if (i + 1 < bands.size()) {
                if (size < 4) return 0;
                size = 0;
                for (int j = 0; j < 4; ++j)
                    size = (size << 8) | *p++;
            }
            if (size < 4 || size > size_t(end - p)) return 0;
            bands[i].begin = p;
            p += size;
            bands[i].end = p;
        }
        return parallel_for(bands.size(), [&](size_t i) {
            return decode_band(model, bands[i], out, w, w * h, channels);
        });
    }
};
}

std::vector<B> encode_bands(const B *src, size_t w, size_t h, unsigned channels, bool extended) {
    if (extended && channels == 4) return BandCodec<50>::encode(src, w, h, channels);
    if (extended) return BandCodec<80>::encode(src, w, h, channels);
    return BandCodec<40>::encode(src, w, h, channels);
}

int decode_bands(const B *src, size_t len, size_t w, size_t h, unsigned channels, B *out) {
    return BandCodec<40>::decode(src, len, w, h, channels, out);
}

int decode_extended(const B *src, size_t len, size_t w, size_t h, unsigned channels, B *out) {
    if (channels == 4) return BandCodec<50>::decode(src, len, w, h, channels, out);
    return BandCodec<80>::decode(src, len, w, h, channels, out);
}
}
