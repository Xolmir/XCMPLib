// SPDX-License-Identifier: MIT
'use strict'
const native = require('./codec.node')
const empty = Buffer.alloc(0)
exports.encode = function encode({width, height, channels, pixels, exif = empty, icc = empty}, engine = 'r16') {
  if (engine !== 'r16' && engine !== 'a16') throw new TypeError('Unknown engine')
  return native.encode(width, height, channels, pixels, exif, icc, engine === 'r16' ? 1 : 2)
}
exports.decode = function decode(packet, maxBytes = 512 << 20) {
  return native.decode(packet, maxBytes)
}
