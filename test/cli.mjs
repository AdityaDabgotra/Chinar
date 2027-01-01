import { spawnSync } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import assert from 'node:assert/strict';
import { examples } from './examples.mjs';

const run = (...args) => spawnSync(process.argv[2], args, { encoding:'utf8', timeout:5000 });
const [,version] = readFileSync('cli/version.h','utf8').match(/^#define CHINAR_VERSION "(\d+\.\d+\.\d+)"$/m);
const info = run('--version');
assert.equal(info.status, 0);
assert.equal(info.stdout.trim(), 'Chinar ' + version);
const help = run('--help');
assert.equal(help.status, 0);
assert.match(help.stdout, /Usage: chinar \[--stats\] program\.chn/);
for (const [name, expected] of Object.entries(examples)) {
  const r = run('--stats', 'examples/' + name + '.chn');
  assert.equal(r.status, 0, r.stderr);
  assert.equal(r.stdout.replaceAll('\r\n','\n'), expected);
  assert.match(r.stderr, /peak slots/);
}
assert.equal(run().status, 2);
assert.equal(run('README.md').status, 2);
assert.equal(run('build/missing.chn').status, 2);
writeFileSync('build/invalid.chn','bol(1)\nbol(1/0)');
const error = run('build/invalid.chn');
assert.equal(error.status, 1);
assert.match(error.stderr, /:2:6: Zero/);
writeFileSync('build/invalid.chn',' '.repeat(65537));
assert.equal(run('build/invalid.chn').status, 1);
function ask(source,input) {
  writeFileSync('build/pucho.chn',source);
  const r=spawnSync(process.argv[2],['build/pucho.chn'],{input,encoding:'utf8',timeout:5000});
  assert.ifError(r.error);
  return {...r,stdout:r.stdout.replaceAll('\r\n','\n')};
}
const form='bol("Start")\nmaan ginti i=pucho("I?"); maan dashamlav d=pucho("D?"); '+
  'maan pakka b=pucho("B?"); maan lafz s=pucho("S?"); bol(i,d,b,s)';
const ok=ask(form,'-2147483648\r\n+2.5\n haan\nनमस्ते 🌿');
assert.equal(ok.status,0,ok.stderr);
assert.equal(ok.stdout,'Start\nI? D? B? S? -2147483648 2.5 haan नमस्ते 🌿\n');
for(const input of ['','1.5\n','2147483648\n','1e2\n','1x\n','\n','2\0\n','9'.repeat(4097)]) {
  const r=ask(form,input);
  assert.equal(r.status,1);
  assert.match(r.stderr,/:2:14:/);
}
assert.equal(ask('bol(pucho(""))','\n').stdout,' \n');
assert.equal(ask('bol(pucho("x"))',Buffer.from([0xc0,0x80])).status,1);
assert.equal(ask('maan dashamlav n=pucho("?")','NaN').status,1);
assert.equal(ask('maan pakka n=pucho("?")','true').status,1);
const game=ask(readFileSync('examples/pucho.chn','utf8'),'A\nB\n10\n20\n');
assert.equal(game.status,0,game.stderr);
assert.match(game.stdout,/A ka score\? A 10\nB ka score\? B 20\n/);
console.log('cli, interactive input and examples passed');
