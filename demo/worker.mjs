import {createCodec} from './index.mjs'
const ready = createCodec()
onmessage = async ({data}) => {
  try {
    const codec = await ready
    const {engine, ...image} = data
    const t = performance.now()
    const packet = codec.encode(image, engine)
    const u = performance.now()
    const restored = codec.decode(packet, image.pixels.length)
    const v = performance.now()
    if (restored.width !== image.width || restored.height !== image.height ||
        restored.channels !== 4 || image.pixels.some((b, i) => restored.pixels[i] !== b))
      throw Error('Pixel verification failed')
    postMessage({packet, enc:u-t, dec:v-u}, [packet.buffer])
  } catch (e) {
    postMessage({error:e.message})
  }
}
