import { createServer } from 'node:http';
import { readFile } from 'node:fs/promises';

const port = 8787;
const host = '127.0.0.1';
const files = new Map([
  ['/', 'web/index.html'],
  ...['style.css','app.mjs','worker.mjs','engine.mjs','chinar.wasm','leaf.svg']
    .map(name => ['/' + name, 'web/' + name]),
  ...['chai','fibonacci','biscuit','dabba','lafz','loops','pucho','types'].map(name => ['/examples/' + name + '.chn', 'examples/' + name + '.chn'])
]);
const types = { html:'text/html', css:'text/css', mjs:'text/javascript', svg:'image/svg+xml',
  wasm:'application/wasm', chn:'text/plain' };

export const server = createServer(async (req, res) => {
  res.setHeader('X-Content-Type-Options','nosniff');
  res.setHeader('Cross-Origin-Resource-Policy','same-origin');
  res.setHeader('Cache-Control','no-store');
  res.setHeader('Content-Security-Policy', "default-src 'self'; script-src 'self' 'wasm-unsafe-eval'; object-src 'none'; base-uri 'none'; frame-ancestors 'none'; form-action 'none'");
  if (req.headers.host !== host + ':' + port || req.method !== 'GET' || !files.has(req.url)) {
    res.writeHead(404).end();
    return;
  }
  const file = files.get(req.url);
  try {
    const data = await readFile(new URL(file,import.meta.url));
    const type = types[file.split('.').pop()];
    res.writeHead(200, {'Content-Type': type + (type.startsWith('text/') ? '; charset=utf-8' : '')});
    res.end(data);
  } catch {
    res.writeHead(404).end('Missing asset. Run node wasm/build.mjs first.');
  }
});
server.listen(port, host, () => console.log('Chinar at http://' + host + ':' + port + '/'));
