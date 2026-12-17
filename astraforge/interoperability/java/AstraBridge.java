package com.astraforge.interop;

import java.lang.foreign.Arena;
import java.lang.foreign.FunctionDescriptor;
import java.lang.foreign.Linker;
import java.lang.foreign.MemorySegment;
import java.lang.foreign.SymbolLookup;
import java.lang.foreign.ValueLayout;
import java.lang.invoke.MethodHandle;
import java.nio.file.Path;

/**
 * JVM Foreign Function & Memory (FFM) bridge for calling native Astra shared libraries.
 * Targets Java 22+ standard java.lang.foreign API without JNI boilerplate.
 */
public final class AstraBridge implements AutoCloseable {
    private final Arena arena;
    private final SymbolLookup lookup;
    private final Linker linker;

    public AstraBridge(Path sharedLibraryPath) {
        this.arena = Arena.ofConfined();
        this.lookup = SymbolLookup.libraryLookup(sharedLibraryPath, arena);
        this.linker = Linker.nativeLinker();
    }

    public long invokeInt64Function(String symbolName, long a, long b) throws Throwable {
        MemorySegment symbol = lookup.find(symbolName)
                .orElseThrow(() -> new UnsatisfiedLinkError("Missing Astra symbol: " + symbolName));
        FunctionDescriptor desc = FunctionDescriptor.of(
                ValueLayout.JAVA_LONG,
                ValueLayout.JAVA_LONG,
                ValueLayout.JAVA_LONG
        );
        MethodHandle handle = linker.downcallHandle(symbol, desc);
        return (long) handle.invokeExact(a, b);
    }

    @Override
    public void close() {
        arena.close();
    }
}
