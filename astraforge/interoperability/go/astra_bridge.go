package interop

/*
#include <stdint.h>
*/
import "C"
import "unsafe"

// AstraSlice mirrors AstraFFISlice across the cgo C ABI boundary.
type AstraSlice struct {
	Data unsafe.Pointer
	Len  uint64
}

// ToAstraSlice pins a Go byte slice pointer temporarily for a synchronous C ABI call.
func ToAstraSlice(buf []byte) AstraSlice {
	if len(buf) == 0 {
		return AstraSlice{Data: nil, Len: 0}
	}
	return AstraSlice{
		Data: unsafe.Pointer(&buf[0]),
		Len:  uint64(len(buf)),
	}
}
