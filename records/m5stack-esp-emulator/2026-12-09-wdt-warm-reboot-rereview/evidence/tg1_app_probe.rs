// Temporary review probe: does a Classic TIMG1 CPU-only watchdog reset restart APP?
use emu_core::Bus as _;

const IRAM: u32 = 0x4008_0000;
const SPIN: [u8; 3] = [0x06, 0xff, 0xff];

#[test]
fn tg1_cpu_reset_restarts_app_core() {
    let mut m = esp32::machine([0; 6], 4 << 20);
    m.console.capture = true;
    m.bus.load_bytes(IRAM, &SPIN).unwrap();
    m.bus.load_bytes(0x4000_0080, &SPIN).unwrap();
    m.cores[0].pc = IRAM;
    m.cores[0].ps = 0;
    // release the APP core
    m.bus.write32(0x3ff0_0030, 1).unwrap();
    m.bus.write32(0x3ff0_002c, 0).unwrap();
    m.run(64);
    for c in &mut m.cores {
        c.pc = IRAM;
        c.ps = 0;
    }
    // arm TIMG1 MWDT stage0 as CPU reset, prescaler 1, hold 5
    m.bus.write32(0x3ff6_0064, 0x50d8_3aa1).unwrap();
    m.bus.write32(0x3ff6_004c, 1 << 16).unwrap();
    m.bus.write32(0x3ff6_0050, 5).unwrap();
    m.bus.write32(0x3ff6_0048, (1 << 31) | (2 << 29)).unwrap();
    let _ = m.run(20_000);
    println!(
        "pro pc={:#x} app pc={:#x} app_pulse={} cause={} raw={} cfg={:#x}",
        m.cores[0].pc,
        m.cores[1].pc,
        m.bus.periph.rtc.0.app_cpu_reset,
        m.bus.periph.rtc.0.reset_cause,
        m.bus.periph.timg[1].watchdog.read(0x48),
        m.bus.periph.timg[1].timer.int_raw,
    );
    assert_eq!(m.cores[0].pc, IRAM, "PRO must keep running");
    assert_eq!(m.cores[1].pc, 0x4000_0080, "APP must restart at its reset vector");
}
