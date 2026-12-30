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
console.log('cli and examples passed');
