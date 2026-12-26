// SPDX-License-Identifier: MIT
import load from './dist/codec.mjs'

const empty = new Uint8Array()
const maxPixels = 512 << 20
const maxMetadata = 16 << 20

function check(ok, message) {
  if (!ok) throw new Error(message)
}

// wasm32 xcmp_image contains seven consecutive 32-bit fields.
// Memory growth invalidates views, so access the current heap after each call.
export async function createCodec(options = {}) {
  const m = await load(options)

  function scoped(fn) {
    const owned = []
    function alloc(size) {
      const ptr = m._malloc(size)
      check(ptr, 'WebAssembly allocation failed')
      owned.push(ptr)
      return ptr
    }
    function copy(bytes) {
      if (!bytes.length) return 0
      const ptr = alloc(bytes.length)
      m.HEAPU8.set(bytes, ptr)
      return ptr
    }
    try {
      return fn(alloc, copy, alloc(28))
    } finally {
      for (const ptr of owned) m._free(ptr)
    }
  }

  function encode({width, height, channels, pixels, exif = empty, icc = empty}, engine = 'r16') {
    check([pixels, exif, icc].every(a => a instanceof Uint8Array), 'Expected byte arrays')
    check([width, height].every(v => Number.isInteger(v) && v > 0 && v <= 65535) &&
          [1, 3, 4].includes(channels) && width * height * channels === pixels.length &&
          pixels.length <= maxPixels && exif.length + icc.length <= maxMetadata, 'Invalid image')
    check(engine === 'r16' || engine === 'a16', 'Unknown engine')
    return scoped((alloc, copy, info) => {
      const fields = [width, height, channels, copy(exif), exif.length, copy(icc), icc.length]
      m.HEAPU32.set(fields, info >>> 2)
      const src = copy(pixels)
      const capacity = m._xcmp_xpxl_bound(info)
      check(capacity, 'XPXL limit exceeded')
      const dst = alloc(capacity)
      const size = m._xcmp_xpxl_encode(info, src, pixels.length, engine === 'r16' ? 1 : 2, dst, capacity)
      check(size, 'Encoding failed')
      return m.HEAPU8.slice(dst, dst + size)
    })
  }

  function decode(packet, maxBytes = maxPixels) {
    check(packet instanceof Uint8Array && packet.length <= maxPixels + maxMetadata + 26,
          'Invalid packet')
    check(Number.isSafeInteger(maxBytes) && maxBytes >= 0, 'Invalid pixel limit')
    return scoped((alloc, copy, info) => {
      const src = copy(packet)
      const size = m._xcmp_xpxl_info(src, packet.length, info)
      check(size && size <= maxBytes, 'Invalid or oversized XPXL packet')
      const dst = alloc(size)
      check(m._xcmp_xpxl_decode(src, packet.length, dst, size), 'Decoding failed')
      const i = info >>> 2
      const [width, height, channels, ex, ne, ic, ni] = m.HEAPU32.subarray(i, i + 7)
      return {width, height, channels, pixels: m.HEAPU8.slice(dst, dst + size),
              exif: m.HEAPU8.slice(ex, ex + ne), icc: m.HEAPU8.slice(ic, ic + ni)}
    })
  }
  function file(bytes, decompress = false) {
    const limit = 16 << 20
    check(bytes instanceof Uint8Array && bytes.length <= limit + Number(decompress), 'File exceeds 16 MiB')
    return scoped((alloc, copy) => {
      const src = bytes.length ? copy(bytes) : alloc(1)
      const capacity = decompress ? limit : bytes.length + 1
      const dst = alloc(capacity)
      const n = m._xcmp_file(src, bytes.length, dst, capacity, Number(decompress))
      check(n, 'Invalid or oversized CMT2 data')
      return m.HEAPU8.slice(dst, dst+n-1)
    })
  }
  return {encode, decode, file}
}
