"""
Python ctypes / CFFI bridge for loading compiled Astra native shared libraries.
"""

import ctypes
from pathlib import Path
from typing import Optional


class AstraNativeModule:
    """Loads a compiled Astra shared object (.so / .dll / .dylib) via C ABI."""

    def __init__(self, library_path: str | Path) -> None:
        resolved = Path(library_path).resolve()
        if not resolved.exists():
            raise FileNotFoundError(f"Astra shared library not found: {resolved}")
        self._lib = ctypes.CDLL(str(resolved))

    def call_i64_binary(self, symbol: str, a: int, b: int) -> int:
        fn = getattr(self._lib, symbol, None)
        if fn is None:
            raise AttributeError(f"Symbol '{symbol}' not exported by Astra library")
        fn.argtypes = [ctypes.c_int64, ctypes.c_int64]
        fn.restype = ctypes.c_int64
        return int(fn(a, b))

    def get_abi_version(self) -> Optional[int]:
        fn = getattr(self._lib, "astra_ffi_abi_version", None)
        if fn is None:
            return None
        fn.restype = ctypes.c_int64
        return int(fn())
