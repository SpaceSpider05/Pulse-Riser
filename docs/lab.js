;(()=>{
  const el=id=>document.getElementById(id)
  const modes=[...document.querySelectorAll('#modes button')]
  const sliders=[...document.querySelectorAll('#lab input[type=range]')]
  const play=el('play'), dry=el('dry'), state=el('state'), lab=el('lab')
  const reduced=matchMedia('(prefers-reduced-motion: reduce)')
  let ctx,worker,mode=1,original=false,raw,edit,node,raf,version=0,busy=false,newInput,timer
  const selected=()=>original?raw:edit

  function progress(){
    return node?((ctx.currentTime-node.start)/node.duration+1)%1:0
  }
  function animate(){
    el('cursor').style.left=progress()*100+'%'
    if(node&&!reduced.matches)raf=requestAnimationFrame(animate)
  }
  function fade(){
    cancelAnimationFrame(raf)
    if(!node)return
    const t=ctx.currentTime
    node.gain.gain.cancelScheduledValues(t)
    node.gain.gain.setTargetAtTime(0,t,.005)
    node.src.stop(t+.03)
    node=null
  }
  function stop(){
    fade()
    lab.classList.remove('playing')
    play.textContent='▶ Play loop'
  }
  function start(){
    const buffer=selected()
    const offset=progress()*buffer.duration
    fade()
    const src=ctx.createBufferSource(),gain=ctx.createGain()
    src.buffer=buffer
    src.loop=true
    src.connect(gain).connect(ctx.destination)
    const t=ctx.currentTime
    gain.gain.setValueAtTime(0,t)
    gain.gain.linearRampToValueAtTime(.8,t+.015)
    src.start(t,offset)
    node={src,gain,start:t-offset,duration:buffer.duration}
    lab.classList.add('playing')
    play.textContent='■ Stop loop'
    animate()
  }
  function display(){
    const buffer=selected()
    if(!buffer)return
    const data=buffer.getChannelData(0)
    el('time').textContent=(original?'Original':modes[mode].textContent)+' · '+buffer.duration.toFixed(3)+' s'
    const pen=el('wave').getContext('2d')
    pen.clearRect(0,0,1800,240)
    const peaks=[]
    for(let i=0;i<360;i++){
      let peak=0
      for(let j=Math.floor(i*data.length/360);j<(i+1)*data.length/360;j++)peak=Math.max(peak,Math.abs(data[j]))
      peaks.push(peak)
    }
    const max=Math.max(.0001,...peaks)
    const color=pen.createLinearGradient(0,0,1800,0)
    color.addColorStop(0,original?'#5db1ac':'#8468eb')
    color.addColorStop(1,original?'#adffe2':'#ebcaff')
    pen.fillStyle=color
    peaks.forEach((p,i)=>{const h=2+110*p/max;pen.fillRect(i*5,120-h,4,h*2)})
    if(node)start()
  }
  function fail(){
    stop()
    lab.hidden=true
    el('notice').textContent='Live preview unavailable. Try the recorded examples below.'
    el('examples').open=true
    worker?.terminate()
  }
  function render(){
    if(busy||!raw)return
    busy=true
    const params=[mode,...['tempo','length','wet','depth','pitch'].map(id=>+el(id).value)]
    worker.postMessage({id:version,source:newInput,params})
    newInput=null
  }
  function change(){
    if(original){original=false;dry.setAttribute('aria-pressed','false')}
    version++
    state.textContent='Rendering…'
    modes.forEach((button,i)=>button.setAttribute('aria-pressed',i===mode))
    el('depth').disabled=mode!==1
    el('wet').disabled=mode===2
    for(const input of sliders){
      const v=+input.value
      input.previousElementSibling.value=input.disabled?'—':({
        tempo:v+' BPM',length:['¼ bar','½ bar','1 bar','2 bars'][v-3],pitch:(v>0?'+':'')+v+' st'
      }[input.id]??v+'%')
    }
    clearTimeout(timer)
    timer=setTimeout(render,35)
  }
  function receive({data:{id,samples,error}}){
    busy=false
    if(error)return fail()
    if(id!==version){clearTimeout(timer);render();return}
    edit=new AudioBuffer({length:samples.length/2,numberOfChannels:2,sampleRate:48000})
    for(let c=0;c<2;c++){
      const channel=edit.getChannelData(c)
      for(let i=0;i<channel.length;i++)channel[i]=samples[2*i+c]
    }
    state.textContent=original?'Original audio': 'Effect on'
    play.disabled=dry.disabled=false
    if(!original)display()
  }
  async function load(file){
    el('notice').textContent=''
    if(file?.size>10*1024*1024){el('notice').textContent='Choose a file up to 10 MB.';return}
    el('import').disabled=el('sample').disabled=true
    try{
      const bytes=file?await file.arrayBuffer():await (await fetch('audio/dry.wav')).arrayBuffer()
      const input=await new OfflineAudioContext(2,1,48000).decodeAudioData(bytes)
      const n=Math.min(240000,input.length)
      if(n<480)throw Error()
      const clip=new AudioBuffer({length:n,numberOfChannels:2,sampleRate:48000})
      const stereo=new Float32Array(2*n)
      for(let c=0;c<2;c++){
        const channel=input.getChannelData(Math.min(c,input.numberOfChannels-1))
        const out=clip.getChannelData(c)
        for(let j=0;j<n;j++)stereo[j*2+c]=out[j]=channel[j]*Math.min(1,j/96,(n-1-j)/96)
      }
      stop()
      raw=clip
      newInput=stereo
      original=false
      dry.setAttribute('aria-pressed','false')
      play.disabled=dry.disabled=true
      el('clipName').textContent=file?.name||'Synth vowel'
      el('sample').hidden=!file
      change()
    }catch{
      if(!raw)return fail()
      el('notice').textContent='Could not decode that clip. Try a WAV or MP3 file.'
    }finally{el('import').disabled=el('sample').disabled=false}
  }
  modes.forEach((button,i)=>button.onclick=()=>{mode=i;change()})
  sliders.forEach(input=>input.oninput=change)
  play.onclick=async()=>{
    if(node)return stop()
    stopDemo()
    ctx??=new AudioContext()
    await ctx.resume()
    start()
  }
  dry.onclick=()=>{
    original=!original
    dry.setAttribute('aria-pressed',original)
    state.textContent=original?'Original audio':'Effect on'
    display()
  }
  el('players').addEventListener('click',stop,true)
  el('import').onclick=()=>el('file').click()
  el('file').onchange=e=>{
    if(e.target.files[0])load(e.target.files[0])
    e.target.value=''
  }
  el('sample').onclick=()=>load()
  document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()})
  try{
    worker=new Worker('render.js')
    worker.onmessage=receive
    worker.onerror=fail
    dry.disabled=true
    lab.hidden=false
    load()
  }catch{fail()}
})()

