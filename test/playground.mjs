import { engine } from '../web/engine.mjs';
import { examples } from './examples.mjs';
import assert from 'node:assert/strict';

const base = 'http://127.0.0.1:8787/';
const page = await fetch(base);
assert.equal(page.status, 200);
assert.match(page.headers.get('content-security-policy'), /frame-ancestors 'none'/);
assert.equal(page.headers.get('x-content-type-options'), 'nosniff');
const markup = await page.text();
assert.match(markup, /rel="icon"[^>]+href="leaf\.svg"/);
assert.match(markup, /<header>.*<img src="leaf\.svg"/);
const logo = await fetch(base + 'leaf.svg');
assert.equal(logo.headers.get('content-type'), 'image/svg+xml');
assert.match(await logo.text(), /<title[^>]*>Chinar<\/title>/);
for (const name of ['app.mjs','worker.mjs','engine.mjs','style.css']) {
  assert.equal((await fetch(base + name)).status, 200, name);
}
for (const name of ['README.md','serve.mjs','src/vm.c']) {
  assert.equal((await fetch(base + name)).status, 404, name);
}
assert.equal((await fetch(base, {method:'POST'})).status, 404);
const response = await fetch(base + 'chinar.wasm');
assert.equal(response.headers.get('content-type'), 'application/wasm');
const interactive=await fetch(base+'examples/pucho.chn');
assert.equal(interactive.status,200);
assert.match(markup,/id="question" hidden/);
const run = await engine(await response.arrayBuffer());
for (const [name, expected] of Object.entries(examples)) {
  const file = await fetch(base + 'examples/' + name + '.chn');
  assert.equal(run(await file.text()).output, expected);
}
let result=run(await interactive.text());
for (const line of [' Ada ','Jay','4','7']) {
  assert.ok(result.prompt);
  result=run.answer(line);
}
assert.equal(result.output,'ADA 4\nJAY 7\n');
assert.equal(result.error,'');
console.log('playground passed');
