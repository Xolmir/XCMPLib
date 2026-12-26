// SPDX-License-Identifier: MIT
const assert = require('node:assert/strict')
const {encode, decode} = require('.')
const image = {width: 64, height: 64, channels: 4,
  pixels: Buffer.alloc(16384, Buffer.from([9, 0, 7, 0])),
  exif: Buffer.from('x\0y'), icc: Buffer.from('icc')}
for (const engine of ['r16', 'a16']) {
  const fixture = require('node:fs').readFileSync(__dirname + '/../fixtures/' + engine + '.bin')
  for (const packet of [fixture, encode(image, engine)]) {
    assert.throws(() => decode(packet, 1))
    const restored = decode(packet)
    packet[22] ^= 1
    assert.deepEqual(restored, image)
    assert.throws(() => decode(packet))
  }
}
assert.throws(() => encode({...image, width: -1}))
assert.throws(() => decode(Buffer.alloc(0)))
assert.equal(decode(encode({...image, exif: undefined})).exif.length, 0)
