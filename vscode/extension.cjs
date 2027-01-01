'use strict';
const vscode = require('vscode');
const Runtime = require('./runtime.cjs');
const { words, suggestions, column } = require('./language.cjs');

function mark(collection,doc,error) {
  if (!error) {
    collection.delete(doc.uri);
    return;
  }
  const match = /^(\d+):(\d+): (.*)$/.exec(error);
  const line = doc.lineAt(Math.min(doc.lineCount-1, Math.max(0, Number(match?.[1] || 1)-1)));
  const start = column(line.text, Number(match?.[2] || 1)-1);
  const token = line.text.slice(start).match(/^[A-Za-z_]\w*|^\d+(?:\.\d+)?|^./u)?.[0] || '';
  const range = new vscode.Range(line.lineNumber,start,line.lineNumber,start+token.length);
  const diagnostic = new vscode.Diagnostic(range,match?.[3] || error,vscode.DiagnosticSeverity.Error);
  diagnostic.source='Chinar';
  collection.set(doc.uri,[diagnostic]);
}

function activate(context) {
  const runtime = new Runtime();
  const output = vscode.window.createOutputChannel('Chinar');
  const diagnostics = vscode.languages.createDiagnosticCollection('chinar');
  const pending = new Map();
  let latestRun=0, input;
  let disposed=false;
  const isChinar = doc => doc?.languageId==='chinar';
  const key = doc => doc.uri.toString();

  function cancel(doc) {
    pending.get(key(doc))?.input?.cancel();
    clearTimeout(pending.get(key(doc))?.timer);
    pending.delete(key(doc));
  }

  async function evaluate(doc, checkOnly) {
    cancel(doc);
    const ticket = {version:doc.version};
    pending.set(key(doc),ticket);
    const runId = checkOnly ? 0 : ++latestRun;
    if (!checkOnly) {
      input?.cancel();
      output.clear();
      output.appendLine('▶ ' + vscode.workspace.asRelativePath(doc.uri));
      output.show(true);
    }
    try {
      const source = doc.getText();
      let printed=0;
      const result = await runtime.request(source,checkOnly,async (question,text)=>{
        if (disposed || runId!==latestRun || doc.isClosed || doc.version!==ticket.version) return;
        output.append(text.slice(printed));
        printed=text.length;
        const token=new vscode.CancellationTokenSource();
        input=token;
        ticket.input=token;
        try {
          return await vscode.window.showInputBox({
            title:'Chinar · Program input',
            prompt:question || 'Enter a value',
            placeHolder:'Enter one line or press Escape to cancel',
            validateInput:value=>Buffer.byteLength(value)>4096 ? '4096 byte limit' : undefined
          },token.token);
        } finally {
          if (input===token) input=undefined;
          ticket.input=undefined;
          token.dispose();
        }
      });
      if (disposed) return;
      if (!doc.isClosed && doc.version===ticket.version && pending.get(key(doc))===ticket) {
        mark(diagnostics,doc,result.error);
      }
      if (!checkOnly && latestRun===runId) {
        if (result.output) output.append(result.output.slice(printed));
        if (result.error) output.appendLine('Error at ' + result.error);
        else output.appendLine('✓ Finished · ' + result.steps + ' VM steps');
      }
      return result;
    } catch (err) {
      if (!disposed && (checkOnly || latestRun===runId)) {
        output.appendLine('Chinar engine error: ' + err.message);
        if (!checkOnly) output.show(true);
      }
    } finally {
      if (pending.get(key(doc))===ticket) pending.delete(key(doc));
    }
  }

  function schedule(doc) {
    if (!isChinar(doc)) return;
    cancel(doc);
    diagnostics.delete(doc.uri);
    pending.set(key(doc), {timer:setTimeout(()=>evaluate(doc,true),200)});
  }

  context.subscriptions.push(
    diagnostics, output,
    {dispose(){
      disposed=true;
      input?.cancel();
      for (const task of pending.values()) clearTimeout(task.timer);
      pending.clear();
      runtime.dispose();
    }},
    vscode.workspace.onDidOpenTextDocument(schedule),
    vscode.workspace.onDidChangeTextDocument(e=>{ if (e.contentChanges.length) schedule(e.document); }),
    vscode.workspace.onDidCloseTextDocument(doc=>{
      cancel(doc);
      diagnostics.delete(doc.uri);
    }),
    vscode.commands.registerCommand('chinar.run', () => {
      const doc=vscode.window.activeTextEditor?.document;
      if (!isChinar(doc)) {
        return vscode.window.showInformationMessage('Open a .chn file to run Chinar.');
      }
      return evaluate(doc,false);
    }),
    vscode.languages.registerCompletionItemProvider('chinar',{
      provideCompletionItems(doc,pos) {
        const text=doc.getText();
        const cursor=doc.offsetAt(pos);
        const items=suggestions(text,cursor);
        return items.map(({name,kind,detail,params})=>{
          const item=new vscode.CompletionItem(name,vscode.CompletionItemKind[kind]);
          item.detail=detail;
          if (params && !/^\w*\s*\(/.test(text.slice(cursor))) {
            const args=params.map((p,i)=>'$'+'{'+(i+1)+':'+p.name+'}').join(', ');
            item.insertText=new vscode.SnippetString(name+'('+args+')$0');
          }
          return item;
        });
      }
    }),
    vscode.languages.registerHoverProvider('chinar',{
      provideHover(doc,pos) {
        const range=doc.getWordRangeAtPosition(pos,/[A-Za-z_]\w*/);
        if (!range) return;
        const name=doc.getText(range);
        const item=suggestions(doc.getText(),doc.offsetAt(range.start)).find(i=>i.name===name);
        if (!item) return;
        const help=new vscode.MarkdownString();
        if (Object.hasOwn(words,name)) help.appendText(item.detail);
        else help.appendCodeblock(item.detail,'chinar');
        return new vscode.Hover(help,range);
      }
    })
  );
  vscode.workspace.textDocuments.forEach(schedule);
}

module.exports = {activate};
