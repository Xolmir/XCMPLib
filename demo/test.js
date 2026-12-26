// SPDX-License-Identifier: MIT
import assert from 'node:assert/strict'
import {chromium} from 'playwright-core'
import {readFile} from 'node:fs/promises'
import {fileURLToPath} from 'node:url'

const browser = await chromium.launch({executablePath:process.env.CHROME_PATH || undefined})
try {
  const page = await browser.newPage({locale:'en-US'})
  const errors = []
  page.on('pageerror', error=>errors.push(error.message))
  const root = new URL('../build/site/',import.meta.url)
  const types = {html:'text/html',css:'text/css',js:'text/javascript',mjs:'text/javascript',
    wasm:'application/wasm',png:'image/png'}
  await page.route('**/*',route=>{
    const url = new URL(route.request().url())
    assert.equal(url.origin,'https://demo.test')
    const path = fileURLToPath(new URL(url.pathname.slice(1),root))
    return route.fulfill({path,contentType:types[path.split('.').pop()]})
  })
  await page.goto('https://demo.test/index.html')
  async function verify(count=6) {
    await page.waitForFunction(()=>document.querySelector('#status').textContent.startsWith('Finished'))
    assert.equal(await page.locator('td.ok').count(),count,await page.locator('body').innerText())
  }
  async function download(selector) {
    const saved=page.waitForEvent('download')
    await page.click(selector)
    return readFile(await (await saved).path())
  }
  await verify()
  const image = await download('#png')
  for (const i of [0,1]) {
    const packet=await download('tbody tr:nth-child('+(i+1)+') a')
    assert.equal(packet.subarray(0,4).toString(),'CPI2')
    await page.setInputFiles('#packet',{name:'test.xpxl',mimeType:'application/octet-stream',buffer:packet})
    await verify()
    assert.deepEqual(await download('#png'),image)
    assert.ok(await page.isVisible('#decoded'))
  }
  for(const key of ['alpha','tiles','gradient']) {
    await page.click('[data-sample='+key+']')
    await verify()
  }
  await page.check('#diff')
  assert.ok(await page.isVisible('#map'))
  await page.uncheck('#diff')
  const input={name:'sample.png',mimeType:'image/png',buffer:image}
  await page.setInputFiles('#files',[input,{...input,name:'second.png'}])
  await verify(12)
  for(const channels of ['1','3']) {
    await page.selectOption('#mode',channels)
    await verify(12)
  }
  assert.equal(JSON.parse(await download('#json')).length,12)
  assert.equal((await download('#csv')).toString().split('\r\n').length,13)
  await page.setInputFiles('#packet',{name:'bad.xpxl',mimeType:'application/octet-stream',buffer:Buffer.from('CPI2')})
  await page.waitForSelector('#results p')
  assert.equal(await page.isVisible('#png'),false)
  await page.click('#lang')
  await page.setViewportSize({width:375,height:812})
  assert.equal(await page.evaluate(()=>document.documentElement.lang),'tr')
  assert.equal(await page.evaluate(()=>document.documentElement.scrollWidth),375)
  assert.deepEqual(errors,[])
  console.log('Six codecs, both XPXL decoders, PNG exports, batch reports and malformed input passed')
} finally {
  await browser.close()
}
