import { join } from 'node:path';
import { spawnSync } from 'node:child_process';
import { readdirSync } from 'node:fs';
const sdk = process.env.WASI_SDK_PATH || '.tools/wasi-sdk-35.0-x86_64-windows';
const clang = join(sdk, 'bin', process.platform === 'win32' ? 'clang.exe' : 'clang');
const names = ['input','output','diagnostic','run','check','prompt','answer','cancel','steps','peak','bytecode'];
const args = [
  '-std=c11', '-Wall', '-Wextra', '-Wpedantic', '-Werror', '-O3', '-flto', '-Isrc',
  '-mexec-model=reactor', '-Wl,-z,stack-size=1048576', '-Wl,--max-memory=16777216',
  '-Wl,--strip-all', ...names.map(n => '-Wl,--export=' + n),
  ...readdirSync('src').filter(f => f.endsWith('.c')).map(f => 'src/' + f),
  'wasm/bridge.c', '-o', 'web/chinar.wasm'
];
const r = spawnSync(clang, args, { stdio: 'inherit' });
if (r.error) throw r.error;
if (r.status !== 0) process.exit(r.status ?? 1);
await import('../test/wasm.mjs');
