// SPDX-License-Identifier: MIT
import {cpSync, rmSync, readFileSync, writeFileSync} from 'node:fs'
const out = '../build/site/vendor'
rmSync(out,{recursive:true,force:true})
cpSync('node_modules/@dusrel/image-jxl',out+'/jxl',{recursive:true})
for (const name of ['webp','png','qoi']) {
  const dest = out + '/' + name
  cpSync('node_modules/@jsquash/' + name, dest, {
    recursive:true, filter:path => !/\.(ts|md|json)$/.test(path)
  })
  // Module workers cannot use the document's import map.
  const file = dest + '/encode.js'
  const src = readFileSync(file,'utf8')
  if (src.includes("'wasm-feature-detect'")) {
    writeFileSync(file, '// Local dependency path for XCMPLib.\n' +
      src.replace("'wasm-feature-detect'", "'../features.js'"))
  }
}
cpSync('node_modules/wasm-feature-detect/dist/esm/index.js', out+'/features.js')
cpSync('node_modules/wasm-feature-detect/LICENSE', out+'/LICENSE')
cpSync('licenses',out+'/licenses',{recursive:true})
