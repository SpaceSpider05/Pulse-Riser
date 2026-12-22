let memory
const imports={wasi_snapshot_preview1:{
  random_get(ptr,len){
    crypto.getRandomValues(new Uint8Array(memory.buffer,ptr,len))
    return 0
  }
}}
async function boot(){
  const response=await fetch('pulse.wasm')
  const {instance}=await WebAssembly.instantiate(await response.arrayBuffer(),imports)
  memory=instance.exports.memory
  instance.exports._initialize()
  return instance.exports
}
const engine=boot()
let frames=0
onmessage=async ({data:{source,params,id}})=>{
  try {
    const api=await engine
    if(source){
      frames=source.length/2
      new Float32Array(api.memory.buffer,api.source(),source.length).set(source)
    }
    const ptr=api.render(frames,...params)
    if(!ptr)throw Error('Render failed')
    const samples=new Float32Array(api.memory.buffer,ptr,api.frames()*2).slice()
    postMessage({id,samples},[samples.buffer])
  } catch {
    postMessage({id,error:true})
  }
}

