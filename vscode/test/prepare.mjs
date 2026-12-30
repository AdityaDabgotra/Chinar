import { copyFileSync, mkdirSync } from 'node:fs';
const dir = new URL('../runtime/', import.meta.url);
mkdirSync(dir, { recursive:true });
for (const file of ['engine.mjs','chinar.wasm']) {
  copyFileSync(new URL('../../web/' + file, import.meta.url), new URL(file,dir));
}
