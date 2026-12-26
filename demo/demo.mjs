// SPDX-License-Identifier: MIT
const $ = id => document.getElementById(id)
const keys = ['r16','a16','png','webp','qoi','jxl']
const names = ['R16','A16','PNG','WebP','QOI','JPEG XL']
const ext = ['xpxl','xpxl','png','webp','qoi','jxl']
const labels = [...document.querySelectorAll('[data-tr]')].map(node => [node,node.textContent])
let tr = navigator.language.startsWith('tr')
const text = (en, turkish) => tr ? turkish : en
const bytes = n => n ? n.toLocaleString(text('en-US','tr-TR'))+' B' : '—'
const node = (tag, value) => {
  const el = document.createElement(tag)
  el.textContent = value
  return el
}
let jobs=[], inputs=[], active, selected, worker, generation=0, stopped=false, sample='photo'
const urls = new Map()
function link(blob) {
  if (!urls.has(blob)) urls.set(blob,URL.createObjectURL(blob))
  return urls.get(blob)
}
function generate(name) {
  const width=320, height=200
  const image = new ImageData(width,height)
  for (let y=0;y<height;y++) for (let x=0;x<width;x++) {
    const u=Math.floor(x/5)%16, v=Math.floor(y/5)%16
    const d=Math.abs(u-7)+Math.abs(v-7)
    const color = name==='tiles' ? (d>6 ? [26,34,52,255] : d===6 ? [10,16,28,255] :
      u<7 && v<8 ? [255,236,171,255] : u<8 ? [253,155,102,255] : [202,85,73,255]) :
      name==='alpha' ? [255-x/2,100+y/2,x, (88-Math.hypot(x-160,y-100))*9] :
      [x*255/319,y*255/199,(x+y)/2,255]
    image.data.set(color,4*(y*width+x))
  }
  return image
}
function label(job) {
  if (!job.sample) return job.file.name
  if (job.sample==='photo') return 'Coffee · Rachel Michetti (CC0)'
  return document.querySelector('[data-sample="'+job.sample+'"]').textContent
}
function preview(job,result) {
  active=job
  selected=result
  $('filename').textContent = job ? label(job) : '—'
  $('source').textContent = bytes(job?.file.size)
  $('raw').textContent = bytes(job?.raw)
  $('shape').textContent = job?.frame ? job.frame.width+' × '+job.frame.height : ''
  $('output').textContent = result ? names[keys.indexOf(result.key)] : '—'
  $('decoded').hidden=job?.decodeMs==null
  if (!$('decoded').hidden) $('decoded').textContent=text('XPXL decode','XPXL çözme')+' · '+job.decodeMs.toFixed(2)+' ms'
  exportState()
  const frame=job?.frame
  const after=result?.after || frame
  const diff=$('diff').checked
  for (const id of ['original','restored','map']) {
    const canvas=$(id)
    canvas.width=frame?.width || 1
    canvas.height=frame?.height || 1
    canvas.hidden=id==='map' ? !diff : diff
    if (!frame || canvas.hidden) continue
    const ctx=canvas.getContext('2d')
    if (id==='map') {
      ctx.fillStyle='#101216'
      ctx.fillRect(0,0,frame.width,frame.height)
      if (result?.changed) {
        const map=ctx.getImageData(0,0,frame.width,frame.height)
        for(let i=0;i<frame.data.length;i+=4) {
          for(let k=i;k<i+4;k++) if(frame.data[k]!==after.data[k]) {
            map.data.set([255,115,70,255],i)
            break
          }
        }
        ctx.putImageData(map,0,0)
      }
    } else ctx.putImageData(id==='original' ? frame : after,0,0)
  }
  $('line').hidden=$('slide').hidden=diff || !result
  $('output').textContent += diff && result ? ' · Δ '+result.changed : ''
}
function stats(job,r) {
  return {file:job.file.name || job.sample,width:job.frame?.width,height:job.frame?.height,
    channels:job.channels,input_decode_ms:job.decodeMs??null,source_bytes:job.file.size??null,raw_bytes:job.raw,codec:r.key,
    bytes:r.size,raw_ratio:job.raw/r.size,file_savings_pct:job.file.size ? 100*(1-r.size/job.file.size) : null,
    bits_per_pixel:r.size*8/(job.raw/job.channels),encode_ms:r.enc,decode_ms:r.dec,
    encode_MB_s:r.enc ? job.raw/r.enc/1000 : null,decode_MB_s:r.dec ? job.raw/r.dec/1000 : null,
    changed_pixels:r.changed,error:r.error || null}
}
function render() {
  const root=$('results')
  root.replaceChildren()
  const count=jobs.reduce((n,j)=>n+Object.keys(j.results).length,0)
  const good=jobs.reduce((n,j)=>n+Object.values(j.results).filter(r=>r.changed===0).length,0)
  const complete=jobs.every(j=>j.done)
  $('status').textContent = (stopped ? text('Stopped','Durduruldu') : complete ? text('Finished','Tamamlandı') :
    text('Comparing','Karşılaştırılıyor'))+' · '+good+' / '+inputs.length*6+' '+text('pixel checks passed','piksel kontrolü geçti')
  $('stop').hidden=complete || stopped
  $('csv').disabled=$('json').disabled=!count
  for (const job of jobs) {
    if (inputs.length>1 || job.error) root.append(node('h3',label(job)))
    if (job.error) {
      const msg=job.error==='limit' ? text('Image or batch limit exceeded','Görsel veya grup sınırı aşıldı') :
        text('Cannot open as an image. Use Files for raw bytes','Görsel açılamadı. Ham baytlar için Dosya sekmesini kullan')
      root.append(node('p',msg+' · '+job.error))
      continue
    }
    const box=node('div','')
    box.className='table'
    const table=node('table','')
    const head=table.createTHead().insertRow()
    for (const title of [text('Codec','Kodlayıcı'),text('Size','Boyut'),text('Raw / size','Ham / boyut'),
      text('File saved','Tasarruf'),'bpp',text('Encode','Kodlama'),text('Decode','Çözme'),
      'MB/s ↑↓',text('Pixels','Pikseller'),'↓']) head.append(node('th',title))
    const body=table.createTBody()
    const max=Math.max(1,...Object.values(job.results).map(r=>r.size||0))
    keys.forEach((key,i)=>{
      const r=job.results[key]
      const row=body.insertRow()
      const button=node('button',names[i])
      row.insertCell().append(button)
      button.disabled=!r?.size
      if (!r?.size) {
        const td=row.insertCell()
        td.colSpan=9
        td.textContent=r?.error || (stopped ? '—' : '…')
        return
      }
      if(job===active && selected===r) row.className='selected'
      row.onclick=e=>{
        if(e.target.tagName==='A') return
        preview(job,r)
        document.querySelectorAll('.selected').forEach(el=>el.classList.remove('selected'))
        row.className='selected'
      }
      const metrics=stats(job,r)
      const bar=node('span','')
      bar.className='bar'
      bar.style.width=(64*r.size/max)+'px'
      row.insertCell().append(bar,bytes(r.size))
      for (const value of [metrics.raw_ratio.toFixed(2)+'×',
          metrics.file_savings_pct==null ? '—' : metrics.file_savings_pct.toFixed(1)+'%',
          metrics.bits_per_pixel.toFixed(2),r.enc.toFixed(2)+' ms',r.dec.toFixed(2)+' ms',
          [metrics.encode_MB_s,metrics.decode_MB_s].map(n=>n?.toFixed(1)??'—').join(' / ')]) row.insertCell().textContent=value
      const match=row.insertCell()
      match.textContent=r.changed ? 'Δ '+r.changed : '✓'
      match.className=r.changed ? 'bad' : 'ok'
      const cell=row.insertCell()
      if(r.blob) {
        const a=node('a','↓')
        a.href=link(r.blob)
        a.download=(job.file.name||job.sample)+'-'+key+'.'+ext[i]
        a.title=text('Download ','İndir ')+names[i]
        cell.append(a)
      }
    })
    box.append(table)
    root.append(box)
  }
}
function stop() {
  generation++
  worker?.terminate()
  stopped=true
  render()
}
async function start(files, name) {
  if (!files.length && !name) return
  if (files.length>12) return alert(text('Choose up to 12 files','En fazla 12 dosya seç'))
  const id=++generation
  worker?.terminate()
  urls.forEach(url=>URL.revokeObjectURL(url))
  urls.clear()
  stopped=false
  sample=name
  inputs=name ? [name] : files
  document.querySelectorAll('[data-sample]').forEach(b=>b.classList.toggle('active',b.dataset.sample===name))
  jobs=inputs.map(file=>({file,sample:name,channels:+$('mode').value,results:{}}))
  preview()
  render()
  let total=0
  for(const job of jobs) {
    try {
      if(name==='photo') {
        const res=await fetch('./coffee.png')
        if (!res.ok) throw Error('coffee.png')
        job.file=new File([await res.blob()],'coffee.png',{type:'image/png'})
      } else if(name) job.file=generate(name)
      if(id!==generation)return
      await new Promise((resolve,reject)=>{
        worker=new Worker('./worker.mjs',{type:'module'})
        worker.onerror=e=>reject(Error(e.message||'Worker'))
        worker.onmessage=({data})=>{
          if(id!==generation)return
          if(data.error) return reject(Error(data.error))
          if(data.frame) {
            const count=data.frame.width*data.frame.height
            if(total+count>12000000) return reject(Error('limit'))
            total+=count
            Object.assign(job,data)
            if(!active) preview(job)
          }
          if(data.result) {
            const r=data.result
            job.results[r.key]=r
            if(active===job && !selected && r.size) preview(job,r)
            else if(active===job) exportState()
          }
          if(data.done) resolve()
          render()
        }
        worker.postMessage({file:job.file,channels:job.channels})
      })
    } catch(e) { job.error=e.message }
    if(id!==generation)return
    worker?.terminate()
    job.done=true
    render()
  }
}
function language() {
  document.documentElement.lang=tr?'tr':'en'
  $('lang').textContent=tr?'EN':'TR'
  for (const [el,en] of labels) el.textContent=tr?el.dataset.tr:en
  $('notice').hidden=$('mode').value==='4'
  $('notice').textContent=text('Transparency removed','Saydamlık kaldırılır')
  preview(active,selected)
  render()
}
$('lang').onclick=()=>{tr=!tr;language()}
$('mode').onchange=()=>{language();start(inputs,sample)}
$('stop').onclick=stop
$('slide').oninput=()=>{
  $('restored').style.clipPath='inset(0 0 0 '+$('slide').value+'%)'
  $('line').style.left=$('slide').value+'%'
}
$('slide').oninput()
$('diff').onchange=()=>preview(active,selected)
$('decode').onclick=()=>$('packet').click()
$('packet').onchange=e=>{
  if (!e.target.files.length) return
  $('mode').value='4'
  language()
  start([...e.target.files])
  e.target.value=''
}
$('choose').onclick=()=>$('files').click()
$('files').onchange=e=>{start([...e.target.files]);e.target.value=''}
document.ondragover=e=>{e.preventDefault();document.body.classList.add('over')}
document.ondragleave=()=>document.body.classList.remove('over')
document.ondrop=e=>{e.preventDefault();document.body.classList.remove('over');dropFiles([...e.dataTransfer.files])}
document.querySelectorAll('[data-sample]').forEach(b=>b.onclick=()=>start([],b.dataset.sample))
for(const format of ['csv','json']) $(format).onclick=()=>{
  const rows=jobs.flatMap(j=>Object.values(j.results).map(r=>stats(j,r)))
  const quote=value=>{
    let v=String(value??'')
    if(typeof value==='string' && /^[\s=+@-]/.test(v)) v="'"+v
    return '"'+v.replaceAll('"','""')+'"'
  }
  const content=format==='json'?JSON.stringify(rows,null,2):
    [Object.keys(rows[0]).join(','),...rows.map(row=>Object.values(row).map(quote).join(','))].join('\r\n')
  const a=node('a','')
  a.href=link(new Blob([content],{type:format==='csv'?'text/csv':'application/json'}))
  a.download='xcmplib.'+format
  a.click()
}
$('a').oninput=$('b').oninput=()=>{
  const a=+$('a').value,b=+$('b').value,n=(a<<8)|b
  $('math').textContent='('+a+' × 256 + '+b+') = '+n+' = '+(n>>4)+' × 16 + '+(n&15)
}
$('a').oninput()

