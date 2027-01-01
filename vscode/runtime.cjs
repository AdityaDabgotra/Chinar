'use strict';
const { Worker } = require('node:worker_threads');
const { join } = require('node:path');

class Runtime {
  constructor() {
    this.pending = new Map();
    this.nextId = 0;
    this.runId = 0;
  }

  async request(source, checkOnly, ask) {
    const run=checkOnly ? 0 : ++this.runId;
    let result=await this.send(source,checkOnly);
    while (result.prompt!=null) {
      if (run!==this.runId) throw new Error('Run superseded');
      let line;
      try {
        line=await ask?.(result.prompt,result.output);
      } finally {
        if (line===undefined && run===this.runId) this.worker?.postMessage({cancel:true});
      }
      if (run!==this.runId) throw new Error('Run superseded');
      if (line===undefined) return {...result,prompt:null,error:'Input cancelled.'};
      result=await this.send('',false,line);
    }
    return result;
  }

  send(source, checkOnly, line) {
    if (source.length > 65536 || Buffer.byteLength(source)>65536) {
      return Promise.resolve({error:'1:1: Chinar source exceeds the 64 KiB limit.',output:''});
    }
    if (!this.worker) {
      const worker = new Worker(join(__dirname,'worker.cjs'), {execArgv:[]});
      this.worker = worker;
      worker.on('message', ({id,result,failure}) => {
        const pending = this.pending.get(id);
        if (!pending) return;
        clearTimeout(pending.timer);
        this.pending.delete(id);
        if (failure) pending.reject(new Error(failure));
        else pending.resolve(result);
      });
      worker.on('error', err => { if (worker===this.worker) this.dispose(err); });
      worker.on('exit', () => {
        if (worker===this.worker) this.dispose(new Error('Chinar worker stopped.'));
      });
    }
    return new Promise((resolve,reject)=>{
      const id=++this.nextId;
      const timer=setTimeout(()=>this.dispose(new Error('Chinar timed out after 5 seconds.')),5000);
      this.pending.set(id,{resolve,reject,timer});
      this.worker.postMessage({id,source,checkOnly,line});
    });
  }

  dispose(error = new Error('Chinar extension closed.')) {
    this.runId++;
    const worker=this.worker;
    this.worker=undefined;
    if (worker) void worker.terminate();
    for (const {timer,reject} of this.pending.values()) {
      clearTimeout(timer);
      reject(error);
    }
    this.pending.clear();
  }
}
module.exports = Runtime;
