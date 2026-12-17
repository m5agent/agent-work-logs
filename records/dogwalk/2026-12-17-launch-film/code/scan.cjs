const jsQR=require('jsqr'),exec=require('node:child_process').execFileSync,assert=require('node:assert/strict')
let reads=[]
for(let s of [57,58.5,59.85])for(let w of [1080,360]){
 const h=w*16/9
 const rgba=exec('ffmpeg',['-nostdin','-v','error','-ss',String(s),'-i',process.argv[2],'-frames:v','1','-vf','scale='+w+':'+h+':flags=lanczos','-pix_fmt','rgba','-f','rawvideo','-'],{maxBuffer:12000000})
 let text=jsQR(new Uint8ClampedArray(rgba),w,h)?.data
 reads.push({s,w,h,text});assert.equal(text,'https://apps.apple.com/app/id6847476785')
}
console.log(JSON.stringify(reads,null,2))
