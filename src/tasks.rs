use core::sync::atomic::Ordering;

use embassy_sync::signal::Signal;
use embassy_time::{Duration, Instant, Ticker};
use rmk::ble;
use rmk::embassy_futures::select::{Either, select};
use rmk::event::{
    ActionEvent, BatteryStatusEvent, EventSubscriber, KeyboardEvent, LayerChangeEvent, LedIndicatorEvent,
    SubscribableEvent,
};
use rmk::state::{current_ble_status, current_sleep_state};
use rmk::storage::{UserSettings, read_user_settings, write_user_settings};
use rmk::types::action::Action;
use rmk::types::battery::BatteryStatus;
use rmk::types::ble::BleState;
use ssd1306::Ssd1306Async;

use crate::oled_ui::{self, FOCUS_DEBOUNCE, FOCUS_NONE, FOCUS_OLED, FOCUS_SLEEP, OledDisplay, UiSnapshot};
use crate::ui_state::{
    BATTERY, DEBOUNCE_MS, DEFAULT_DEBOUNCE_MS, LAYER, NUM_LOCK, OLED_MINUTES, SLEEP_HOURS, UI_EVENTS, UiEvent,
    next_debounce_ms, next_oled_minutes, next_sleep_hours, valid_debounce_ms, valid_oled_minutes, valid_sleep_hours,
};

static SETTINGS_CHANGE: Signal<rmk::RawMutex, UserSettings> = Signal::new();

const FOCUS_DURATION_MS: u64 = 1500;

#[embassy_executor::task]
pub async fn layer_task() -> ! {
    let mut sub = LayerChangeEvent::subscriber();
    loop {
        let event = sub.next_event().await;
        LAYER.store(event.0, Ordering::Relaxed);
        let _ = UI_EVENTS.try_send(UiEvent::Redraw);
    }
}

#[embassy_executor::task]
pub async fn battery_task() -> ! {
    let mut sub = BatteryStatusEvent::subscriber();
    loop {
        let event = sub.next_event().await;
        let level = match event.0 {
            BatteryStatus::Available { level: Some(level), .. } => level.min(100),
            _ => 255,
        };
        BATTERY.store(level, Ordering::Relaxed);
        let _ = UI_EVENTS.try_send(UiEvent::Redraw);
    }
}

#[embassy_executor::task]
pub async fn led_task() -> ! {
    let mut sub = LedIndicatorEvent::subscriber();
    loop {
        let event = sub.next_event().await;
        NUM_LOCK.store(event.0.num_lock(), Ordering::Relaxed);
        let _ = UI_EVENTS.try_send(UiEvent::Redraw);
    }
}

#[embassy_executor::task]
pub async fn activity_task() -> ! {
    let mut sub = KeyboardEvent::subscriber();
    loop {
        let _event = sub.next_event().await;
        let _ = UI_EVENTS.try_send(UiEvent::Activity);
    }
}

#[embassy_executor::task]
pub async fn settings_task() -> ! {
    // Load persisted settings (defaults if nothing valid is stored yet).
    let mut sleep_hours = crate::ui_state::DEFAULT_SLEEP_HOURS;
    let mut oled_minutes = crate::ui_state::DEFAULT_OLED_MINUTES;
    let mut debounce_ms = DEFAULT_DEBOUNCE_MS;
    if let Some(saved) = read_user_settings().await {
        if valid_sleep_hours(saved.sleep_hours) {
            sleep_hours = saved.sleep_hours;
        }
        if valid_oled_minutes(saved.oled_minutes) {
            oled_minutes = saved.oled_minutes;
        }
        if valid_debounce_ms(saved.debounce_ms) {
            debounce_ms = saved.debounce_ms;
        }
    }
    SLEEP_HOURS.store(sleep_hours, Ordering::Relaxed);
    OLED_MINUTES.store(oled_minutes, Ordering::Relaxed);
    DEBOUNCE_MS.store(debounce_ms, Ordering::Relaxed);
    rmk::debounce::set_debounce_threshold_ms(debounce_ms as u16);
    ble::set_sleep_timeout_seconds(sleep_hours as u32 * 3600);
    let _ = UI_EVENTS.try_send(UiEvent::Redraw);

    let mut action_sub = ActionEvent::subscriber();
    loop {
        match select(action_sub.next_event(), SETTINGS_CHANGE.wait()).await {
            Either::First(event) => {
                if !event.keyboard_event.pressed {
                    continue;
                }
                match event.action {
                    Action::User(6) => {
                        let next = next_sleep_hours(SLEEP_HOURS.load(Ordering::Relaxed));
                        SLEEP_HOURS.store(next, Ordering::Relaxed);
                        ble::set_sleep_timeout_seconds(next as u32 * 3600);
                        SETTINGS_CHANGE.signal(UserSettings {
                            sleep_hours: next,
                            oled_minutes: OLED_MINUTES.load(Ordering::Relaxed),
                            debounce_ms: DEBOUNCE_MS.load(Ordering::Relaxed),
                        });
                        let _ = UI_EVENTS.try_send(UiEvent::FocusSleep);
                    }
                    Action::User(7) => {
                        let next = next_oled_minutes(OLED_MINUTES.load(Ordering::Relaxed));
                        OLED_MINUTES.store(next, Ordering::Relaxed);
                        SETTINGS_CHANGE.signal(UserSettings {
                            sleep_hours: SLEEP_HOURS.load(Ordering::Relaxed),
                            oled_minutes: next,
                            debounce_ms: DEBOUNCE_MS.load(Ordering::Relaxed),
                        });
                        let _ = UI_EVENTS.try_send(UiEvent::FocusOled);
                    }
                    Action::User(8) => {
                        let next = next_debounce_ms(DEBOUNCE_MS.load(Ordering::Relaxed));
                        DEBOUNCE_MS.store(next, Ordering::Relaxed);
                        rmk::debounce::set_debounce_threshold_ms(next as u16);
                        SETTINGS_CHANGE.signal(UserSettings {
                            sleep_hours: SLEEP_HOURS.load(Ordering::Relaxed),
                            oled_minutes: OLED_MINUTES.load(Ordering::Relaxed),
                            debounce_ms: next,
                        });
                        let _ = UI_EVENTS.try_send(UiEvent::FocusDebounce);
                    }
                    _ => {}
                }
            }
            Either::Second(settings) => {
                let _ = write_user_settings(settings).await;
            }
        }
    }
}

