import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
const [port, url] = process.argv.slice(2);
const sleep = ms => new Promise(r=>setTimeout(r,ms));
const {webSocketDebuggerUrl} = await (await fetch('http://127.0.0.1:'+port+'/json/version')).json();
const ws = new WebSocket(webSocketDebuggerUrl);
await new Promise(r=>ws.onopen=r);
let id=0, target, session;
const pending=new Map();
ws.onmessage=({data})=>{const m=JSON.parse(data), p=pending.get(m.id); if(p){pending.delete(m.id);m.error?p[1](Error(JSON.stringify(m.error))):p[0](m.result);}};
const send=(method,params={},sessionId=session)=>new Promise((a,b)=>{pending.set(++id,[a,b]);ws.send(JSON.stringify({id,method,params,sessionId}));});
const evaluate=async expression=>{const r=await send('Runtime.evaluate',{expression,returnByValue:true}); if(r.exceptionDetails) throw Error(JSON.stringify(r.exceptionDetails)); return r.result.value;};
const read=()=>evaluate(`({status:document.querySelector('#status')?.textContent, board:typeof boardName==='undefined'?'':boardName,
serial:typeof lines==='undefined'?'':lines.map(l=>l.text).join(String.fromCharCode(10)), frame:document.querySelector('#lcd')?.width})`);
try {
  ({targetId:target}=await send('Target.createTarget',{url:'about:blank'}));
  ({sessionId:session}=await send('Target.attachToTarget',{targetId:target,flatten:true}));
  await send('Page.navigate',{url});
  let rect;
  for(let i=0;i<180;i++){
    rect=await evaluate(`(() => { const c=document.querySelector('#lcd'); if(!c || getComputedStyle(c).display==='none' || !c.getBoundingClientRect().width || c.width!==480 || typeof boardName==='undefined' || boardName!=='m5stack-corep4x')return null; const p=c.getContext('2d').getImageData(4,4,1,1).data; if(!p[0]&&!p[1]&&!p[2])return null; c.scrollIntoView({block:'center'}); const r=c.getBoundingClientRect(); return {x:r.left,y:r.top,w:r.width,h:r.height}; })()`);
    if(rect)break;
    await sleep(1000);
  }
  assert.ok(rect,JSON.stringify(await read()));
  const points=[[.3,.35],[.6,.48],[.46,.59]].map(([x,y],id)=>({x:rect.x+rect.w*x,y:rect.y+rect.h*y,id}));
  const expected=[1,2,3,2,1,0];
  for(let i=0;i<expected.length;i++){
    const n=expected[i];
    await send('Input.dispatchTouchEvent',{type:i<3?'touchStart':'touchEnd',touchPoints:i<3?points.slice(0,n):n ? [points[n]] : []});
    let counts;
    for(let j=0;j<60;j++){
      counts=[...(await read()).serial.matchAll(/Touch points:\s*(\d+)/g)].map(m=>+m[1]);
      if(counts.length>i)break;
      await sleep(250);
    }
    assert.deepEqual(counts,expected.slice(0,i+1),JSON.stringify(await read()));
    console.log('guest contacts',n);
  }
  const state = await read();
  console.log(JSON.stringify({board:state.board, panelWidth:state.frame,
    guest:state.serial.split('\n').filter(l => /^(Touch points:|Point \d+:)/.test(l))}));
  const image = await evaluate("document.querySelector('#lcd').toDataURL()");
  console.log('final canvas PNG sha256',createHash('sha256').update(Buffer.from(image.split(',')[1],'base64')).digest('hex'));
} finally { if(target)await send('Target.closeTarget',{targetId:target},null).catch(()=>{}); ws.close(); }
