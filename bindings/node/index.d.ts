import type { Buffer } from 'node:buffer'
export interface Image {
  width: number
  height: number
  channels: 1 | 3 | 4
  pixels: Buffer
  exif?: Buffer
  icc?: Buffer
}
export function encode(image: Image, engine?: 'r16' | 'a16'): Buffer
export function decode(packet: Buffer, maxBytes?: number): Required<Image>
