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
for (const file of readdirSync('test').filter(f => f.endsWith('.c'))) {
  const exe = 'build/' + file.slice(0, -2) + (process.platform === 'win32' ? '.exe' : '');
  run(cc, [...flags, ...core, 'test/' + file, '-o', exe, '-lm']);
  run(exe, []);
}
