import assert from 'node:assert/strict';
import {readFileSync} from 'node:fs';
import {pathToFileURL} from 'node:url';

const [path, modulePath] = process.argv.slice(2);
const {SerialChannelState} = await import(pathToFileURL(modulePath));
const {SerialChannelState: MainSerialChannelState} = await import(pathToFileURL(`${path}/baseline-view.mjs`));
function readRun(name) {
  return Object.fromEntries(readFileSync(`${path}/${name}.log`, 'utf8').trim().split('\n')
    .map(record => [JSON.parse(record).phase, JSON.parse(record)]));
}
const baseline = readRun('baseline'), candidate = readRun('candidate');
const rom = /ESP-ROM:esp32s3-20210327/g;
function replay(State, observed, raw, channel='console') {
  const state = new State('probe');
  state.update({session_id: 'probe', device_id: observed.device, runtime: 'esp32sim', serial_channels: observed.serial_channels});
  state.select(channel);
  for (const data of raw.match(/[\s\S]{1,79}/g)) {
    const request = state.request();
    const response = state.accept(request, {session_id:'probe',channel,data,next_offset:request.offset+Buffer.byteLength(data)});
    assert.equal(response.data, data);
  }
  assert.equal(state.view().bytes, Buffer.byteLength(raw));
  assert.equal(state.request().offset, Buffer.byteLength(raw));
  return state.view().text;
}
for (const [phase, row] of Object.entries(candidate)) {
  const prior = baseline[phase];
  assert.deepEqual(row.crash, prior.crash, `${phase} /crash`);
  assert.deepEqual(row.raw_banner_counts, prior.raw_banner_counts);
  assert.deepEqual(row.wait_markers, prior.wait_markers);
  assert.deepEqual(row.wait_after_reset_state, prior.wait_after_reset_state);
  const raw = readFileSync(`${path}/candidate-${phase}-default.log`,'utf8');
  const before = replay(MainSerialChannelState,row,raw);
  const after = replay(SerialChannelState,row,raw);
  const beforeCount = (before.match(rom) || []).length;
  const afterCount = (after.match(rom) || []).length;
  assert.equal(before, raw);
  assert.equal(afterCount, beforeCount / 2);
  if (phase === 'fixture') {
    assert.deepEqual(row.independent_repeat_counts,[4,2,2]);
    assert.deepEqual(row.app_usb_only_counts,[2,0,2]);
    assert.equal((after.match(/REVIEW_REPEAT/g) || []).length,4);
    assert.equal((after.match(/REVIEW_USB_JTAG_APP_ONLY/g) || []).length,2);
    assert.equal((after.match(/REVIEW_UART_PROMPT> REVIEW_LIVE_USB/g) || []).length,2);
  }
  if (phase === 'stock') assert.equal(row.access_code_digits,6);
  if (phase.endsWith('-prompt')) assert.ok(before.endsWith('\n>>> ')&&after.endsWith('\n>>> '));
  let separateUsbBytes = 0;
  if (row.device === 'chain-captain') {
    const usb = readFileSync(`${path}/candidate-${phase}-usb.log`,'utf8');
    assert.equal(replay(SerialChannelState,row,usb,'usb-serial-jtag'),usb);
    separateUsbBytes=Buffer.byteLength(usb);
  }
  console.log(JSON.stringify({phase,rawBytes:Buffer.byteLength(raw),beforeCount,afterCount,separateUsbBytes,
    promptsPreserved:phase.endsWith('-prompt')?after.endsWith('\n>>> '):null,crashMatchesMain:true,
    waitMatchesMain:phase==='fixture'?true:null}));
}
assert.equal(Object.keys(candidate).length, 4);
