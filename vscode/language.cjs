'use strict';

const words = {
  maan: ['Keyword', 'Declare a variable with an explicit type and initial value.'],
  ginti: ['TypeParameter', 'Signed 32-bit integer, for example 42.'],
  dashamlav: ['TypeParameter', '64-bit floating-point number, for example 12.5.'],
  lafz: ['TypeParameter', 'Immutable text in double quotes.'],
  pakka: ['TypeParameter', 'Boolean value. Use haan or na.'],
  khaali: ['TypeParameter', 'Return type for a function with no result.'],
  haan: ['Constant', 'True.'],
  na: ['Constant', 'False.'],
  agar: ['Keyword', 'Run a block if its condition is haan.'],
  warna: ['Keyword', 'Run the alternative block if the condition is na.'],
  jabtak: ['Keyword', 'Repeat a block while its condition is haan.'],
  agla: ['Keyword', 'Continue with the next iteration of the nearest loop.'],
  bas: ['Keyword', 'Exit the nearest loop.'],
  aur: ['Operator', 'Logical AND. Skips the right side when the left side is na.'],
  ya: ['Operator', 'Logical OR. Skips the right side when the left side is haan.'],
  nahi: ['Operator', 'Logical NOT. Inverts a pakka value.'],
  jugaad: ['Keyword', 'Define a top-level function with typed parameters.'],
  wapas: ['Keyword', 'Return from the current function.'],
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
  const functions = new Map();
  const bodies = new Map();
  for (let i=0; i<list.length; i++) {
    if (get(i)!=='jugaad' || !identifier(get(i+2)) || get(i+3)!=='(') continue;
    const name = get(i+2);
    const params = [];
    let j=i+4;
    while (types.has(get(j)) && identifier(get(j+1))) {
      params.push({name:get(j+1), type:get(j)});
      j+=2;
      if (get(j)!==',') break;
      j++;
    }
    if (get(j)!==')') continue;
    const signature = params.map(p => p.type+' '+p.name).join(', ');
    functions.set(name, {name,kind:'Function',detail:get(i+1)+' '+name+'('+signature+')',params});
    if (get(j+1)==='{') bodies.set(j+1,params);
  }

  // Function bodies start fresh. Block scopes inherit the surrounding locals.
  const scopes = [new Map()];
  let inFunction = false;
  let last;
  for (let i=0; i<list.length && list[i].start<cursor; i++) {
    const token = get(i);
    if (list[i].start + token.length <= cursor) last=token;
    if (token==='{') {
      const params=bodies.get(i);
      if (params) inFunction=true;
      scopes.push(new Map((params || []).map(p=>[p.name,p.type])));
    } else if (token==='}' && scopes.length>1) {
      scopes.pop();
      if (scopes.length===1) inFunction=false;
    } else if (token==='maan' && types.has(get(i+1)) && identifier(get(i+2)) &&
               get(i+3)==='=' && list[i+3].start<cursor) {
      scopes.at(-1).set(get(i+2),get(i+1));
    }
  }
  const prefix = text.slice(0,cursor).match(/[A-Za-z_]\w*$/)?.[0];
  if (prefix && prefix===last) {
    const before = text.slice(0,cursor-prefix.length).trimEnd();
    last = before.match(/[A-Za-z_]\w*$/)?.[0];
  }
  const items = new Map();
  for (const [name,[kind,detail]] of Object.entries(words)) {
    if ((last==='maan' || last==='jugaad') && !types.has(name) &&
        !(last==='jugaad' && name==='khaali')) continue;
    items.set(name,{name,kind,detail});
  }
  if (last==='maan' || last==='jugaad') return [...items.values()];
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
