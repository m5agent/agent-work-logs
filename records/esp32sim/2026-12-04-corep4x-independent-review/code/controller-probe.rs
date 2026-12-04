use esp32p4::bus::SocBus;
use riscv_rv32::bus::Bus;

fn main() {
    let mut b = SocBus::new(0x1000, [0; 6], (3, 1));
    b.board = esp32p4::board::make_board("m5stack-corep4x").unwrap();
    b.attach_board_devices();
    let mut debug = esp_soc::DebugFlags::default();
    debug.add("i2c");
    esp_soc::SocBus::set_debug(&mut b, &debug);
    for controller in [0x500c_4000, 0x500c_5000] {
        // Round-trip a real I2C address phase with no GPIO pin route configured.
        b.write32(controller + 0x1c, 0x6a << 1).unwrap();
        for (off, command) in [(0x58, 6 << 11), (0x5c, 1 << 11 | 1 << 8 | 1), (0x60, 2 << 11)] {
            b.write32(controller + off, command).unwrap();
        }
        b.write32(controller + 4, 1 << 5).unwrap();
        for _ in 0..10 { b.tick(100_000); }
        println!("unrouted I2C {controller:#x}: raw IRQ={:#x} (NACK bit 10)", b.read32(controller + 0x20).unwrap());
    }
    let (rx, ppa, desc, dst) = (0x5008_8700, 0x5008_7000, 0x4ff0_1000, 0x4ff0_2000);
    let map = 0x500d_6214;
    let status = 0x500d_6220;
    let cpu_id = 25;
    let enable = 1 << 8 | 1 << 29;
    b.write32(map, cpu_id).unwrap();
    b.write32(0x2080_1000 + 4 * cpu_id, enable).unwrap();
    for (index, word) in [0xe000_8001, 0x3001_0002, 0x4001, dst, 0].into_iter().enumerate() {
        b.write32(desc + index as u32 * 4, word).unwrap();
    }
    for (off, value) in [(0x08, 2), (0x3c, 2), (0x20, desc), (0x1c, 1 << 22)] {
        b.write32(rx + off, value).unwrap();
    }
    for (off, value) in [(0x18, 2), (0x24, 2 << 8), (0x3c, 2 | 1 << 14), (0x4c, 0xf800), (0x34, 13)] {
        b.write32(ppa + off, value).unwrap();
    }
    b.periph.refresh_lines();
    assert_eq!(b.periph.clic.core[0].candidate(), Some((25,0x3f)));
    println!("RX2 asserted: status04={:#x}, expected bit 5 set", b.read32(status).unwrap());
    b.write32(map, 0).unwrap();
    b.periph.refresh_lines();
    println!("map cleared: map={}, pending ID25={}, pending ID0={}", b.read32(map).unwrap(),
        b.periph.clic.core[0].pending(25), b.periph.clic.core[0].pending(0));
    esp_soc::SocBus::reboot(&mut b, [0; 6]);
    b.periph.refresh_lines();
    println!("chip reset: map={}, pending ID25={}, pending ID0={}", b.read32(map).unwrap(),
        b.periph.clic.core[0].pending(25), b.periph.clic.core[0].pending(0));
}
