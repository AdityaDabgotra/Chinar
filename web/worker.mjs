import { engine } from './engine.mjs';

let execute;
self.onmessage = async ({data}) => {
  try {
    if (!execute) {
      const response = await fetch('./chinar.wasm');
      if (!response.ok) throw new Error('Run node wasm/build.mjs to build the playground.');
      execute = await engine(await response.arrayBuffer());
    }
    const start = performance.now();
    const result = execute(data);
    self.postMessage({ ...result, ms: performance.now() - start });
  } catch (err) {
    execute = undefined;
    self.postMessage({ error: err.message });
  }
};
