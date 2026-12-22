const fs=require('node:fs')
const assert=require('node:assert/strict')
const moduleBytes=fs.readFileSync('docs/pulse.wasm')
const api=new WebAssembly.Instance(new WebAssembly.Module(moduleBytes),{
  wasi_snapshot_preview1:{random_get(ptr,len){
    crypto.getRandomValues(new Uint8Array(api.memory.buffer,ptr,len))
    return 0
  }}
}).exports
api._initialize()
const dry=fs.readFileSync('docs/audio/dry.wav')
const frames=(dry.length-44)/2
const input=new Float32Array(api.memory.buffer,api.source(),frames*2)
for(let i=0;i<frames;i++)input[2*i]=input[2*i+1]=dry.readInt16LE(44+i*2)/32768
function render(...args){
  const ptr=api.render(frames,...args)
  assert(ptr)
  const samples=new Float32Array(api.memory.buffer,ptr,api.frames()*2)
  assert(samples.every(Number.isFinite))
  return samples.slice()
}
for(const [mode,name] of ['Classic','Rhythmic','Direct'].entries()){
  const samples=render(mode,128,5-mode,100,83,0)
  const reference=fs.readFileSync('docs/audio/'+name+'.wav')
  assert.equal(samples.length*3+44,reference.length)
  let error=0,power=0
  samples.forEach((value,i)=>{
    const ref=reference.readIntLE(44+i*3,3)/8388608
    error+=(value-ref)**2
    power+=ref**2
  })
  console.log(name,'relative RMS error',Math.sqrt(error/power))
  assert(error/power<.0001)
}
const base=render(1,128,4,100,83,0)
for(const settings of [[0,83,0],[100,0,0],[100,83,12]]){
  const edited=render(1,128,4,...settings)
  assert(edited.some((v,i)=>Math.abs(v-base[i])>.001))
}
assert.equal(render(0,70,6,100,0,-12).length,2*Math.round(48000*8*60/70))
