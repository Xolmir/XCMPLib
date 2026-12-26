// SPDX-License-Identifier: MIT
// Package xcmp encodes and decodes interleaved 8-bit XPXL images.
package xcmp

/*
#cgo pkg-config: xcmplib
#include <stdlib.h>
#include <xcmplib.h>
*/
import "C"
import (
	"errors"
	"unsafe"
)

type Image struct {
	Width, Height, Channels int
	Pixels, EXIF, ICC       []byte
}
type Engine uint32

const (
	R16       Engine = C.XCMP_R16
	A16       Engine = C.XCMP_A16
	MaxPixels        = C.XCMP_MAX_PIXELS_BYTES
)

var ErrInvalid = errors.New("xcmp: invalid image, packet or size limit")

// Encode uses R16 by default.
func Encode(im Image) ([]byte, error) { return EncodeWith(im, R16) }

func EncodeWith(im Image, engine Engine) ([]byte, error) {
	if im.Width < 1 || im.Width > 65535 || im.Height < 1 || im.Height > 65535 ||
		(im.Channels != 1 && im.Channels != 3 && im.Channels != 4) ||
		int64(im.Width)*int64(im.Height)*int64(im.Channels) != int64(len(im.Pixels)) ||
		len(im.Pixels) > MaxPixels || len(im.EXIF) > C.XCMP_MAX_METADATA_BYTES-len(im.ICC) {
		return nil, ErrInvalid
	}
	ex := C.CBytes(im.EXIF)
	defer C.free(ex)
	ic := C.CBytes(im.ICC)
	defer C.free(ic)
	info := C.xcmp_image{width: C.uint(im.Width), height: C.uint(im.Height), channels: C.uint(im.Channels),
		exif: (*C.uint8_t)(ex), exif_size: C.size_t(len(im.EXIF)), icc: (*C.uint8_t)(ic), icc_size: C.size_t(len(im.ICC))}
	cap := C.xcmp_xpxl_bound(&info)
	if cap == 0 {
		return nil, ErrInvalid
	}
	dst := make([]byte, cap)
	n := C.xcmp_xpxl_encode(&info, (*C.uint8_t)(&im.Pixels[0]), C.size_t(len(im.Pixels)), C.uint(engine), (*C.uint8_t)(&dst[0]), cap)
	if n == 0 {
		return nil, ErrInvalid
	}
	return dst[:n:n], nil
}

func Decode(packet []byte) (Image, error) { return DecodeLimit(packet, MaxPixels) }

// DecodeLimit bounds decoded pixel bytes. Returned slices own their storage.
func DecodeLimit(packet []byte, limit int) (Image, error) {
	if len(packet) == 0 || len(packet) > MaxPixels+C.XCMP_MAX_METADATA_BYTES+26 {
		return Image{}, ErrInvalid
	}
	p := C.CBytes(packet)
	defer C.free(p)
	src := (*C.uint8_t)(p)
	n := C.size_t(len(packet))
	var info C.xcmp_image
	size := C.xcmp_xpxl_info(src, n, &info)
	if size == 0 || int(size) > limit {
		return Image{}, ErrInvalid
	}
	dst := make([]byte, size)
	if C.xcmp_xpxl_decode(src, n, (*C.uint8_t)(&dst[0]), size) == 0 {
		return Image{}, ErrInvalid
	}
	return Image{int(info.width), int(info.height), int(info.channels), dst,
		C.GoBytes(unsafe.Pointer(info.exif), C.int(info.exif_size)), C.GoBytes(unsafe.Pointer(info.icc), C.int(info.icc_size))}, nil
}
