import { engine } from './engine.mjs';

let execute, elapsed;
self.onmessage = async ({data}) => {
  try {
    if (!execute) {
      const response = await fetch('./chinar.wasm');
      if (!response.ok) throw new Error('Run node wasm/build.mjs to build the playground.');
      execute = await engine(await response.arrayBuffer());
    }
    const start = performance.now();
    if (typeof data==='string') elapsed=0;
    const result = typeof data==='string' ? execute(data) : execute.answer(data.line);
    elapsed+=performance.now()-start;
    self.postMessage({ ...result, ms: elapsed });
  } catch (err) {
    execute = undefined;
    self.postMessage({ error: err.message });
  }
};
