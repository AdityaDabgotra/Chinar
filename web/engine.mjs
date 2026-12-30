const encoder = new TextEncoder();
const decoder = new TextDecoder();
const limit = 65536;

export async function engine(binary) {
  const module = await WebAssembly.compile(binary);
  // Only supply random bytes to the C runtime. No file or network access.
  const wasi = Object.create(null);
  let memory;
  for (const { module: ns, name, kind } of WebAssembly.Module.imports(module)) {
    if (ns !== 'wasi_snapshot_preview1' || kind !== 'function' || name !== 'random_get') {
      throw new Error('Unexpected WebAssembly import ' + ns + '.' + name);
    }
    wasi[name] = (ptr, size) => {
      if ((size >>> 0) > 65536) return 28;
      crypto.getRandomValues(new Uint8Array(memory.buffer, ptr >>> 0, size >>> 0));
      return 0;
    };
  }
  const { exports: vm } = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: wasi });
  memory = vm.memory;
  vm._initialize();
  return (source, { checkOnly = false } = {}) => {
    if (typeof source !== 'string' || source.length > limit) throw new Error('64 KiB limit');
    const data = encoder.encode(source);
    if (data.length > limit) throw new Error('64 KiB limit');
    new Uint8Array(vm.memory.buffer, vm.input(), data.length).set(data);
    const length = checkOnly ? vm.check(data.length) : vm.run(data.length);
    // Reacquire the buffer in case malloc grew linear memory.
    const mem = vm.memory.buffer;
    const message = new Uint8Array(mem, vm.diagnostic(), 512);
    return {
      output: decoder.decode(new Uint8Array(mem, vm.output(), length)),
      error: decoder.decode(message.subarray(0, message.indexOf(0))),
      steps: vm.steps(), peak: vm.peak(), bytes: vm.bytecode()
    };
  };
}
