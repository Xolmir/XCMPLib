// SPDX-License-Identifier: MIT
import xcmp.Codec;
import java.nio.file.*;
import java.util.Arrays;
import java.util.Locale;

class Test {
    static void reject(byte[] packet, int max) {
        try { Codec.decode(packet, max); }
        catch (IllegalArgumentException ok) { return; }
        throw new AssertionError();
    }
    public static void main(String[] args) throws Exception {
        for (var engine : Codec.Engine.values()) {
            String name = engine.name().toLowerCase(Locale.ROOT);
            var packet = Files.readAllBytes(Path.of("bindings/fixtures/" + name + ".bin"));
            reject(packet, 1);
            var image = Codec.decode(packet, 16384);
            assert image.width() == 64 && image.height() == 64 && image.channels() == 4;
            assert Arrays.equals(image.exif(), new byte[]{120, 0, 121});
            assert Arrays.equals(image.icc(), new byte[]{105, 99, 99});
            var encoded = Codec.encode(image, engine);
            var restored = Codec.decode(encoded, 16384);
            assert Arrays.equals(image.pixels(), restored.pixels());
            encoded[22] ^= 1;
            reject(encoded, 16384);
        }
    }
}
