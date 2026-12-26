// SPDX-License-Identifier: MIT
const std = @import("std");
const c = @cImport(@cInclude("xcmplib.h"));
const Allocator = std.mem.Allocator;
pub const Engine = enum(c_uint) { r16 = 1, a16 = 2 };
pub const Image = struct {
    width: u32,
    height: u32,
    channels: u32,
    pixels: []const u8,
    exif: []const u8 = &.{},
    icc: []const u8 = &.{},

    /// Only call on an image returned by decode.
    pub fn deinit(self: Image, allocator: Allocator) void {
        allocator.free(self.pixels);
        allocator.free(self.exif);
        allocator.free(self.icc);
    }
};

pub fn encode(a: Allocator, im: Image, engine: Engine) ![]u8 {
    const info = c.xcmp_image{ .width = im.width, .height = im.height, .channels = im.channels, .exif = im.exif.ptr, .exif_size = im.exif.len, .icc = im.icc.ptr, .icc_size = im.icc.len };
    const cap = c.xcmp_xpxl_bound(&info);
    if (cap == 0 or im.pixels.len != cap - 26 - im.exif.len - im.icc.len) return error.Invalid;
    const out = try a.alloc(u8, cap);
    errdefer a.free(out);
    const n = c.xcmp_xpxl_encode(&info, im.pixels.ptr, im.pixels.len, @intFromEnum(engine), out.ptr, cap);
    if (n == 0) return error.Invalid;
    return try a.realloc(out, n);
}

pub fn decode(a: Allocator, packet: []const u8, limit: usize) !Image {
    var im: c.xcmp_image = undefined;
    const n = c.xcmp_xpxl_info(packet.ptr, packet.len, &im);
    if (n == 0) return error.Invalid;
    if (n > limit) return error.Limit;
    const pixels = try a.alloc(u8, n);
    errdefer a.free(pixels);
    if (c.xcmp_xpxl_decode(packet.ptr, packet.len, pixels.ptr, n) == 0) return error.Invalid;
    const exif = try a.dupe(u8, if (im.exif_size == 0) &.{} else im.exif[0..im.exif_size]);
    errdefer a.free(exif);
    const icc = try a.dupe(u8, if (im.icc_size == 0) &.{} else im.icc[0..im.icc_size]);
    return .{ .width = im.width, .height = im.height, .channels = im.channels, .pixels = pixels, .exif = exif, .icc = icc };
}

test "R16 and A16" {
    const a = std.testing.allocator;
    for ([_]Engine{ .r16, .a16 }) |engine| {
        const path = if (engine == .r16) "bindings/fixtures/r16.bin" else "bindings/fixtures/a16.bin";
        const packet = try std.fs.cwd().readFileAlloc(a, path, 1024);
        defer a.free(packet);
        try std.testing.expectError(error.Limit, decode(a, packet, 1));
        const im = try decode(a, packet, 16384);
        defer im.deinit(a);
        try std.testing.expectEqualSlices(u8, "x\x00y", im.exif);
        try std.testing.expectEqualSlices(u8, "icc", im.icc);
        try std.testing.expectEqualSlices(u8, &([_]u8{ 9, 0, 7, 0 } ** 4096), im.pixels);
        const out = try encode(a, im, engine);
        defer a.free(out);
        const restored = try decode(a, out, 16384);
        defer restored.deinit(a);
        try std.testing.expectEqualSlices(u8, im.pixels, restored.pixels);
        out[22] ^= 1;
        try std.testing.expectError(error.Invalid, decode(a, out, 16384));
    }
}
