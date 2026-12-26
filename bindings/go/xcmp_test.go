// SPDX-License-Identifier: MIT
package xcmp

import (
	"bytes"
	"os"
	"reflect"
	"testing"
)

func TestCodec(t *testing.T) {
	want := Image{64, 64, 4, bytes.Repeat([]byte{9, 0, 7, 0}, 4096), []byte("x\x00y"), []byte("icc")}
	for name, engine := range map[string]Engine{"r16": R16, "a16": A16} {
		p, err := os.ReadFile("../fixtures/" + name + ".bin")
		if err != nil {
			t.Fatal(err)
		}
		q, err := EncodeWith(want, engine)
		if err != nil {
			t.Fatal(err)
		}
		for _, b := range [][]byte{p, q} {
			if _, err := DecodeLimit(b, 10); err == nil {
				t.Fatal("ignored limit")
			}
			got, err := Decode(b)
			b[22] ^= 1
			if err != nil || !reflect.DeepEqual(got, want) {
				t.Fatal(name, err)
			}
			if _, err := Decode(b); err == nil {
				t.Fatal("accepted corruption")
			}
		}
	}
	if _, err := Encode(Image{}); err == nil {
		t.Fatal("accepted empty image")
	}
}
