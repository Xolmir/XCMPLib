// SPDX-License-Identifier: MIT
using System;
using System.IO;
using System.Runtime.InteropServices;

namespace Xcmp
{
    public enum Engine : uint { R16 = 1, A16 = 2 }

    public sealed class Image
    {
        public uint Width { get; }
        public uint Height { get; }
        public uint Channels { get; }
        public byte[] Pixels { get; }
        public byte[] Exif { get; }
        public byte[] Icc { get; }

        public Image(uint width, uint height, uint channels, byte[] pixels,
                     byte[]? exif = null, byte[]? icc = null)
        {
            Width = width;
            Height = height;
            Channels = channels;
            Pixels = pixels ?? throw new ArgumentNullException(nameof(pixels));
            Exif = exif ?? Array.Empty<byte>();
            Icc = icc ?? Array.Empty<byte>();
        }
    }

    public static unsafe class Codec
    {
        [StructLayout(LayoutKind.Sequential)]
        private struct Info
        {
            internal uint Width, Height, Channels;
            internal byte* Exif;
            internal UIntPtr ExifSize;
            internal byte* Icc;
            internal UIntPtr IccSize;
        }

        [DllImport("xcmplib", CallingConvention = CallingConvention.Cdecl)]
        private static extern UIntPtr xcmp_xpxl_bound(ref Info image);
        [DllImport("xcmplib", CallingConvention = CallingConvention.Cdecl)]
        private static extern UIntPtr xcmp_xpxl_encode(ref Info image, byte* pixels,
            UIntPtr length, Engine engine, byte* dst, UIntPtr capacity);
        [DllImport("xcmplib", CallingConvention = CallingConvention.Cdecl)]
        private static extern UIntPtr xcmp_xpxl_info(byte* data, UIntPtr length, out Info image);
        [DllImport("xcmplib", CallingConvention = CallingConvention.Cdecl)]
        private static extern int xcmp_xpxl_decode(byte* data, UIntPtr length, byte* dst, UIntPtr capacity);

        public static byte[] Encode(Image image, Engine engine = Engine.R16)
        {
            fixed (byte* pixels = image.Pixels, exif = image.Exif, icc = image.Icc)
            {
                var info = new Info {
                    Width = image.Width, Height = image.Height, Channels = image.Channels,
                    Exif = exif, ExifSize = (UIntPtr)image.Exif.Length,
                    Icc = icc, IccSize = (UIntPtr)image.Icc.Length
                };
                var cap = xcmp_xpxl_bound(ref info);
                if (cap == UIntPtr.Zero || image.Pixels.Length != (long)info.Width * info.Height * info.Channels)
                    throw new ArgumentException("Invalid image");
                var packet = new byte[cap.ToUInt32()];
                fixed (byte* dst = packet)
                {
                    var n = xcmp_xpxl_encode(ref info, pixels, (UIntPtr)image.Pixels.Length, engine, dst, cap);
                    if (n == UIntPtr.Zero) throw new InvalidDataException("Encoding failed");
                    return packet.AsSpan(0, (int)n.ToUInt32()).ToArray();
                }
            }
        }

        public static Image Decode(byte[] packet, int maxBytes = 512 << 20)
        {
            fixed (byte* src = packet)
            {
                var len = (UIntPtr)packet.Length;
                var n = xcmp_xpxl_info(src, len, out Info info);
                if (n == UIntPtr.Zero || n.ToUInt32() > maxBytes)
                    throw new InvalidDataException("Invalid or oversized XPXL packet");
                var pixels = new byte[n.ToUInt32()];
                fixed (byte* dst = pixels)
                    if (xcmp_xpxl_decode(src, len, dst, n) == 0)
                        throw new InvalidDataException("Decoding failed");
                return new Image(info.Width, info.Height, info.Channels, pixels,
                    new ReadOnlySpan<byte>(info.Exif, (int)info.ExifSize.ToUInt32()).ToArray(),
                    new ReadOnlySpan<byte>(info.Icc, (int)info.IccSize.ToUInt32()).ToArray());
            }
        }
    }
}
