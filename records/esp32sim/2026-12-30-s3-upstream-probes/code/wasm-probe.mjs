// Run from the esp32sim source directory, with the app binary as argument 1.
// Virtual-device validation using Node and the wasm C ABI. No browser is involved.
import { readFileSync } from 'node:fs'
import { basename, resolve } from 'node:path'
import { pathToFileURL } from 'node:url'
import assert from 'node:assert/strict'

const app = process.argv[2]
const test = { 'indexed.bin': [1, 'LSOK'], 'cache.bin': [0, 'CHOK'] }[basename(app)]
assert(test, 'Expected indexed.bin or cache.bin')
const [appBoot, marker] = test
const { createJitHost } = await import(pathToFileURL(resolve('web/wasm/jit.mjs')))

for (const jit of [0, 1]) {
  let wasm
  const host = createJitHost(() => wasm)
  const module = await WebAssembly.instantiate(readFileSync('web/wasm/esp32sim.wasm'), {
    env: { ...host.imports, host_profile_now: () => performance.now(), host_log() {} }
  })
  wasm = module.instance.exports
  function withBytes(bytes, fn) {
    const ptr = wasm.esp32sim_alloc(bytes.length)
    try {
      new Uint8Array(wasm.memory.buffer).set(bytes, ptr)
      return fn(ptr, bytes.length)
    } finally {
      wasm.esp32sim_free(ptr, bytes.length)
    }
  }
  const board = withBytes(Buffer.from('none'), (p, n) => wasm.esp32sim_new(p, n, 8, 2))
  assert(board)
  try {
    const fw = 'web/wasm/fw/'
    const files = [fw + 'esp32s3_rev0_rom.elf', fw + 'public/hello-bootloader.bin', fw + 'public/hello-ptable.bin', app]
    files.forEach((file, k) => {
      assert.equal(withBytes(readFileSync(file), (p, n) => wasm.esp32sim_load(board, k, p, n)), 0)
    })
    wasm.esp32sim_set_jit(board, jit)
    assert.equal(wasm.esp32sim_boot(board, appBoot), 0)
    let uart = ''
    for (let slice = 0; slice < 6 && !uart.includes(marker); slice++) {
      assert.equal(wasm.esp32sim_run(board, 2000000, Date.now()), 0)
      const count = wasm.esp32sim_out_take(board)
      for (let i = 0; i < count; i++) {
        if (wasm.esp32sim_out_kind(board, i) !== 1) continue
        const ptr = wasm.esp32sim_out_ptr(board, i)
        const size = wasm.esp32sim_out_len(board, i)
        const msg = JSON.parse(new TextDecoder().decode(new Uint8Array(wasm.memory.buffer, ptr, size)))
        if (msg.t === 'serial') uart += msg.data
      }
    }
    assert(uart.includes(marker), 'Missing guest UART marker ' + marker)
    console.log(basename(app), { jit, marker, instructions: wasm.esp32sim_insns(board) })
  } finally {
    wasm.esp32sim_delete(board)
  }
}