// Windows BITMAPV4HEADER with explicit RGBA masks and top-down rows.
function bmp({width,height,data}) {
  const bytes=new Uint8Array(122+data.length)
  const h=new DataView(bytes.buffer)
  bytes.set([66,77])
  for(const [offset,value] of [[2,bytes.length],[10,122],[14,108],[18,width],[22,-height],
      [26,0x200001],[30,3],[34,data.length],[54,0xff0000],[58,0xff00],[62,255],
      [66,0xff000000],[70,0x73524742]]) h.setUint32(offset,value,true)
  for(let i=0;i<data.length;i+=4) {
    bytes[i+122]=data[i+2]
    bytes[i+123]=data[i+1]
    bytes[i+124]=data[i]
    bytes[i+125]=data[i+3]
  }
  return new Blob([bytes],{type:'image/bmp'})
}
function exportState() {
  const key=$('format').value
  const error=active?.results[key]?.error || active?.results[key]?.changed
  $('png').hidden=!active?.frame
  $('png').disabled=!['bmp','jpg'].includes(key) && !active?.results[key]?.blob
  $('saveNote').hidden=!error && key!=='jpg'
  $('saveNote').textContent=error ? text('No verified output','Doğrulanmış çıktı yok') :
    text('JPEG uses a white background.','JPEG için beyaz arka plan kullanılır.')
}
$('format').onchange=exportState
$('png').onclick=async()=>{
  const key=$('format').value
  const job=active
  let blob=job.results[key]?.blob
  if(key==='bmp') blob=bmp(job.frame)
  if(key==='jpg') {
    const canvas=document.createElement('canvas')
    canvas.width=job.frame.width
    canvas.height=job.frame.height
    const ctx=canvas.getContext('2d')
    ctx.putImageData(job.frame,0,0)
    ctx.globalCompositeOperation='destination-over'
    ctx.fillStyle='#fff'
    ctx.fillRect(0,0,canvas.width,canvas.height)
    blob=await new Promise(resolve=>canvas.toBlob(resolve,'image/jpeg',0.95))
  }
  if(!blob || active!==job) return
  const a=node('a','')
  a.download=(job.file.name?.replace(/\.[^.]+$/,'') || job.sample || 'pixels')+'.'+key
  a.href=URL.createObjectURL(blob)
  a.click()
  setTimeout(()=>URL.revokeObjectURL(a.href),30000)
}

