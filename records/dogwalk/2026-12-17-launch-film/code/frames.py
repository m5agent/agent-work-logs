import json,sys,statistics,hashlib
v,a=json.load(open(sys.argv[1]))['streams']
data=open(sys.argv[2],'rb').read()
assert data.index(b'moov')<data.index(b'mdat')
assert v['width']==1080 and v['height']==1920 and v['pix_fmt']=='yuv420p'
assert v['r_frame_rate']=='30/1' and int(v['nb_frames'])==1800
assert a['codec_name']=='aac' and a['sample_rate']=='48000' and a['channels']==2
assert v['codec_name']=='h264' and float(v['duration'])==float(a['duration'])==60
f=sys.stdin.buffer
luma=[];steps=[];std=[];prev=None;hashes=[]
while pixels:=f.read(90*160):
 assert len(pixels)==14400
 luma.append(sum(pixels)/len(pixels))
 std.append(max(pixels)-min(pixels))
 if prev is not None:steps.append(sum(abs(b-c) for b,c in zip(prev,pixels))/14400)
 if len(luma)%60==1:hashes.append([len(luma)-1,hashlib.sha256(pixels).hexdigest()])
 prev=pixels
assert len(luma)==1800 and min(std)>50
assert all(max(steps[i:i+15])>0.15 for i in range(0,len(steps)-14,15))
print(json.dumps(dict(count=len(luma),faststart=True,min_luma=round(min(luma),2),max_luma=round(max(luma),2),minimum_range=min(std),mean_changed_luma=round(statistics.mean(steps),3),adjacent_identical=steps.count(0),gray_90x160_sha256=hashes),indent=2))
