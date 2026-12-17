//! Rust-Astra Safe Interoperability Wrapper
//! Provides zero-copy FFI slice validation across the C ABI boundary.

#[repr(C)]
#[derive(Copy, Clone, Debug)]
pub struct AstraFFISlice {
    pub data: *const u8,
    pub len: u64,
}

/// Validates and borrows an immutable byte slice passed from Astra native code.
///
/// # Safety
/// Caller must ensure `slice.data` remains valid and immutable for `'a` when `slice.len > 0`.
pub unsafe fn borrow_astra_slice<'a>(slice: AstraFFISlice) -> Result<&'a [u8], &'static str> {
    if slice.len == 0 {
        return Ok(&[]);
    }
    if slice.data.is_null() {
        return Err("null pointer passed with non-zero length");
    }
    let len = usize::try_from(slice.len).map_err(|_| "slice length overflows usize")?;
    Ok(std::slice::from_raw_parts(slice.data, len))
}

#[no_mangle]
pub extern "C" fn astra_rust_checksum(slice: AstraFFISlice) -> u64 {
    let bytes = unsafe { borrow_astra_slice(slice) }.unwrap_or(&[]);
    let mut hash: u64 = 14695981039346656037;
    for &b in bytes {
        hash ^= b as u64;
        hash = hash.wrapping_mul(1099511628211);
    }
    hash
}
