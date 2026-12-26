// SPDX-License-Identifier: MIT
using System;
using System.IO;
using System.Linq;
using Xcmp;

void Reject(Action test)
{
    try { test(); }
    catch (InvalidDataException) { return; }
    throw new Exception("Expected invalid data");
}

var image = new Image(64, 64, 4, Enumerable.Repeat(new byte[]{9,0,7,0}, 4096).SelectMany(x => x).ToArray(),
                      new byte[]{120,0,121}, new byte[]{105,99,99});
foreach (var engine in new[]{Engine.R16, Engine.A16})
{
    var file = Path.Combine(AppContext.BaseDirectory, engine.ToString().ToLowerInvariant() + ".bin");
    foreach (var packet in new[]{File.ReadAllBytes(file), Codec.Encode(image, engine)})
    {
        Reject(() => Codec.Decode(packet, 10));
        var decoded = Codec.Decode(packet);
        packet[22] ^= 1;
        Reject(() => Codec.Decode(packet));
        if (decoded.Width != 64 || decoded.Height != 64 || decoded.Channels != 4 ||
            !decoded.Pixels.SequenceEqual(image.Pixels) || !decoded.Exif.SequenceEqual(image.Exif) ||
            !decoded.Icc.SequenceEqual(image.Icc)) throw new Exception("Image mismatch");
    }
}
Reject(() => Codec.Decode(Array.Empty<byte>()));
