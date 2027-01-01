'use strict';
const vscode = require('vscode');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');

async function until(predicate,reason) {
  for(let i=0;i<100;i++) {
    if(await predicate()) return;
    await new Promise(resolve=>setTimeout(resolve,100));
  }
  throw new Error('Timed out waiting for '+reason);
}

// Run against a VSIX installed in an isolated --extensions-dir.
exports.run=async()=>{
  const folder=fs.mkdtempSync(path.join(require('node:os').tmpdir(),'chinar-test-'));
  const file=path.join(folder,'test file.chn');
  const log=process.env.CHINAR_TEST_LOG;
  const report=s=>{console.log(s);if(log)fs.appendFileSync(log,s+'\n');};
  try {
    const ext=vscode.extensions.getExtension('AdityaDabgotra.chinar');
    assert.ok(ext,'Extension not installed');
    const start='maan ginti cups = 3\nbol(cups)\n';
    fs.writeFileSync(file,start);
    const doc=await vscode.workspace.openTextDocument(file);
    const editor=await vscode.window.showTextDocument(doc);
    assert.equal(doc.languageId,'chinar');
    await until(()=>ext.isActive,'automatic Chinar activation');
    const replace=async text=>assert.ok(await editor.edit(e=>e.replace(
      new vscode.Range(doc.positionAt(0),doc.positionAt(doc.getText().length)),text)));
    const run=()=>vscode.commands.executeCommand('chinar.run');
    const problems=()=>vscode.languages.getDiagnostics(doc.uri).filter(d=>d.source==='Chinar');
    report('Activated installed .chn language: '+ext.extensionPath);
    const result=await run();
    assert.equal(result?.output,'3\n');
    const list=await vscode.commands.executeCommand('vscode.executeCompletionItemProvider',doc.uri,new vscode.Position(2,0));
    assert.ok(list.items.some(i=>i.label==='cups' && i.detail==='ginti cups'));
    assert.ok(list.items.some(i=>i.label==='agar'));
    const hovers=await vscode.commands.executeCommand('vscode.executeHoverProvider',doc.uri,new vscode.Position(0,6));
    assert.ok(hovers.length);
    report('Run command, variable completion, keywords and hover passed');
    const prefix='bol("चाय 🍁"); ';
    await replace(prefix+'maan ginti bad = na');
    await until(()=>problems().length===1,'live type diagnostic');
    assert.equal(problems()[0].range.start.character,prefix.length+'maan ginti '.length);
    await replace('bol("oops"');
    await until(()=>problems()[0]?.message.includes('Bracket'),'syntax diagnostic');
    await replace('bol(5 / 0)');
    await until(()=>problems().length===0,'clear compile diagnostics');
    assert.match((await run()).error,/Zero/);
    await until(()=>problems()[0]?.message.includes('Zero'),'runtime diagnostic');
    await replace('bol("unsaved!")');
    assert.equal((await run()).output,'unsaved!\n');
    assert.equal(fs.readFileSync(file,'utf8'),start);
    await until(()=>problems().length===0,'clear runtime diagnostics');
    report('Unicode diagnostics, syntax error, runtime error and unsaved execution passed');
    await replace('');
    await vscode.commands.executeCommand('editor.action.insertSnippet',{name:'First Chinar program'});
    assert.match(doc.getText(), /maan ginti cups = 3/);
    assert.equal((await run()).output,'Chai tayyar! 3 cups\n');
    report('Installed snippet and execution passed');
    await replace('maan dabba lafz a=["yes"]; ghoomo(ginti i=0 se lambai(a) tak){bol(chillao(a[i]))}');
    assert.equal((await run()).output,'YES\n');
    await replace('maan ginti age=pucho("Age?")');
    await until(()=>problems().length===0,'compile-only pucho');
    report('Arrays, text, range loops and input diagnostics passed');
    await vscode.commands.executeCommand('workbench.action.files.revert');
    await vscode.commands.executeCommand('workbench.action.closeActiveEditor');
    report('CHINAR HOST PASS');
  } catch(e) {
    report(String(e.stack||e));
    throw e;
  } finally {
    fs.unlinkSync(file);
    fs.rmdirSync(folder);
  }
};
