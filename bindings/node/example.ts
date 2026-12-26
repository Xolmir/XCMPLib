import { encode, decode } from './index.js'
import { Buffer } from 'node:buffer'

const packet = encode({ width: 1, height: 1, channels: 3, pixels: Buffer.from([0, 1, 2]) })
console.log(decode(packet).pixels)
