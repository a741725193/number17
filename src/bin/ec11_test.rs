#![no_std]
#![no_main]

// Standalone EC11 test. No BLE/RMK.
//
// LED1 shows the instantaneous level of A (P0.11).
// LED2 shows the instantaneous level of B (P0.09).
//
// With the encoder at rest and internal pull-ups enabled, both LEDs should be
// ON. Rotating the encoder should make both LEDs flicker. If one LED never
// changes, that pin/wire (or the P0.09 NFC UICR setting) is the problem.

use defmt::info;
use defmt_rtt as _;
use embassy_executor::Spawner;
use embassy_nrf::gpio::{Input, Level, Output, OutputDrive, Pull};
use embassy_time::{Duration, Timer};
use nrf_mpsl as _;
use panic_probe as _;

#[embassy_executor::main]
async fn main(_spawner: Spawner) {
    let mut config = embassy_nrf::config::Config::default();
    config.hfclk_source = embassy_nrf::config::HfclkSource::ExternalXtal;
    config.lfclk_source = embassy_nrf::config::LfclkSource::ExternalXtal;
    config.dcdc.reg1 = true;
    let p = embassy_nrf::init(config);

    let a = Input::new(p.P0_11, Pull::Up);
    let b = Input::new(p.P0_09, Pull::Up);
    let mut led1 = Output::new(p.P0_23, Level::Low, OutputDrive::Standard);
    let mut led2 = Output::new(p.P0_24, Level::Low, OutputDrive::Standard);

    info!("EC11 test: A=P0.11 LED1, B=P0.09 LED2; idle should be both ON");

    let mut last_a = a.is_high();
    let mut last_b = b.is_high();

    loop {
        let ah = a.is_high();
        let bh = b.is_high();

        led1.set_level(if ah { Level::High } else { Level::Low });
        led2.set_level(if bh { Level::High } else { Level::Low });

        if ah != last_a || bh != last_b {
            info!("A={} B={}", ah, bh);
            last_a = ah;
            last_b = bh;
        }

        Timer::after_millis(1).await;
    }
}
