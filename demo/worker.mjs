// SPDX-License-Identifier: MIT
import {createCodec} from './index.mjs'

const native = createCodec()
let decodeMs
const options = {webp:{lossless:1, exact:1, method:4}, jxl:{lossless:true, effort:5}}
const limit = 8000000

function check(w,h) {
  if (!w || !h || w*h > limit || Math.max(w,h)>16384) throw Error('limit')
}

function expand({pixels,width,height,channels}) {
  const data = new Uint8ClampedArray(width*height*4)
  for (let i=0, j=0; i<data.length; i+=4, j+=channels) {
    data[i] = pixels[j]
    data[i+1] = pixels[j+(channels===1 ? 0 : 1)]
    data[i+2] = pixels[j+(channels===1 ? 0 : 2)]
    data[i+3] = channels===4 ? pixels[j+3] : 255
  }
  return new ImageData(data,width,height)
}

function prepare(image,channels) {
  const {width,height,data} = image
  const pixels = new Uint8Array(width*height*channels)
  for (let i=0,j=0; i<data.length; i+=4,j+=channels) {
    if (channels===1) pixels[j] = (77*data[i]+150*data[i+1]+29*data[i+2]+128)>>8
    else {
      pixels[j]=data[i]
      pixels[j+1]=data[i+1]
      pixels[j+2]=data[i+2]
      if (channels===4) pixels[j+3]=data[i+3]
    }
  }
  return {width,height,pixels,channels}
}

async function read(file) {
  if (file.size>64*1024*1024) throw Error('limit')
  if (/\.xpxl$/i.test(file.name)) {
    const codec = await native
    const bytes = new Uint8Array(await file.arrayBuffer())
    const start = performance.now()
    const image = codec.decode(bytes,limit*4)
    decodeMs = performance.now()-start
    check(image.width,image.height)
    return expand(image)
  }
  if (/\.(jxl|qoi)$/i.test(file.name)) {
    const codec = /\.jxl$/i.test(file.name) ? await import('./vendor/jxl/dist/index.js') :
      await import('./vendor/qoi/index.js')
    const image=await codec.decode(await file.arrayBuffer())
    check(image.width,image.height)
    return image
  }
  const bitmap = await createImageBitmap(file)
  try {
    const {width,height} = bitmap
    check(width,height)
    if (file.type==='image/png') {
      const png = await import('./vendor/png/index.js')
      const image = await png.decode(await file.arrayBuffer())
      check(image.width,image.height)
      return image
    }
    const ctx = new OffscreenCanvas(width,height).getContext('2d')
    ctx.drawImage(bitmap,0,0)
    return ctx.getImageData(0,0,width,height)
  } finally { bitmap.close() }
}

async function run(key, source, frame) {
  const own = key==='r16' || key==='a16'
  const codec = own ? await native : await import('./vendor/'+key+(key==='jxl'?'/dist':'')+'/index.js')
  const encode = () => own ? codec.encode(source,key) : codec.encode(frame,options[key])
  const decode = packet => own ? codec.decode(packet,source.pixels.length) : codec.decode(packet)
  // Keep first-use WebAssembly initialization outside the measurement.
  await decode(await encode())
  const start = performance.now()
  const packet = await encode()
  const mid = performance.now()
  const restored = await decode(packet)
  const end = performance.now()
  if (restored.width!==frame.width || restored.height!==frame.height ||
      (own && restored.channels!==source.channels)) throw Error('shape')
  const after = own ? expand(restored) : restored
  if (after.data.length!==frame.data.length) throw Error('shape')
  let changed=0
  for (let i=0;i<frame.data.length;i+=4) {
    for (let c=i;c<i+4;c++) {
      if (frame.data[c]!==after.data[c]) { changed++; break }
    }
  }
  const result = {key, size:packet.byteLength, enc:mid-start, dec:end-mid, changed}
  if (changed) result.after = after
  else result.blob = new Blob([packet])
  postMessage({result})
}

self.onmessage = async ({data:{file,channels,binary,decode}}) => {
  try {
    if (binary) {
      if (file.size > (16 << 20) + Number(decode)) throw Error('limit')
      const codec = await native
      const bytes = new Uint8Array(await file.arrayBuffer())
      const start = performance.now()
      const result = codec.file(bytes, decode)
      postMessage({blob:new Blob([result]),ms:performance.now()-start})
      return
    }
    const image = file instanceof ImageData ? file : await read(file)
    const source = prepare(image, channels)
    const frame = expand(source)
    postMessage({frame,raw:source.pixels.length,decodeMs})
    const order = decodeMs==null ? ['r16','a16','png'] : ['png','r16','a16']
    for (const key of [...order,'webp','qoi','jxl']) {
      try { await run(key,source,frame) }
      catch (e) { postMessage({result:{key,error:e.message || 'failed'}}) }
    }
    postMessage({done:true})
  } catch (e) { postMessage({error:e.message || 'failed'}) }
}
