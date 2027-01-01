'use strict';

const words = {
  maan: ['Keyword', 'Declare a variable with an explicit type and initial value.'],
  dabba: ['TypeParameter', 'Growable array. Use maan dabba ginti marks = [90, 80].'],
  lambai: ['Function', 'lambai(value) counts array elements or Unicode code points.'],
  jodo: ['Function', 'jodo(a, b) joins two strings.'],
  kaato: ['Function', 'kaato(s, start, end) takes a slice excluding end.'],
  dhundo: ['Function', 'dhundo(s, key) finds the first position or returns -1.'],
  badlo: ['Function', 'badlo(s, key, value) replaces all non-overlapping matches.'],
  chillao: ['Function', 'chillao(s) uppercases ASCII letters.'],
  fusfusao: ['Function', 'fusfusao(s) lowercases ASCII letters.'],
  saaf: ['Function', 'saaf(s) trims ASCII whitespace.'],
  daalo: ['Function', 'daalo(array, value) appends a value.'],
  nikaalo: ['Function', 'nikaalo(array) removes and returns the last value.'],
  ginti: ['TypeParameter', 'Signed 32-bit integer, for example 42.'],
  dashamlav: ['TypeParameter', '64-bit floating-point number, for example 12.5.'],
  lafz: ['TypeParameter', 'Immutable text in double quotes.'],
  pakka: ['TypeParameter', 'Boolean value. Use haan or na.'],
  khaali: ['TypeParameter', 'Return type for a function with no result.'],
  haan: ['Constant', 'True.'],
  na: ['Constant', 'False.'],
  agar: ['Keyword', 'Run a block if its condition is haan.'],
  warna: ['Keyword', 'Run the alternative block if the condition is na.'],
  chakkar: ['Keyword', 'chakkar (initializer; condition; update) { ... }'],
  ghoomo: ['Keyword', 'ghoomo (ginti i = 0 se end tak) { ... } excludes end.'],
  se: ['Keyword', 'Separate the start and end of a ghoomo range.'],
  tak: ['Keyword', 'Mark the exclusive upper bound of a range.'],
  jabtak: ['Keyword', 'Repeat a block while its condition is haan.'],
  agla: ['Keyword', 'Continue with the next iteration of the nearest loop.'],
  bas: ['Keyword', 'Exit the nearest loop.'],
  aur: ['Operator', 'Logical AND. Skips the right side when the left side is na.'],
  ya: ['Operator', 'Logical OR. Skips the right side when the left side is haan.'],
  nahi: ['Operator', 'Logical NOT. Inverts a pakka value.'],
  jugaad: ['Keyword', 'Define a top-level function with typed parameters.'],
  wapas: ['Keyword', 'Return from the current function.'],
  pucho: ['Function', 'pucho("Question?") reads one line using the expected type. Defaults to lafz.'],
  bol: ['Function', 'Print values separated by spaces, then a newline.']
};

const types = new Set(['ginti','dashamlav','lafz','pakka']);
const identifier = name => /^[A-Za-z_]\w*$/.test(name || '') && !Object.hasOwn(words,name);
const tokens = /\/\/[^\r\n]*|"(?:\\[^\r\n]|[^"\\\r\n])*"?|[A-Za-z_]\w*|[^\s]/g;

// Tolerate incomplete expressions so IntelliSense still works mid-edit.
function suggestions(text, cursor) {
  if (text.length > 65536) return [];
  const list = [];
  for (const match of text.matchAll(tokens)) {
    const value = match[0];
    const end = match.index + value.length;
    if (value.startsWith('//') || value.startsWith('"')) {
      const closed = value.startsWith('"') && value.length > 1 && /(?:^|[^\\])(?:\\\\)*"$/.test(value);
      if (match.index < cursor && (cursor < end || (cursor === end && !closed))) return [];
      continue;
    }
    list.push({value, start:match.index});
  }
  const get = i => list[i]?.value;
  function readType(i) {
    const array=get(i)==='dabba';
    const k=get(i+Number(array));
    if (!types.has(k) && (array || k!=='khaali')) return;
    return {type:array ? 'dabba '+k : k, end:i+1+Number(array)};
  }
  const functions = new Map();
  const bodies = new Map();
  for (let i=0; i<list.length; i++) {
    if (get(i)!=='jugaad') continue;
    const result=readType(i+1);
    if (!result || !identifier(get(result.end)) || get(result.end+1)!=='(') continue;
    const name=get(result.end);
    const params=[];
    let j=result.end+2, param;
    while ((param=readType(j)) && identifier(get(param.end))) {
      params.push({name:get(param.end),type:param.type});
      j=param.end+1;
      if (get(j)!==',') break;
      j++;
    }
    if (get(j)!==')') continue;
    const signature = params.map(p => p.type+' '+p.name).join(', ');
    functions.set(name, {name,kind:'Function',detail:result.type+' '+name+'('+signature+')',params});
    if (get(j+1)==='{') bodies.set(j+1,params);
  }

  // Function bodies start fresh. Block scopes inherit the surrounding locals.
  const scopes = [new Map()];
  let loopHeader=false;
  let inFunction = false;
  let last;
  for (let i=0; i<list.length && list[i].start<cursor; i++) {
    const token = get(i);
    if (list[i].start + token.length <= cursor) last=token;
    if ((token==='chakkar' || token==='ghoomo') && get(i+1)==='(' && !loopHeader) {
      scopes.push(new Map());
      loopHeader=true;
    } else if (token==='{') {
      if (loopHeader) { loopHeader=false; continue; }
      const params=bodies.get(i);
      if (params) inFunction=true;
      scopes.push(new Map((params || []).map(p=>[p.name,p.type])));
    } else if (token==='}' && scopes.length>1) {
      scopes.pop();
      if (scopes.length===1) inFunction=false;
    } else if (token==='maan' || (token==='ginti' && get(i-2)==='ghoomo')) {
      const t=readType(token==='maan' ? i+1 : i);
      if (t && identifier(get(t.end)) && get(t.end+1)==='=' && list[t.end+1].start<cursor)
        scopes.at(-1).set(get(t.end),t.type);
    }
  }
  const prefix = text.slice(0,cursor).match(/[A-Za-z_]\w*$/)?.[0];
  if (prefix && prefix===last) {
    const before = text.slice(0,cursor-prefix.length).trimEnd();
    last = before.match(/[A-Za-z_]\w*$/)?.[0];
  }
  const items = new Map();
  for (const [name,[kind,detail]] of Object.entries(words)) {
    if (last==='dabba' && !types.has(name)) continue;
    if (name!=='dabba' && (last==='maan' || last==='jugaad') && !types.has(name) &&
        !(last==='jugaad' && name==='khaali')) continue;
    items.set(name,{name,kind,detail});
  }
  if (last==='dabba' || last==='maan' || last==='jugaad') return [...items.values()];
  for (const [name,fn] of functions) items.set(name,fn);
  for (const scope of scopes.slice(inFunction ? 1 : 0)) {
    for (const [name,type] of scope) items.set(name,{name,kind:'Variable',detail:type+' '+name});
  }
  return [...items.values()];
}

// Compiler columns count UTF-8 bytes. VS Code positions count UTF-16 code units.
function column(line, bytes) {
  let pos = 0;
  for (const ch of line) {
    bytes -= Buffer.byteLength(ch);
    if (bytes < 0) break;
    pos += ch.length;
  }
  return pos;
}
module.exports = { words, suggestions, column };
