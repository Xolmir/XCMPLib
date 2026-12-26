// SPDX-License-Identifier: MIT
import assert from 'node:assert/strict'
import {readFileSync} from 'node:fs'
import {createCodec} from './index.mjs'
const {encode, decode} = await createCodec()
const image = {width:64, height:64, channels:4,
  pixels: Uint8Array.from(Buffer.alloc(16384, Buffer.from([9,0,7,0]))),
  exif: new Uint8Array([120,0,121]), icc: new Uint8Array([105,99,99])}
for (const engine of ['r16', 'a16']) {
  const fixed = readFileSync(new URL('../fixtures/' + engine + '.bin', import.meta.url))
  assert.deepEqual(decode(fixed), image)
  const packet = encode(image, engine)
  assert.deepEqual(packet, Uint8Array.from(fixed))
  assert.throws(() => decode(packet, 1))
  packet[22] ^= 1
  assert.throws(() => decode(packet))
}
for (const channels of [1, 3, 4]) {
  const pixels = Uint8Array.from({length: 1025 * 1024 * channels}, (_, i) => i % 251)
  const packet = encode({width:1025, height:1024, channels, pixels})
  assert.deepEqual(decode(packet).pixels, pixels)
}
assert.throws(() => decode(new Uint8Array()))
assert.throws(() => encode({...image, channels: 0}))
const {file} = await createCodec()
for (const bytes of [new Uint8Array(), Uint8Array.of(67,77,84,50,1,2,3),
                     Uint8Array.of(0,255,128), new Uint8Array(65537)]) {
  assert.deepEqual(file(file(bytes),true),bytes)
}
assert.throws(()=>file(Uint8Array.of(67,77,84,50,1),true))
