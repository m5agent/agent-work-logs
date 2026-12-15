const sharp = require('sharp')
const fs = require('node:fs')
const path = require('node:path')
;(async ()=>{
  const root=process.argv[2]
  for (const file of fs.readdirSync(root).filter(k=>k.endsWith('.png')).sort()) {
    const {data,info}=await sharp(path.join(root,file)).removeAlpha().toColourspace('srgb').raw().toBuffer({resolveWithObject:true})
    const {width:w,height:h}=info
    function colors(x0,y0,x1,y1,count=3){
      const buckets=new Map()
      let n=0
      for(let y=Math.ceil(h*y0);y<h*y1;y+=3){
        for(let x=Math.ceil(w*x0);x<w*x1;x+=3){
          let i=(y*w+x)*3
          let v=data.readUIntBE(i,3)
          buckets.set(v,(buckets.get(v)||0)+1);n++
        }
      }
      return Array.from(buckets.entries()).sort((a,b)=>b[1]-a[1]).slice(0,count).map(([v,c])=>'#'+v.toString(16).padStart(6,'0').toUpperCase()+' '+(c/n*100).toFixed(1)+'%').join(' ')
    }
    console.log(file,w+'x'+h,'left',colors(0,.22,.018,.79,1),'body',colors(0,.17,1,.8))
  }
})()
