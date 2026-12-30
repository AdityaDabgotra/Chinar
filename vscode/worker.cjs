'use strict';
const { parentPort } = require('node:worker_threads');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');

async function start() {
  const { engine } = await import('./runtime/engine.mjs');
  const execute = await engine(readFileSync(join(__dirname,'runtime','chinar.wasm')));
  parentPort.on('message', ({id, source, checkOnly}) => {
    try {
      parentPort.postMessage({id, result:execute(source,{checkOnly})});
    } catch (err) {
      parentPort.postMessage({id, failure:err.message});
    }
  });
}
start().catch(err => { throw err; });
