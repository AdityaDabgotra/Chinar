'use strict';
const { parentPort } = require('node:worker_threads');
const { readFileSync } = require('node:fs');
const { join } = require('node:path');

async function start() {
  const { engine } = await import('./runtime/engine.mjs');
  const execute = await engine(readFileSync(join(__dirname,'runtime','chinar.wasm')));
  parentPort.on('message', ({id, source, checkOnly, line, cancel}) => {
    try {
      if (cancel) { execute.cancel(); return; }
      const result=line===undefined ? execute(source,{checkOnly}) : execute.answer(line);
      parentPort.postMessage({id,result});
    } catch (err) {
      parentPort.postMessage({id, failure:err.message});
    }
  });
}
start().catch(err => { throw err; });
