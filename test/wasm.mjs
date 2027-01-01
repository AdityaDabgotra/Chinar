import { readFileSync } from 'node:fs';
import assert from 'node:assert/strict';
import { engine } from '../web/engine.mjs';
import { examples } from './examples.mjs';

const binary = readFileSync('web/chinar.wasm');
const run = await engine(binary);
for (const [name, expected] of Object.entries(examples)) {
  const r = run(readFileSync('examples/' + name + '.chn', 'utf8'));
  assert.equal(r.error, '');
  assert.equal(r.output, expected);
  assert.ok(r.steps > 0 && r.bytes > 0 && r.peak > 0);
}
assert.match(run('bol(1)\nbol(3/0)').error, /^2:6: Zero/);
assert.match(run('maan pakka x = 3').error, /Type/);
assert.match(run('jabtak (haan) {}').error, /limit/);
assert.equal(run('bol(kaato("च🌿Z",1,2),dhundo("च🌿Z","Z"))').output,'🌿 2\n');
assert.match(run('bol(kaato("abc",2,1))').error,/Kaato/);
const quiz='jugaad ginti read(){ wapas pucho("Number?") }\nbol("start")\nbol(read()+read())';
assert.equal(run(quiz,{checkOnly:true}).prompt,null);
const paused=run(quiz);
assert.equal(paused.prompt,'Number?');
assert.equal(paused.output,'start\n');
assert.equal(run('bol(123)',{checkOnly:true}).output,'');
assert.equal(run.answer('11').prompt,'Number?');
assert.equal(run.answer('22').output,'start\n33\n');
assert.throws(()=>run.answer('1'),/No pending/);
assert.equal(run('bol(pucho(""))').prompt,'');
run.cancel();
assert.throws(()=>run.answer('1'),/No pending/);
run(quiz);
assert.match(run.answer('x').error,/^1:28: Ginti/);
run('bol(pucho("x"))');
assert.match(run.answer('🌿'.repeat(1025)).error,/4096/);
run('bol(pucho("x"))');
assert.equal(run.answer('x'.repeat(4096)).output.length,4097);
assert.equal(run('maan pakka b=na aur pucho("skip")==""; bol(b)').prompt,null);
const checked = run('bol(1 / 0)\njabtak (haan) {}', {checkOnly:true});
assert.equal(checked.error, '');
assert.equal(checked.steps, 0);
assert.equal(checked.peak, 0);
assert.equal(checked.output, '');
assert.match(run('maan pakka x = 3', {checkOnly:true}).error, /Type/);
assert.match(run('('.repeat(65536)).error, /brackets/);
assert.match(run('1+'.repeat(32767)+'1').error, /Expression/);
assert.throws(() => run('🫖'.repeat(16385)), /limit/);
assert.throws(() => run('x'.repeat(65537)), /limit/);
for (let i=0; i<100; i++) {
  assert.equal(run('bol("नमस्ते 🍁")').output, 'नमस्ते 🍁\n');
  assert.equal(run(' '.repeat(65536)).error, '');
}
console.log('WebAssembly passed, ' + binary.length + ' bytes');
