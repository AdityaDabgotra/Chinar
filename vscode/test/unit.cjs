'use strict';
const assert = require('node:assert/strict');
const fs = require('node:fs');
const {join} = require('node:path');
const tm = require('vscode-textmate');
const onig = require('vscode-oniguruma');
const {words,suggestions,column} = require('../language.cjs');
const Runtime = require('../runtime.cjs');

async function test() {
  const wasm = fs.readFileSync(require.resolve('vscode-oniguruma/release/onig.wasm'));
  await onig.loadWASM(wasm.buffer.slice(wasm.byteOffset,wasm.byteOffset+wasm.byteLength));
  const registry = new tm.Registry({
    onigLib: Promise.resolve({
      createOnigScanner: sources=>new onig.OnigScanner(sources),
      createOnigString: source=>new onig.OnigString(source)
    }),
    loadGrammar: async ()=>require('../syntaxes/chinar.tmLanguage.json')
  });
  const grammar = await registry.loadGrammar('source.chinar');
  const scopes = text=>grammar.tokenizeLine(text,tm.INITIAL).tokens.map(t=>t.scopes.at(-1));
  assert.equal(Object.keys(words).length,35);
  for (const keyword of Object.keys(words)) assert.notEqual(scopes(keyword)[0],'source.chinar',keyword);
  assert.ok(scopes('bol("hi\\n") // hi').includes('constant.character.escape.chinar'));
  assert.ok(scopes('"// chai"').every(s=>s==='string.quoted.double.chinar'));
  assert.deepEqual(scopes('// agar'),['comment.line.double-slash.chinar']);
  assert.equal(scopes('naam(1.5)')[0],'entity.name.function.chinar');
  assert.ok(scopes('1.5').includes('constant.numeric.chinar'));
  registry.dispose();

  const items = s=>suggestions(s,s.length);
  assert.deepEqual(items('maan g').map(t=>t.name).sort(),['dabba','dashamlav','ginti','lafz','pakka']);
  assert.ok(items('maan dabba ginti marks=[]; ').some(i=>i.detail==='dabba ginti marks'));
  assert.ok(items('jugaad dabba lafz f(dabba lafz a){ ').some(i=>i.detail==='dabba lafz a'));
  assert.equal(items('bol("a \\"b').length,0);
  assert.equal(items('// agar').length,0);
  assert.ok(items('bol("hi")').length);
  for (const loop of ['chakkar (maan ginti i=0; i<3; i=i+1) { ', 'ghoomo (ginti i=0 se 3 tak) { ']) {
    assert.ok(items(loop).some(item=>item.name==='i'));
    assert.ok(!items(loop+'} ').some(item=>item.name==='i'));
  }
  const source='maan ginti global=1\njugaad ginti f(ginti n) { maan lafz s="}"; agar(haan){maan ginti x=1} ';
  const names=items(source).map(s=>s.name);
  assert.ok(names.includes('s') && names.includes('n') && !names.includes('global') && !names.includes('x'));
  assert.ok(items(source+'}').some(i=>i.name==='global'));
  assert.equal(suggestions(source,0).find(i=>i.name==='f').detail,'ginti f(ginti n)');
  assert.equal(column('चाय 🍁 x',Buffer.byteLength('चाय 🍁 ')), 'चाय 🍁 '.length);

  const runtime = new Runtime();
  try {
    const {examples} = await import('../../test/examples.mjs');
    for (const [name,expected] of Object.entries(examples)) {
      const text=fs.readFileSync(join(__dirname,'../../examples',name+'.chn'),'utf8');
      const result=await runtime.request(text,false);
      assert.equal(result.error,'');
      assert.equal(result.output,expected);
    }
    assert.equal((await runtime.request('jabtak(haan){}',true)).steps,0);
    assert.match((await runtime.request('bol(1/0)',false)).error,/Zero/);
    assert.match((await runtime.request('maan ginti x=na',true)).error,/Type/);
    assert.match((await runtime.request('🍁'.repeat(16385),true)).error,/64 KiB/);
    const board=fs.readFileSync(join(__dirname,'../../examples/pucho.chn'),'utf8');
    const answers=['  Ravi','Neha','12','22'];
    const questions=[];
    const game=await runtime.request(board,false,async prompt=>{
      questions.push(prompt);
      assert.equal((await runtime.request('bol(1)',true)).steps,0);
      return answers.shift();
    });
    assert.deepEqual(questions,['Khiladi ka naam?','Khiladi ka naam?','RAVI ka score?','NEHA ka score?']);
    assert.equal(game.output,'RAVI 12\nNEHA 22\n');
    assert.match((await runtime.request(board,false,async()=>undefined)).error,/cancelled/);
    assert.equal((await runtime.request('bol(42)',false)).output,'42\n');
    for (const [key,snippet] of Object.entries(require('../snippets/chinar.json'))) {
      const vars={};
      let sample=[].concat(snippet.body).join('\n');
      for(let i=0;i<3;i++) {
        sample=sample.replace(/\$\{(\d+)\|(\w+)[^}]*\}/g,(_,k,v)=>vars[k]=v)
          .replace(/\$\{(\d+):([^{}]*)\}/g,(_,k,v)=>vars[k]=v)
          .replace(/\$(\d+)/g,(_,k)=>vars[k] || '');
      }
      if (snippet.prefix==='wapas') sample='jugaad ginti demo(){'+sample+'}';
      assert.equal((await runtime.request(sample,false,async ()=>"Test")).error,'',key);
    }
  } finally {runtime.dispose();}
  console.log('TextMate, completions, UTF-8 positions, all snippets and worker tests passed');
}
test().catch(e=>{console.error(e);process.exitCode=1;});
