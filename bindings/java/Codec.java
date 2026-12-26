// SPDX-License-Identifier: MIT
package xcmp;

import java.util.Objects;

public final class Codec {
    static { System.loadLibrary("xcmpjni"); }
    private Codec() {}
    public enum Engine { R16, A16 }
    public record Image(int width, int height, int channels, byte[] pixels, byte[] exif, byte[] icc) {
        public Image {
            Objects.requireNonNull(pixels);
            Objects.requireNonNull(exif);
            Objects.requireNonNull(icc);
            if (width < 1 || width > 65535 || height < 1 || height > 65535 ||
                (channels != 1 && channels != 3 && channels != 4) ||
                (long) width * height * channels != pixels.length ||
                pixels.length > (512 << 20) || (long) exif.length + icc.length > (16 << 20))
                throw new IllegalArgumentException("Invalid image");
        }
    }
    public static byte[] encode(Image im, Engine engine) {
        return pack(im.width(), im.height(), im.channels(), im.pixels(), im.exif(), im.icc(),
                    Objects.requireNonNull(engine) == Engine.R16 ? 1 : 2);
    }
    public static Image decode(byte[] packet, int limit) {
        if (packet.length < 15 || packet.length > (272 << 20) + 26 || limit < 1)
            throw new IllegalArgumentException("Invalid packet or limit");
        return unpack(packet, limit);
    }
    private static native byte[] pack(int width, int height, int channels, byte[] pixels,
                                      byte[] exif, byte[] icc, int engine);
    private static native Image unpack(byte[] packet, int limit);
}
