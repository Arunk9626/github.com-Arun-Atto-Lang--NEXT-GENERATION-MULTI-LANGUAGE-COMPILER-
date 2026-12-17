using System;
using System.Runtime.InteropServices;

namespace ArunAttoLang.Interop
{
    [StructLayout(LayoutKind.Sequential)]
    public struct AstraFFISlice
    {
        public IntPtr Data;
        public ulong Len;
    }

    /// <summary>
    /// .NET P/Invoke interoperability layer for native Astra shared libraries.
    /// </summary>
    public static partial class AstraNative
    {
        private const string LibraryName = "astra_module";

        [LibraryImport(LibraryName, EntryPoint = "astra_ffi_abi_version")]
        public static partial long GetAbiVersion();

        [LibraryImport(LibraryName, EntryPoint = "astra_rt_print_i64")]
        public static partial void PrintInt64(long value);
    }
}
