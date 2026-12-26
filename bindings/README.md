# Calling XPXL from Linux applications

All bindings call the same native C API in-process. Start in the repository
root. The following commands install into a local staging directory.

```sh
make -j4
make install PREFIX="$PWD/build/stage"
export PKG_CONFIG_PATH="$PWD/build/stage/lib/pkgconfig"
export LD_LIBRARY_PATH="$PWD/build/stage/lib${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
```

Use tightly packed 8-bit grayscale, RGB or RGBA pixels. EXIF and ICC are
optional opaque byte arrays. Returned metadata is copied. All calls are
synchronous. Supply a smaller decoded pixel limit when appropriate. That
limit excludes metadata, workspace and copies. Use trusted inputs and keep
originals while XPXL is experimental.

## Go

Install Go 1.20+, pkg-config and a C compiler. Test with
`(cd bindings/go && go test ./...)`. For local development, add a replace
directive in the consuming module pointing to the absolute checkout path.
The module path is provisional until publication.

```go
import xcmp "github.com/Xolmir/XCMPLib/bindings/go"

func roundTrip() (xcmp.Image, error) {
    im := xcmp.Image{Width: 1, Height: 1, Channels: 3, Pixels: []byte{9, 0, 7}}
    p, err := xcmp.Encode(im)
    if err != nil { return xcmp.Image{}, err }
    return xcmp.DecodeLimit(p, 1024)
}
```

Use EncodeWith and the A16 constant to select A16.

## Node.js and TypeScript

Run `make -C bindings/node` with pkg-config and Node development headers.
Set NODE_INCLUDE to the directory containing node_api.h if necessary.
Run `node bindings/node/test.js` from the root.

```js
const { encode, decode } = require('./bindings/node')
const packet = encode({width: 1, height: 1, channels: 3, pixels: Buffer.from([9, 0, 7])})
console.log(decode(packet, 1024))
```

Use a second argument of 'a16' for encoding with A16. TypeScript consumers
need @types/node. See [example.ts](node/example.ts) and [declarations](node/index.d.ts).
Build the addon locally for the target machine. Use a worker thread for
large images in a latency-sensitive application.

## C#

Reference [Xcmp.csproj](dotnet/Xcmp/Xcmp.csproj) from a .NET application.
The wrapper targets .NET Standard 2.1. Run the tests with a current .NET SDK
using `dotnet run --project bindings/dotnet/Tests`. Keep libxcmplib.so on
the runtime loader path.

```csharp
using Xcmp;
var im = new Image(1, 1, 3, new byte[] {9, 0, 7});
byte[] packet = Codec.Encode(im, Engine.R16);
Image decoded = Codec.Decode(packet, maxBytes: 1024);
```

## Python

See [wheel installation and API](python/README.md). Build both distribution
formats with `uv build bindings/python`. The wheel requires a compatible
native shared library.

## Integration tests

Run `bindings/check.sh` from a Make checkout with the above toolchains and
Python 3.10+. It stages a temporary native install, runs all four binding
suites against [fixed packets](fixtures/README.md), and removes the stage.
The source packages have not been published to registries.

## Rust, Java and Zig

Run `bindings/check-extra.sh` from the project root with Cargo, Zig 0.13.0,
JDK 17 and a C++17 compiler. This builds the Linux JNI library in build/java,
checks both codecs against fixed packets and tests the three source bindings.
Set JAVA_HOME for a non-default JDK. Set LD_LIBRARY_PATH to the directory
containing libxcmplib.so.

- [Rust](rust/src/lib.rs) takes a borrowed Image and returns an owned Vec.
  Add a Cargo path dependency on bindings/rust and pass the native directory
  through `RUSTFLAGS="-L native=$PWD"` for a local Make build.
  Use `xcmplib::encode(&image, xcmplib::Engine::R16)?` and
  `xcmplib::decode(&packet, 1 << 20)?`.
- [Java](java/Codec.java) uses package xcmp. Add build/java to the classpath
  and start with `-Djava.library.path=build/java`. Use
  `Codec.encode(image, Codec.Engine.R16)` and `Codec.decode(packet, 1048576)`.
- [Zig](zig/xcmp.zig) imports the C header. Link with `-Iinclude -L. -lxcmplib -lc`.
  Call `try xcmp.encode(allocator, image, .r16)` and
  `try xcmp.decode(allocator, packet, 1048576)`. Free the encoded slice with
  the allocator and call deinit on decoded images.

All three operate on 8-bit XPXL and copy decoded metadata.
