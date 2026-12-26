const el = id => document.getElementById(id)
const canvas = document.querySelector('canvas')
const ctx = canvas.getContext('2d', {willReadFrequently:true})
let worker, generation = 0, current
const bytes = n => n.toLocaleString('en-US') + ' B'
async function openImage(file) {
  const id = ++generation
  current = file
  worker?.terminate()
  if (!el('save').hidden) URL.revokeObjectURL(el('save').href)
  el('save').hidden = true
  for (const key of ['size','ratio','enc','dec','raw','label']) el(key).textContent = '—'
  el('status').textContent = 'Reading image…'
  canvas.width = 1
  try {
    const blob = file || await (await fetch('./coffee.png')).blob()
    if (!['image/png','image/jpeg','image/webp'].includes(blob.type)) throw Error('Choose a PNG, JPEG or WebP.')
    const image = await createImageBitmap(blob)
    try {
      if (id !== generation) return
      if (image.width * image.height > 8000000 || Math.max(image.width,image.height)>16384)
        throw Error('Choose a smaller image (8 MP, up to 16,384 px per side).')
      canvas.width = image.width
      canvas.height = image.height
      ctx.drawImage(image, 0, 0)
    } finally { image.close() }
    const {width,height} = canvas
    const pixels = new Uint8Array(ctx.getImageData(0,0,width,height).data.buffer)
    const length = pixels.length
    el('label').textContent = (file?.name || 'Coffee · Rachel Michetti, CC0') + ' · ' + width + ' × ' + height
    el('raw').textContent = bytes(length)
    el('status').textContent = 'Encoding and checking pixels…'
    worker = new Worker('./worker.mjs', {type:'module'})
    worker.onerror = () => { if (id === generation) el('status').textContent = 'Could not start WebAssembly.' }
    worker.onmessage = ({data}) => {
      if (id !== generation) return
      worker.terminate()
      if (data.error) { el('status').textContent = data.error; return }
      el('size').textContent = bytes(data.packet.length)
      el('ratio').textContent = (length/data.packet.length).toFixed(2) + '×'
      for (const key of ['enc','dec']) el(key).textContent = data[key].toFixed(2)+' ms'
      el('save').href = URL.createObjectURL(new Blob([data.packet]))
      el('save').hidden = false
      el('status').textContent = '✓ Every pixel matched'
    }
    worker.postMessage({width,height,channels:4,pixels,engine:el('engine').value},[pixels.buffer])
  } catch (e) {
    if (id === generation) el('status').textContent = e.message
  }
}
el('choose').onclick = () => el('file').click()
el('file').onchange = e => { if (e.target.files[0]) openImage(e.target.files[0]); e.target.value = '' }
el('sample').onclick = () => openImage()
el('engine').onchange = () => openImage(current)
document.ondragover = e => { e.preventDefault(); el('drop').classList.add('over') }
document.ondragleave = () => el('drop').classList.remove('over')
document.ondrop = e => {
  e.preventDefault()
  el('drop').classList.remove('over')
  if (e.dataTransfer.files[0]) openImage(e.dataTransfer.files[0])
}
openImage()
