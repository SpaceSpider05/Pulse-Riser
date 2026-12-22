const waves = document.querySelector('#waves')
for (let i=0;i<76;i++) {
  const path = document.createElementNS(waves.namespaceURI,'path')
  path.setAttribute('d', 'M-10 '+(435+i*2)+' C260 '+(90+i*4)+' 420 '+(840-i*3)+' 780 '+(360+i*2)+' S1160 '+(640-i*2)+' 1510 '+(65+i*3))
  path.setAttribute('fill','none')
  path.setAttribute('stroke','rgba(179,147,255,'+(0.1+0.26*Math.pow(Math.cos(i/16),2))+')')
  waves.append(path)
}
const audio = new Audio()
const statusLine = document.querySelector('#status')
let current
function stopDemo(){
  audio.pause()
  if(current){
    current.classList.remove('active')
    current.querySelector('b').textContent='▶'
    current.setAttribute('aria-pressed','false')
    current=null
  }
}
audio.onended=stopDemo
for(const [name,description] of [['dry','Synth vowel'],['Classic','Reverse reverb'],['Rhythmic','Half-bar tremolo'],['Direct','Reversed audio']]){
  const url='audio/'+name+'.wav'
  const button=document.createElement('button')
  button.innerHTML='<b aria-hidden="true">▶</b><strong>'+(name==='dry'?'Original':name)+'</strong><small>'+description+'</small><canvas width="480" height="136" aria-hidden="true"></canvas>'
  button.setAttribute('aria-pressed','false')
  document.querySelector('#players').append(button)
  button.onclick=async ()=>{
    const same=current===button
    stopDemo()
    if(same)return
    statusLine.textContent=''
    current=button
    button.classList.add('active')
    button.querySelector('b').textContent='Ⅱ'
    button.setAttribute('aria-pressed','true')
    audio.src=url
    try{await audio.play()}catch(error){
      if(current===button && error.name!=='AbortError'){
        stopDemo()
        statusLine.textContent='Playback failed. Try reloading the page.'
      }
    }
  }
  drawWave(button.querySelector('canvas'),url).catch(()=>{})
}
async function drawWave(canvas,url){
  const response=await fetch(url)
  const context=new OfflineAudioContext(1,1,48000)
  const samples=(await context.decodeAudioData(await response.arrayBuffer())).getChannelData(0)
  const pen=canvas.getContext('2d')
  pen.fillStyle=url.includes('dry')?'#8de1d1':'#b69aff'
  const peaks=[]
  for(let i=0;i<96;i++){
    let peak=0
    for(let j=Math.floor(i*samples.length/96);j<(i+1)*samples.length/96;j++)peak=Math.max(peak,Math.abs(samples[j]))
    peaks.push(peak)
  }
  const max=Math.max(...peaks)
  peaks.forEach((peak,i)=>{
    const height=4+128*peak/max
    pen.fillRect(i*5,68-height/2,3,height)
  })
}
