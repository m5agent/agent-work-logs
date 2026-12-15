const {chromium}=require('playwright'),assert=require('node:assert/strict'),{pathToFileURL}=require('node:url'),path=require('node:path')
;(async()=>{
 const opt={headless:true, args:['--disable-background-timer-throttling']}
 if(process.env.CHROME)opt.executablePath=process.env.CHROME
 const b=await chromium.launch(opt)
 try{
   const p=await b.newPage({viewport:{width:390,height:844}})
   await p.goto(pathToFileURL(path.resolve(process.argv[2])).href,{waitUntil:'domcontentloaded'})
   await p.waitForSelector('video')
   const r=await p.evaluate(async()=>{
      const vid=document.querySelector('video')
      vid.muted=true
      if(vid.readyState<3) await new Promise(ok=>vid.addEventListener('canplay',ok,{once:true}))
      if(vid.currentTime>0){
        vid.pause()
        await new Promise(ok=>{vid.addEventListener('seeked',ok,{once:true});vid.currentTime=0})
      }
      const markers=[]
      let next=1
      vid.addEventListener('timeupdate',()=>{if(vid.currentTime>=next){markers.push(Number(vid.currentTime.toFixed(2)));next+=2}})
      const ended=new Promise((ok,err)=>{vid.addEventListener('ended',ok,{once:true});vid.addEventListener('error',()=>err('video error'),{once:true});setTimeout(()=>err('timeout'),50000)})
      await vid.play();await ended;
      const q=vid.getVideoPlaybackQuality()
      return {width:vid.videoWidth,height:vid.videoHeight,duration:vid.duration,playedUntil:vid.played.end(vid.played.length-1),ended:vid.ended,decoded:q.totalVideoFrames,dropped:q.droppedVideoFrames,markers}
   })
   console.log(JSON.stringify({browser:b.version(),...r},null,2))
   assert.equal(r.ended,true)
   assert.equal(r.width,1080);assert.equal(r.height,1920)
   assert.equal(r.duration,32);assert.ok(r.playedUntil>31.9&&r.markers.length>=15)
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
