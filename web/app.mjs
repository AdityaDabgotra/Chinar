const $ = id => document.getElementById(id);
const source = $('source'), out = $('out'), picker = $('examples');
const drafts = new Map(), originals = new Map();
const kw = new Set('maan agar warna jabtak chakkar ghoomo se tak jugaad wapas bol aur ya nahi bas agla'.split(' '));
const types = new Set('dabba ginti dashamlav lafz khaali pakka'.split(' '));
const tokens = /\/\/[^\n]*|"(?:\\[^\n]|[^"\\\n])*"?|[a-zA-Z_]\w*|\d+(?:\.\d+)?/g;
let current, worker, timer, busy = false;

function highlight() {
  const text = source.value;
  drafts.set(current, text);
  if (text.length > 65536) {
    source.classList.add('plain');
    $('highlight').replaceChildren();
    $('lines').textContent = '';
    status('64 KiB limit', 'bad');
    return;
  }
  source.classList.remove('plain');
  const lines = text.split('\n').length;
  $('lines').textContent = Array.from({ length: lines }, (_, i) => i+1).join('\n');
  let last = 0;
  const fragment = document.createDocumentFragment();
  for (const match of text.matchAll(tokens)) {
    const word = match[0];
    const style = kw.has(word) ? 'kw' : types.has(word) ? 'type' :
      word.startsWith('//') ? 'comment' : word.startsWith('"') ? 'str' :
      /^\d|^(haan|na)$/.test(word) ? 'num' : text[match.index+word.length]==='(' ? 'fn' : '';
    if (!style) continue;
    const span = document.createElement('span');
    span.className = style;
    span.textContent = word;
    fragment.append(text.slice(last,match.index),span);
    last = match.index + word.length;
  }
  fragment.append(text.slice(last) + '\n');
  $('highlight').replaceChildren(fragment);
  scrollCode();
  cursor();
}
function scrollCode() {
  $('highlight').scrollTo(source.scrollLeft,source.scrollTop);
  $('lines').scrollTop = source.scrollTop;
}
function cursor() {
  const parts = source.value.slice(0,source.selectionStart).split('\n');
  $('cursor').textContent = 'Ln ' + parts.length + ', Col ' + (parts.at(-1).length+1);
}
function status(label, style = '') {
  $('state').textContent = label;
  $('state').className = style;
}
function receive(r) {
  clearTimeout(timer);
  if (r.prompt==null) { finish(r); return; }
  out.className='';
  out.textContent=r.output;
  out.parentElement.scrollTop=out.parentElement.scrollHeight;
  $('prompt').textContent=r.prompt || 'Input';
  $('question').hidden=false;
  $('answer').focus();
  $('metrics').textContent='';
  status('Waiting for input');
}
function send(data) {
  timer = setTimeout(() => { stop(); finish({error:'5 second limit. Check your loop.'}); },5000);
  worker.postMessage(data);
}
$('question').onsubmit=e=>{
  e.preventDefault();
  if (!busy || $('question').hidden) return;
  const line=$('answer').value;
  $('answer').value='';
  $('question').hidden=true;
  status('Running…');
  send({line});
};
function finish(r) {
  clearTimeout(timer);
  $('question').hidden=true;
  $('answer').value='';
  busy = false;
  const icon = document.createElement('span');
  icon.textContent = '▶';
  $('run').replaceChildren(icon, 'Run');
  out.textContent = (r.output || '') + (r.error ? (r.output ? '\n' : '') + r.error : '');
  out.className = r.error ? 'bad' : '';
  $('metrics').textContent = r.steps ? r.steps.toLocaleString() + ' steps · ' + r.bytes + ' B code' : '';
  $('metrics').title = r.peak ? r.peak + ' peak stack slots' : '';
  status(r.error ? 'Check code' : '✓ Ran in ' + r.ms.toFixed(2) + ' ms',r.error ? 'bad' : 'ok');
}
function stop() {
  clearTimeout(timer);
  worker?.terminate();
  worker = undefined;
  if (busy) finish({error:'Execution stopped.'});
}
function run() {
  if (busy) { stop(); return; }
  if (source.value.length > 65536) { finish({error:'64 KiB limit'}); return; }
  status('Running…');
  busy = true;
  $('run').textContent = '■ Stop';
  if (!worker) {
    worker = new Worker('./worker.mjs', {type:'module'});
    worker.onmessage = e => receive(e.data);
    worker.onerror = () => { stop(); finish({error:'Worker failed. Reload the page.'}); };
  }
  send(source.value);
}
function load(name, autorun = false) {
  if (busy) stop();
  current = name;
  picker.value = name;
  source.value = drafts.get(name) ?? originals.get(name);
  source.setSelectionRange(0,0);
  source.scrollTo(0,0);
  highlight();
  $('run').disabled = false;
  if (autorun) run();
  else $('clear').click();
}
source.addEventListener('input', () => {
  if (busy) stop();
  status('Edited');
  highlight();
});
source.addEventListener('scroll',scrollCode);
document.addEventListener('selectionchange',cursor);
source.addEventListener('keydown', e => {
  if (e.key === 'Tab' && !e.shiftKey) {
    e.preventDefault();
    source.setRangeText('    ',source.selectionStart,source.selectionEnd,'end');
    source.dispatchEvent(new Event('input'));
  }
});
document.addEventListener('keydown', e => {
  if ((e.ctrlKey || e.metaKey) && e.key === 'Enter' && !$('guide').open) {
    e.preventDefault();
    $('run').click();
  }
});
$('run').onclick = () => {
  run();
  if (matchMedia('(max-width:820px)').matches) out.scrollIntoView({block:'center'});
};
$('help').onclick = () => $('guide').showModal();
$('clear').onclick = () => {
  if (busy) stop();
  out.textContent = $('metrics').textContent = '';
  status('Ready');
};
$('copyBtn').onclick = async () => {
  try { await navigator.clipboard.writeText(out.textContent); status('Copied'); }
  catch { status('Select text to copy'); }
};
$('open').onclick = () => $('import').click();
$('import').onchange = async e => {
  const file = e.target.files[0];
  e.target.value = '';
  if (!file) return;
  if (!file.name.endsWith('.chn') || file.size > 65536) {
    status('Choose a .chn file up to 64 KiB','bad');
    return;
  }
  let name = file.name;
  let index = 1;
  while (originals.has(name)) name = file.name.slice(0,-4) + '-' + index++ + '.chn';
  originals.set(name,await file.text());
  picker.add(new Option(name,name));
  load(name); // Never automatically execute a user-selected file.
};
$('save').onclick = () => {
  const a = document.createElement('a');
  a.href = URL.createObjectURL(new Blob([source.value],{type:'text/plain'}));
  a.download = current;
  a.click();
  setTimeout(() => URL.revokeObjectURL(a.href),1000);
};
$('resetBtn').onclick = () => {
  if (source.value !== originals.get(current) && !confirm('Discard edits to this file?')) return;
  drafts.delete(current);
  load(current);
};
picker.onchange = () => load(picker.value, !drafts.has(picker.value));
try {
  await Promise.all(Array.from(picker.options, async option => {
    const response = await fetch('./examples/' + option.value);
    if (!response.ok) throw new Error('Example missing');
    originals.set(option.value, await response.text());
  }));
  load('chai.chn',true);
} catch { status('Could not load examples','bad'); }
