'use strict';
const { Worker } = require('node:worker_threads');
const { join } = require('node:path');

class Runtime {
  constructor() {
    this.pending = new Map();
    this.nextId = 0;
  }

  request(source, checkOnly) {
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
      this.worker.postMessage({id,source,checkOnly});
    });
  }

  dispose(error = new Error('Chinar extension closed.')) {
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
