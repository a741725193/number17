#![no_std]
#![no_main]

mod encoder_phase;
mod keymap;
#[macro_use]
mod macros;
mod oled_ui;
mod tasks;
mod ui_state;
mod vial;

use defmt::{info, unwrap};
use defmt_rtt as _;
use display_interface_i2c::I2CInterface;
use embassy_executor::Spawner;
use embassy_nrf::gpio::{Input, Level, Output, OutputDrive, Pull};
use embassy_nrf::interrupt::{self, InterruptExt};
use embassy_nrf::mode::Async;
use embassy_nrf::peripherals::{RNG, SAADC, TWISPI0};
use embassy_nrf::saadc::{self, AnyInput, Input as _, Saadc};
use embassy_nrf::twim::{self, Twim};
use embassy_nrf::{bind_interrupts, rng, Peri};
use embassy_time::{with_timeout, Duration, Timer};
use embedded_graphics::mono_font::{ascii::FONT_6X10, MonoTextStyle};
use embedded_graphics::pixelcolor::BinaryColor;
use embedded_graphics::prelude::*;
use embedded_graphics::text::Text;
use nrf_mpsl::Flash;
use nrf_sdc::mpsl::MultiprotocolServiceLayer;
use nrf_sdc::{self as sdc, mpsl};
use panic_probe as _;
use rmk::ble::BleTransport;
use rmk::config::{
    BehaviorConfig, BleBatteryConfig, DeviceConfig, PositionalConfig, RmkConfig, StorageConfig, VialConfig,
};
use rmk::debounce::default_debouncer::DefaultDebouncer;
use rmk::host::HostService;
use rmk::input_device::adc::{AnalogEventType, NrfAdc};
use rmk::input_device::battery::BatteryProcessor;
use rmk::input_device::rotary_encoder::RotaryEncoder;
use rmk::keyboard::Keyboard;
use rmk::matrix::Matrix;
use rmk::watchdog::Nrf52Watchdog;
use rmk::{KeymapData, initialize_keymap_and_storage, run_all};
use ssd1306::mode::DisplayConfigAsync;
use ssd1306::rotation::DisplayRotation;
use ssd1306::size::DisplaySize128x32;
use ssd1306::Ssd1306Async;
use static_cell::StaticCell;
use vial::{VIAL_KEYBOARD_DEF, VIAL_KEYBOARD_ID};

// OLED is mounted such that Rotate270 gives the upright vertical layout.
const OLED_ROTATION: DisplayRotation = DisplayRotation::Rotate270;

bind_interrupts!(struct Irqs {
    SAADC => saadc::InterruptHandler;
    TWISPI0 => twim::InterruptHandler<TWISPI0>;
    RNG => rng::InterruptHandler<RNG>;
    EGU0_SWI0 => nrf_sdc::mpsl::LowPrioInterruptHandler;
    CLOCK_POWER => nrf_sdc::mpsl::ClockInterruptHandler;
    RADIO => nrf_sdc::mpsl::HighPrioInterruptHandler;
    TIMER0 => nrf_sdc::mpsl::HighPrioInterruptHandler;
    RTC0 => nrf_sdc::mpsl::HighPrioInterruptHandler;
});

#[embassy_executor::task]
async fn mpsl_task(mpsl: &'static MultiprotocolServiceLayer<'static>) -> ! {
    mpsl.run().await
}

#[embassy_executor::task]
async fn boot_blink(mut led: Output<'static>) {
    // 2 Hz for 5 seconds (10 on/off cycles).
    for _ in 0..10 {
        led.set_high();
        Timer::after_millis(250).await;
        led.set_low();
        Timer::after_millis(250).await;
    }
}

const L2CAP_TXQ: u8 = 3;
const L2CAP_RXQ: u8 = 3;
const L2CAP_MTU: usize = 251;

fn build_sdc<'d, const N: usize>(
    p: nrf_sdc::Peripherals<'d>,
    rng: &'d mut rng::Rng<Async>,
    mpsl: &'d MultiprotocolServiceLayer,
    mem: &'d mut sdc::Mem<N>,
) -> Result<nrf_sdc::SoftdeviceController<'d>, nrf_sdc::Error> {
    sdc::Builder::new()?
        .support_adv()
        .support_peripheral()
        .support_dle_peripheral()
        .support_phy_update_peripheral()
        .support_le_2m_phy()
        .peripheral_count(1)?
        .buffer_cfg(L2CAP_MTU as u16, L2CAP_MTU as u16, L2CAP_TXQ, L2CAP_RXQ)?
        .build(p, rng, mpsl, mem)
}

