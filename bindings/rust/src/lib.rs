// SPDX-License-Identifier: MIT
//! Owned pixel buffers. Link with the matching native xcmplib.
#[repr(C)]
#[derive(Default)]
struct Info {
    width: u32,
    height: u32,
    channels: u32,
    exif: *const u8,
    exif_size: usize,
    icc: *const u8,
    icc_size: usize,
}
#[link(name = "xcmplib")]
extern "C" {
    fn xcmp_xpxl_bound(info: *const Info) -> usize;
    fn xcmp_xpxl_encode(
        info: *const Info,
        p: *const u8,
        n: usize,
        engine: u32,
        d: *mut u8,
        cap: usize,
    ) -> usize;
    fn xcmp_xpxl_info(p: *const u8, n: usize, info: *mut Info) -> usize;
    fn xcmp_xpxl_decode(p: *const u8, n: usize, d: *mut u8, cap: usize) -> i32;
}
#[derive(Debug, PartialEq, Eq, Default)]
pub struct Image {
    pub width: u32,
    pub height: u32,
    pub channels: u32,
    pub pixels: Vec<u8>,
    pub exif: Vec<u8>,
    pub icc: Vec<u8>,
}
#[derive(Debug)]
pub enum Error {
    Invalid,
    Limit,
}
#[repr(u32)]
pub enum Engine {
    R16 = 1,
    A16 = 2,
}
pub fn encode(im: &Image, engine: Engine) -> Result<Vec<u8>, Error> {
    let info = Info {
        width: im.width,
        height: im.height,
        channels: im.channels,
        exif: im.exif.as_ptr(),
        exif_size: im.exif.len(),
        icc: im.icc.as_ptr(),
        icc_size: im.icc.len(),
    };
    // The image owns every buffer referenced by info until encode returns.
    let cap = unsafe { xcmp_xpxl_bound(&info) };
    if cap == 0 || im.pixels.len() != cap - 26 - im.exif.len() - im.icc.len() {
        return Err(Error::Invalid);
    }
    let mut packet = vec![0; cap];
    let n = unsafe {
        xcmp_xpxl_encode(
            &info,
            im.pixels.as_ptr(),
            im.pixels.len(),
            engine as u32,
            packet.as_mut_ptr(),
            cap,
        )
    };
    if n == 0 {
        return Err(Error::Invalid);
    }
    packet.truncate(n);
    Ok(packet)
}
pub fn decode(packet: &[u8], max_bytes: usize) -> Result<Image, Error> {
    let mut info = Info::default();
    let n = unsafe { xcmp_xpxl_info(packet.as_ptr(), packet.len(), &mut info) };
    if n == 0 {
        return Err(Error::Invalid);
    }
    if n > max_bytes {
        return Err(Error::Limit);
    }
    let mut pixels = vec![0; n];
    if unsafe { xcmp_xpxl_decode(packet.as_ptr(), packet.len(), pixels.as_mut_ptr(), n) } == 0 {
        return Err(Error::Invalid);
    }
    // Native metadata borrows packet, including null pointers on legacy packets.
    let copy = |p: *const u8, n| {
        if n == 0 {
            Vec::new()
        } else {
            unsafe { std::slice::from_raw_parts(p, n) }.to_vec()
        }
    };
    Ok(Image {
        width: info.width,
        height: info.height,
        channels: info.channels,
        pixels,
        exif: copy(info.exif, info.exif_size),
        icc: copy(info.icc, info.icc_size),
    })
}
#[test]
fn packets() {
    for (engine, packet) in [
        (
            Engine::R16,
            include_bytes!("../../fixtures/r16.bin").as_slice(),
        ),
        (
            Engine::A16,
            include_bytes!("../../fixtures/a16.bin").as_slice(),
        ),
    ] {
        let im = decode(packet, 16384).unwrap();
        assert_eq!(im.pixels, [9, 0, 7, 0].repeat(4096));
        assert_eq!(im.exif, b"x\0y");
        assert_eq!(im.icc, b"icc");
        assert!(decode(packet, 1).is_err());
        let mut out = encode(&im, engine).unwrap();
        assert_eq!(decode(&out, 16384).unwrap(), im);
        out[22] ^= 1;
        assert!(decode(&out, 16384).is_err());
    }
}
