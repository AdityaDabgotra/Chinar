import { mkdirSync, readdirSync } from 'node:fs';
import { spawnSync } from 'node:child_process';

mkdirSync('build', { recursive: true });
function run(cmd, args) {
  const proc = spawnSync(cmd, args, { stdio: 'inherit' });
  if (proc.error) throw proc.error;
  if (proc.status !== 0) process.exit(proc.status ?? 1);
}
const flags = ['-std=c11', '-O2', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-Isrc'];
const core = readdirSync('src').filter(f => f.endsWith('.c')).map(f => 'src/' + f);
const cc = process.env.CC || 'gcc';
const suffix = process.platform === 'win32' ? '.exe' : '';
if (process.env.SANITIZE) flags.push('-O1', '-g', '-fno-omit-frame-pointer',
  '-fsanitize=address,undefined', '-fno-sanitize-recover=all');
const objects = core.map(file => {
  const obj = file.replace('src/', 'build/').replace('.c', '.o');
  run(cc, [...flags, '-c', file, '-o', obj]);
  return obj;
});
const cli = 'build/chinar' + suffix;
const resources = [];
if (process.platform === 'win32' && cc === 'gcc') {
  run('windres', ['packaging/chinar.rc', '-O', 'coff', '-o', 'build/chinar-icon.o']);
  resources.push('build/chinar-icon.o');
}
run(cc, [...flags, ...objects, ...resources, 'cli/main.c', '-o', cli, '-lm']);
for (const file of readdirSync('test').filter(f => f.endsWith('.c'))) {
  const exe = 'build/' + file.slice(0, -2) + suffix;
  run(cc, [...flags, ...objects, 'test/' + file, '-o', exe, '-lm']);
  run(exe, []);
}
run(process.execPath, ['test/cli.mjs', cli]);
if (process.argv.includes('--bench')) {
  const bench = 'build/bench' + suffix;
  run(cc, [...flags, ...objects, 'bench/loop.c', '-o', bench, '-lm']);
  run(bench, []);
}
