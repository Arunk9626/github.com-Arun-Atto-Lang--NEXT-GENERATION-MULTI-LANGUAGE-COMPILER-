/**
 * TypeScript / WebAssembly host bridge for executing Astra modules compiled to wasm32.
 */

export type AstraWasmExports = WebAssembly.Exports & {
  memory?: WebAssembly.Memory;
  main?: () => number;
};

export async function instantiateAstraWasm(
  wasmBytes: BufferSource,
  onPrint?: (text: string) => void
): Promise<AstraWasmExports> {
  const decoder = new TextDecoder('utf-8');
  let memRef: WebAssembly.Memory | undefined;

  const { instance } = await WebAssembly.instantiate(wasmBytes, {
    astra_env: {
      print_i64(val: bigint) {
        onPrint?.(val.toString());
      },
      print_utf8(ptr: number, len: number) {
        if (!memRef) return;
        const view = new Uint8Array(memRef.buffer, ptr, len);
        onPrint?.(decoder.decode(view));
      },
    },
  });

  const exports = instance.exports as AstraWasmExports;
  memRef = exports.memory;
  return exports;
}