let fileWorker,decodeFile=false,fileUrl
function fileMode(enabled) {
  $('filetool').hidden=!enabled
  $('imagetool').hidden=enabled
  $('binary').classList.toggle('active',enabled)
  $('images').classList.toggle('active',!enabled)
}
$('images').onclick=()=>fileMode(false)
$('binary').onclick=()=>fileMode(true)
function dropFiles(files) {
  if (!files.length) return
  if (!$('filetool').hidden) return processFile(files[0],false)
  if (files.length===1 && !files[0].type.startsWith('image/') && !/\.(png|gif|jpe?g|webp|bmp|avif|xpxl|jxl|qoi)$/i.test(files[0].name)) {
    fileMode(true)
    processFile(files[0],/\.cmt$/i.test(files[0].name))
  } else start(files)
}
for(const name of ['pack','unpack']) $(name).onclick=()=>{
  decodeFile=name==='unpack'
  $('anyfile').click()
}
$('anyfile').onchange=e=>{
  if(e.target.files.length) processFile(e.target.files[0],decodeFile)
  e.target.value=''
}
function cancelFile() {
  fileWorker?.terminate()
  fileWorker=null
  if(fileUrl) URL.revokeObjectURL(fileUrl)
  $('cancel').hidden=$('download').hidden=true
  $('progress').textContent=''
}
$('cancel').onclick=cancelFile
function processFile(file,decode) {
  cancelFile()
  $('cancel').hidden=false
  $('progress').textContent=file.name+' · '+text('Processing…','İşleniyor…')
  const task=new Worker('./worker.mjs',{type:'module'})
  fileWorker=task
  task.onerror=()=>finish({error:'worker'})
  task.onmessage=({data})=>finish(data)
  task.postMessage({binary:true,file,decode})
  function finish({error,blob,ms}) {
    if(task!==fileWorker) return
    task.terminate()
    $('cancel').hidden=true
    if(error) {
      $('progress').textContent=error==='limit' ? text('16 MiB limit exceeded','16 MiB sınırı aşıldı') :
        text('File could not be processed','Dosya işlenemedi')
      return
    }
    fileUrl=URL.createObjectURL(blob)
    $('download').href=fileUrl
    $('download').download=decode ? (file.name.replace(/\.cmt$/i,'') || 'output.bin') : file.name+'.cmt'
    $('download').hidden=false
    $('progress').textContent=file.name+' · '+file.size+' B → '+blob.size+' B · '+ms.toFixed(1)+' ms'
  }
}
language()
start([],'photo')