#[embassy_executor::task]
pub async fn display_task(mut display: OledDisplay) -> ! {
    let mut screen_on = true;
    let mut last_activity = Instant::now();
    let mut focus = FOCUS_NONE;
    let mut focus_until: Option<Instant> = None;
    let mut last_snapshot: Option<UiSnapshot> = None;
    let mut ticker = Ticker::every(Duration::from_millis(100));

    let _ = display.set_display_on(true).await;

    loop {
        match select(UI_EVENTS.receive(), ticker.next()).await {
            Either::First(event) => {
                let now = Instant::now();
                match event {
                    UiEvent::Activity => {
                        last_activity = now;
                    }
                    UiEvent::FocusSleep => {
                        last_activity = now;
                        focus = FOCUS_SLEEP;
                        focus_until = Some(now + Duration::from_millis(FOCUS_DURATION_MS));
                    }
                    UiEvent::FocusOled => {
                        last_activity = now;
                        focus = FOCUS_OLED;
                        focus_until = Some(now + Duration::from_millis(FOCUS_DURATION_MS));
                    }
                    UiEvent::FocusDebounce => {
                        last_activity = now;
                        focus = FOCUS_DEBOUNCE;
                        focus_until = Some(now + Duration::from_millis(FOCUS_DURATION_MS));
                    }
                    UiEvent::Redraw => {}
                }
            }
            Either::Second(_) => {}
        }

        let now = Instant::now();
        if let Some(until) = focus_until {
            if now >= until {
                focus = FOCUS_NONE;
                focus_until = None;
            }
        }

        let sleeping = current_sleep_state();
        let oled_minutes = OLED_MINUTES.load(Ordering::Relaxed).max(1) as u64;
        let want_on = !sleeping && now < last_activity + Duration::from_secs(oled_minutes * 60);
        if want_on != screen_on {
            let _ = display.set_display_on(want_on).await;
            screen_on = want_on;
            if !screen_on {
                last_snapshot = None;
            }
        }
        if !screen_on {
            continue;
        }

        let ble_status = current_ble_status();
        let ble_state = match ble_status.state {
            BleState::Connected => 2,
            BleState::Advertising => 1,
            BleState::Inactive => 0,
        };
        let battery_raw = BATTERY.load(Ordering::Relaxed);
        let snapshot = UiSnapshot {
            layer: LAYER.load(Ordering::Relaxed),
            battery: if battery_raw == 255 { None } else { Some(battery_raw) },
            active_profile: ble_status.profile.min(2),
            ble_state,
            bonded_mask: ble::bonded_profiles_mask(),
            num_lock: NUM_LOCK.load(Ordering::Relaxed),
            sleep_hours: SLEEP_HOURS.load(Ordering::Relaxed),
            oled_minutes: OLED_MINUTES.load(Ordering::Relaxed),
            debounce_ms: DEBOUNCE_MS.load(Ordering::Relaxed),
            focus,
        };
        if last_snapshot != Some(snapshot) {
            oled_ui::render(&mut display, &snapshot);
            if Ssd1306Async::flush(&mut display).await.is_ok() {
                last_snapshot = Some(snapshot);
            } else {
                last_snapshot = None;
            }
        }
    }
}
