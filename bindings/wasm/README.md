# WebAssembly

Use GNU Make 4.3+, Emscripten (tested with 7.0.5) and Node.js. Activate
the SDK in the current shell and run from the project root. The first
build downloads Emscripten's zlib port.

```sh
make -C bindings/wasm -j4 test
```

Serve index.mjs alongside dist/codec.mjs and dist/codec.wasm. Use
application/wasm for the binary and a JavaScript MIME type for both modules.
The same interface works in a module worker and Node.js.

```js
import { createCodec } from './index.mjs'
const codec = await createCodec()
const image = {width: 1, height: 1, channels: 4, pixels: Uint8Array.of(9, 0, 7, 0)}
const packet = codec.encode(image, 'r16')
const restored = codec.decode(packet, 1024)
```

Use Uint8Array for pixels, EXIF and ICC. The optional second encode argument
selects r16 or a16. The optional decode limit counts pixel bytes. Native
workspace, metadata and heap copies require additional memory. Use small,
trusted images. Calls are synchronous. This single-threaded wasm32 build
requires WebAssembly exception handling. It needs no shared memory or server
upload. The standard XPXL format and original band layout are preserved.
