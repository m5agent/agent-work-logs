"""Validate the repository's local store bundle and screenshots, with no App Store submission."""
from collections import Counter
from pathlib import Path
import hashlib,json,plistlib,struct,subprocess,sys
root=Path(sys.argv[1])
meta=json.loads((root/'docs/store-metadata.json').read_text())
before=json.loads(subprocess.check_output(['git','-C',str(root),'show','91ca0501f75447b48c494fce29c1370b23c7f452:docs/store-metadata.json']))
assert len(meta['name'])<=30 and len(meta['subtitle'])<=30 and len(meta['description'])<=4000
assert len(meta['keywords'].encode())<=100 and all(len(k)>2 for k in meta['keywords'].split(','))
print('METADATA', 'nameChars',len(meta['name']), 'subtitleChars',len(meta['subtitle']), 'descChars',len(meta['description']), 'keywordBytesOld',len(before['keywords'].encode()), 'keywordBytesNow',len(meta['keywords'].encode()))
manifest=json.loads((root/'docs/store-assets/screenshots/manifest.json').read_text())
assets=Counter()
for item in manifest['artwork']:
    data=(root/item['output']).read_bytes()
    assert hashlib.sha256(data).hexdigest()==item['sha256']
    assert data[:8]==b'\x89PNG\r\n\x1a\n'
    width,height,bits,color=struct.unpack_from('>IIBB',data,16)
    assert [width,height]==item['pixels'] and (bits,color)==(8,2) and not item['hasAlpha']
    pos=8
    while pos<len(data):
        length=int.from_bytes(data[pos:pos+4],'big')
        assert data[pos+4:pos+8]!=b'tRNS'
        pos+=12+length
    assert pos==len(data)
    assets[(item['device'],width,height)]+=1
assert sum(assets.values())==manifest['count']
print('ASSETS',manifest['count'],'hashes verified, all opaque RGB 8-bit',dict(assets))
def read(p): return plistlib.loads((root/p).read_bytes())
cfg=read('Config/DogWalk-Info.plist')
decl=cfg['UTExportedTypeDeclarations'][0]
assert decl['UTTypeIdentifier']==cfg['CFBundleDocumentTypes'][0]['LSItemContentTypes'][0]
assert decl['UTTypeConformsTo']==['public.data'] and 'dogwalk' in decl['UTTypeTagSpecification']['public.filename-extension']
watch=read('Config/DogWalkWatch-Info.plist')
assert watch['WKCompanionAppBundleIdentifier']==meta['bundleID']
assert all('活动能量' in watch[k] for k in ('NSHealthShareUsageDescription','NSHealthUpdateUsageDescription'))
assert meta['iCloudContainerID'] in read('DogWalk.entitlements')['com.apple.developer.icloud-container-identifiers']
project=(root/'DogWalk.xcodeproj/project.pbxproj').read_text()
for key in ['bundleID','watchBundleID']:
    assert project.count('PRODUCT_BUNDLE_IDENTIFIER = '+meta[key]+';')==2
photos=[s for s in project.splitlines() if 'NSPhotoLibraryUsageDescription' in s]
assert len(photos)==2 and all('iCloud' in s and '不上传云端' not in s for s in photos)
manifests=list(root.glob('*/PrivacyInfo.xcprivacy'))
assert len(manifests)==4 and all(read(path.relative_to(root))['NSPrivacyTracking']==False for path in manifests)
print('CONFIG two platforms, 4 privacy plists, 2 phone configurations, document type verified')
