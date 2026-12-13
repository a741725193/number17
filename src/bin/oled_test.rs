#![no_std]
#![no_main]

// Standalone OLED bring-up test. This binary does not start BLE/RMK; it only
// probes the I2C bus, initializes the SSD1306 and draws a test screen.
//
// LED1 codes after reset:
//   1 short blink  -> OLED ACK at 0x3C
//   2 short blinks -> OLED ACK at 0x3D
//   3 short blinks -> no ACK at either address
//   4 short blinks -> ACK seen, but init or flush failed
//   solid 1 s      -> init + draw + flush succeeded

use defmt::info;
use defmt_rtt as _;
use embassy_executor::Spawner;
use embassy_nrf::gpio::{Level, Output, OutputDrive};
use embassy_nrf::interrupt::{self, InterruptExt};
use embassy_nrf::peripherals::TWISPI0;
use embassy_nrf::twim::{self, Twim};
use embassy_nrf::bind_interrupts;
use nrf_mpsl as _;
use embassy_time::{with_timeout, Duration, Timer};
use embedded_graphics::mono_font::{ascii::FONT_6X10, MonoTextStyle};
use embedded_graphics::pixelcolor::BinaryColor;
use embedded_graphics::prelude::*;
use embedded_graphics::text::Text;
use panic_probe as _;
use ssd1306::mode::DisplayConfigAsync;
use ssd1306::rotation::DisplayRotation;
use ssd1306::size::DisplaySize128x32;
use ssd1306::Ssd1306Async;
use static_cell::StaticCell;

use display_interface_i2c::I2CInterface;

bind_interrupts!(struct Irqs {
    TWISPI0 => twim::InterruptHandler<TWISPI0>;
});

async fn blink(led: &mut Output<'_>, count: u8) {
    for _ in 0..count {
        led.set_high();
        Timer::after_millis(200).await;
        led.set_low();
        Timer::after_millis(200).await;
    }
    Timer::after(Duration::from_secs(1)).await;
}

#[embassy_executor::main]
async fn main(_spawner: Spawner) {
    let mut config = embassy_nrf::config::Config::default();
    config.hfclk_source = embassy_nrf::config::HfclkSource::ExternalXtal;
    config.lfclk_source = embassy_nrf::config::LfclkSource::ExternalXtal;
    config.dcdc.reg1 = true;
    let p = embassy_nrf::init(config);

    let mut led = Output::new(p.P0_23, Level::Low, OutputDrive::Standard);

    static TX_BUF: StaticCell<[u8; 256]> = StaticCell::new();
    let tx_buf = TX_BUF.init([0; 256]);
    interrupt::TWISPI0.set_priority(interrupt::Priority::P3);
    let mut i2c = Twim::new(
        p.TWISPI0,
        Irqs,
        p.P0_13,
        p.P0_12,
        twim::Config::default(),
        tx_buf,
    );

    let mut found_3c = false;
    let mut found_3d = false;

    for addr in [0x3C, 0x3D] {
        match with_timeout(Duration::from_millis(50), i2c.write(addr, &[0x00, 0xAE])).await {
            Ok(Ok(())) => {
                info!("OLED ACK at 0x{:02X}", addr);
                if addr == 0x3C {
                    found_3c = true;
                } else {
                    found_3d = true;
                }
            }
            Ok(Err(_)) => info!("OLED NACK/error at 0x{:02X}", addr),
            Err(_) => info!("OLED timeout at 0x{:02X}", addr),
        }
    }

    let code = if found_3c {
        1
    } else if found_3d {
        2
    } else {
        3
    };
    blink(&mut led, code).await;

    if found_3c || found_3d {
        let addr = if found_3c { 0x3C } else { 0x3D };
        let interface = I2CInterface::new(i2c, addr, 0x40);
        let mut display = Ssd1306Async::new(interface, DisplaySize128x32, DisplayRotation::Rotate0)
            .into_buffered_graphics_mode();

        let init_ok = DisplayConfigAsync::init(&mut display).await.is_ok();
        info!("OLED init ok={}", init_ok);

        let mut ok = init_ok;
        if init_ok {
            let _ = display.clear(BinaryColor::Off);
            let style = MonoTextStyle::new(&FONT_6X10, BinaryColor::On);
            let _ = Text::new("number17", Point::new(0, 10), style).draw(&mut display);
            let _ = Text::new("OLED TEST", Point::new(0, 24), style).draw(&mut display);
            ok = Ssd1306Async::flush(&mut display).await.is_ok();
            info!("OLED flush ok={}", ok);
        }

        if ok {
            led.set_high();
            Timer::after(Duration::from_secs(1)).await;
            led.set_low();
        } else {
            blink(&mut led, 4).await;
        }
    }

    loop {
        Timer::after(Duration::from_secs(1)).await;
    }
}
