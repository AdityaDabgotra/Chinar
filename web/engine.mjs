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
  function read(length,checkOnly=false) {
    // Reacquire the buffer in case malloc grew linear memory.
    const mem=vm.memory.buffer;
    function text(ptr,max) {
      const bytes=new Uint8Array(mem,ptr,Math.min(max,mem.byteLength-ptr));
      const end=bytes.indexOf(0);
      if (end<0) throw new Error('Missing text terminator');
      return decoder.decode(bytes.subarray(0,end));
    }
    return {
      output: decoder.decode(new Uint8Array(mem,vm.output(),length)),
      error: text(vm.diagnostic(),512),
      prompt: !checkOnly && vm.prompt() ? text(vm.prompt(),4097) : null,
      steps: vm.steps(), peak: vm.peak(), bytes: vm.bytecode()
    };
  }
  function execute(source, {checkOnly=false}={}) {
    if (typeof source!=='string' || source.length>limit) throw new Error('64 KiB limit');
    const data=encoder.encode(source);
    if (data.length>limit) throw new Error('64 KiB limit');
    new Uint8Array(vm.memory.buffer,vm.input(),data.length).set(data);
    return read(checkOnly ? vm.check(data.length) : vm.run(data.length),checkOnly);
  }
  execute.answer=line=>{
    if (!vm.prompt()) throw new Error('No pending Chinar input');
    if (typeof line!=='string') throw new Error('Expected a line of input');
    const data=line.length>4096 ? null : encoder.encode(line);
    if (data && data.length<=4096) new Uint8Array(vm.memory.buffer,vm.input(),data.length).set(data);
    return read(vm.answer(data?.length ?? 4097));
  };
  execute.cancel=()=>vm.cancel();
  return execute;
}