fn init_adc(adc_pin: AnyInput, adc: Peri<'static, SAADC>) -> Saadc<'static, 1> {
    let config = saadc::Config::default();
    let channel_cfg = saadc::ChannelConfig::single_ended(adc_pin.degrade_saadc());
    interrupt::SAADC.set_priority(interrupt::Priority::P3);

    saadc::Saadc::new(adc, Irqs, config, [channel_cfg])
}

fn ble_addr() -> [u8; 6] {
    let ficr = embassy_nrf::pac::FICR;
    let high = u64::from(ficr.deviceid(1).read());
    let addr = high << 32 | u64::from(ficr.deviceid(0).read());
    let addr = addr | 0x0000_c000_0000_0000;
    unwrap!(addr.to_le_bytes()[..6].try_into())
}

/// Diagnostic boot marker: show a stage label and RESETREAS on the OLED.
async fn show_stage(display: &mut oled_ui::OledDisplay, label: &str, resetreas: u32) {
    use core::fmt::Write as _;
    let _ = display.set_display_on(true).await;
    let _ = display.clear(BinaryColor::Off);
    let style = MonoTextStyle::new(&FONT_6X10, BinaryColor::On);
    let _ = Text::new(label, Point::new(0, 10), style).draw(display);
    let mut s: rmk::heapless::String<12> = rmk::heapless::String::new();
    let _ = write!(s, "R:{:02X}", resetreas & 0xFF);
    let _ = Text::new(&s, Point::new(0, 22), style).draw(display);
    let mut h: rmk::heapless::String<12> = rmk::heapless::String::new();
    let _ = write!(h, "H:{:X}", (resetreas >> 16) & 0xF);
    let _ = Text::new(&h, Point::new(0, 34), style).draw(display);
    let _ = Ssd1306Async::flush(display).await;
}

#[embassy_executor::main]
async fn main(spawner: Spawner) {
    info!("number17 start");

    // External 32 MHz + 32.768 kHz crystals, DCDC enabled.
    let mut config = embassy_nrf::config::Config::default();
    config.hfclk_source = embassy_nrf::config::HfclkSource::ExternalXtal;
    config.lfclk_source = embassy_nrf::config::LfclkSource::ExternalXtal;
    config.dcdc.reg1 = true;
    let p = embassy_nrf::init(config);

    // Latched reset causes from the POWER peripheral (nRF52832 RESETREAS).
    let resetreas = unsafe { core::ptr::read_volatile(0x4000_0400 as *const u32) };

    // P0.10: PMOS gate, low = ON. The OLED shares this rail, so keep it on.
    let pmos = Output::new(p.P0_10, Level::Low, OutputDrive::Standard);
    pmos.persist();

    // P0.26: RGB data, held low (RGB not populated / temporarily abandoned).
    let mut rgb_data = Output::new(p.P0_26, Level::Low, OutputDrive::Standard);
    rgb_data.set_low();
    rgb_data.persist();

    // LED2 is no longer used as an OLED diagnostic; keep it off.
    let led2 = Output::new(p.P0_24, Level::Low, OutputDrive::Standard);
    led2.persist();

    // Diagnostic: keep LED1 solid ON while the firmware is alive.
    let mut led1 = Output::new(p.P0_23, Level::High, OutputDrive::Standard);
    led1.set_high();
    led1.persist();

    // Initialize the OLED before MPSL/BLE starts.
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

    Timer::after(Duration::from_millis(100)).await;
    let mut oled_addr = 0x3C;
    for addr in [0x3C, 0x3D] {
        if matches!(
            with_timeout(Duration::from_millis(50), i2c.write(addr, &[0x00, 0xAE])).await,
            Ok(Ok(()))
        ) {
            oled_addr = addr;
            break;
        }
    }

    let interface = I2CInterface::new(i2c, oled_addr, 0x40);
    let mut display = Ssd1306Async::new(interface, DisplaySize128x32, OLED_ROTATION)
        .into_buffered_graphics_mode();
    let _ = DisplayConfigAsync::init(&mut display).await;
    let _ = display.set_display_on(true).await;
    show_stage(&mut display, "1", resetreas).await;

    let mpsl_p = mpsl::Peripherals::new(p.RTC0, p.TIMER0, p.TEMP, p.PPI_CH19, p.PPI_CH30, p.PPI_CH31);
    let lfclk_cfg = mpsl::raw::mpsl_clock_lfclk_cfg_t {
        source: mpsl::raw::MPSL_CLOCK_LF_SRC_XTAL as u8,
        rc_ctiv: 0,
        rc_temp_ctiv: 0,
        accuracy_ppm: 50,
        skip_wait_lfclk_started: mpsl::raw::MPSL_DEFAULT_SKIP_WAIT_LFCLK_STARTED != 0,
    };

    static MPSL: StaticCell<MultiprotocolServiceLayer> = StaticCell::new();
    static SESSION_MEM: StaticCell<mpsl::SessionMem<1>> = StaticCell::new();
    let mpsl = MPSL.init(unwrap!(mpsl::MultiprotocolServiceLayer::with_timeslots(
        mpsl_p,
        Irqs,
        lfclk_cfg,
        SESSION_MEM.init(mpsl::SessionMem::new())
    )));
    spawner.spawn(mpsl_task(&*mpsl).unwrap());

    let sdc_p = sdc::Peripherals::new(
        p.PPI_CH17, p.PPI_CH18, p.PPI_CH20, p.PPI_CH21, p.PPI_CH22, p.PPI_CH23, p.PPI_CH24, p.PPI_CH25,
        p.PPI_CH26, p.PPI_CH27, p.PPI_CH28, p.PPI_CH29,
    );
    let mut rng = rng::Rng::new(p.RNG, Irqs);
    let mut sdc_mem = sdc::Mem::<4696>::new();
    let sdc = unwrap!(build_sdc(sdc_p, &mut rng, mpsl, &mut sdc_mem));

    let flash = Flash::take(mpsl, p.NVMC);

    // Matrix: rows are inputs, columns are outputs (COL2ROW).
    let (row_pins, col_pins) = config_matrix_pins_nrf!(
        peripherals: p,
        input: [P0_04, P0_05, P0_03, P0_25, P0_27],
        output: [P0_29, P0_30, P0_28, P0_31]
    );

    // Battery ADC on P0.02 (AIN0), 806K/2M divider.
    let adc_pin = p.P0_02.degrade_saadc();
    let saadc = init_adc(adc_pin, p.SAADC);
    saadc.calibrate().await;
    show_stage(&mut display, "2", resetreas).await;

    // EC11 on P0.11/P0.09. Pin order is swapped so clockwise = volume up.
    // DetentPhase emits one event per detent and suppresses contact bounce.
    let pin_a = Input::new(p.P0_09, Pull::Up);
    let pin_b = Input::new(p.P0_11, Pull::Up);
    let mut encoder =
        RotaryEncoder::with_phase(pin_a, pin_b, encoder_phase::DetentPhase::new(), 0).with_debounce(5);

    let device_config = DeviceConfig {
        vid: 0x4c4b,
        pid: 0x4643,
        manufacturer: "a741725193",
        product_name: "numpad17",
        ..DeviceConfig::default()
    };
    let vial_config = VialConfig::new(VIAL_KEYBOARD_ID, VIAL_KEYBOARD_DEF, &[(0, 0), (1, 0)]);
    let storage_config = StorageConfig {
        start_addr: 0x70000,
        // 15 sectors (60 KB) for RMK/Vial; last sector 0x7F000 is reserved.
        num_sectors: 15,
        ..Default::default()
    };
    let rmk_config = RmkConfig {
        device_config,
        vial_config,
        ble_battery_config: BleBatteryConfig::default(),
        storage_config,
    };

    let mut keymap_data = KeymapData::new_with_encoder(
        keymap::get_default_keymap(),
        keymap::get_default_encoder_map(),
    );
    let mut behavior_config = BehaviorConfig::default();
    let per_key_config = PositionalConfig::default();
    let (keymap, mut storage) = initialize_keymap_and_storage(
        &mut keymap_data,
        flash,
        &storage_config,
        &mut behavior_config,
        &per_key_config,
    )
    .await;
    show_stage(&mut display, "3", resetreas).await;

    let debouncer = DefaultDebouncer::new();
    let mut matrix = Matrix::<_, _, _, { keymap::ROW }, { keymap::COL }, true>::new(
        row_pins,
        col_pins,
        debouncer,
    );
    let mut keyboard = Keyboard::new(&keymap);
    let host_service = HostService::new(&keymap, &rmk_config);

    let mut ble_transport =
        BleTransport::new(sdc, ble_addr(), rmk_config).with_host_service(&host_service);

    let mut adc_device = NrfAdc::new(
        saadc,
        [AnalogEventType::Battery],
        [0],
        Duration::from_secs(12),
        None,
    );
    let mut batt_proc = BatteryProcessor::new(2000, 2806);

    show_stage(&mut display, "4", resetreas).await;

    // Diagnostic D2: only display_task + core RMK tasks, no custom
    // layer/battery/led/activity/settings tasks and no watchdog.
    show_stage(&mut display, "CORE", resetreas).await;
    spawner.spawn(tasks::display_task(display).unwrap());

    run_all!(
        matrix,
        encoder,
        adc_device,
        storage,
        ble_transport,
        batt_proc,
        keyboard
    )
    .await;
}
