#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zmk/ble.h>
#include <zmk/event_manager.h>
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/events/battery_state_changed.h>

#define BATTERY_LOW_THRESHOLD 20
#define BLINK_INTERVAL_MS 2000 // 2秒周期

/* -------------------------------------------------------------------------- */
/* GPIO & LED 構造体の定義                                                      */
/* -------------------------------------------------------------------------- */
static const struct gpio_dt_spec led_r = GPIO_DT_SPEC_GET_OR(DT_ALIAS(led_red), gpios, {0});
static const struct gpio_dt_spec led_g = GPIO_DT_SPEC_GET_OR(DT_ALIAS(led_green), gpios, {0});
static const struct gpio_dt_spec led_b = GPIO_DT_SPEC_GET_OR(DT_ALIAS(led_blue), gpios, {0});

/* ワークキューに渡すためのカスタム構造体 */
struct led_indicator_ctx {
    struct k_work_delayable dwork;
    uint8_t profile_index;
    bool is_battery_low;
};

static struct led_indicator_ctx led_work_data;

/* -------------------------------------------------------------------------- */
/* LEDの出力補助マクロ（Active Lowのため、1で消灯、0で点灯）                         */
/* -------------------------------------------------------------------------- */
static void set_rgb(bool r, bool g, bool b) {
    if (led_r.port)
        gpio_pin_set_dt(&led_r, r ? 1 : 0);
    if (led_g.port)
        gpio_pin_set_dt(&led_g, g ? 1 : 0);
    if (led_b.port)
        gpio_pin_set_dt(&led_b, b ? 1 : 0);
}

/* -------------------------------------------------------------------------- */
/* k_work の実体（システムワークキューのスレッドから呼び出される）                  */
/* -------------------------------------------------------------------------- */
static void led_work_handler(struct k_work *work) {
    struct k_work_delayable *dwork = k_work_delayable_from_work(work);
    struct led_indicator_ctx *ctx = CONTAINER_OF(dwork, struct led_indicator_ctx, dwork);

    // バッテリー低下時は「赤」の点滅を最優先する
    if (ctx->is_battery_low) {
        for (int i = 0; i < 3; i++) {
            set_rgb(true, false, false); // 赤点灯
            k_msleep(150);
            set_rgb(false, false, false); // 消灯
            k_msleep(150);
        }
        // 2秒後に再度このハンドラをキューに入れる（ループ動作）
        k_work_reschedule(&ctx->dwork, K_MSEC(BLINK_INTERVAL_MS));
        return;
    }

    // 通常時のプロファイル切り替え点滅（5色表現のパターン例）
    // プロファイルごとに点滅させる色と組み合わせを決定
    bool r = false, g = false, b = false;
    switch (ctx->profile_index % 5) {
    case 0:
        g = true;
        break; // 緑
    case 1:
        b = true;
        break; // 青
    case 2:
        r = true;
        g = true;
        break; // 黄
    case 3:
        g = true;
        b = true;
        break; // シアン
    case 4:
        r = true;
        b = true;
        break; // マゼンタ
    }

    // 選択された色を2回短く点滅させる
    set_rgb(false, false, false);
    for (int i = 0; i < 2; i++) {
        set_rgb(r, g, b);
        k_msleep(200);
        set_rgb(false, false, false);
        k_msleep(800);
    }
    set_rgb(false, false, false);
    // 2秒後に再スケジュールしてループさせる
    k_work_reschedule(&ctx->dwork, K_MSEC(BLINK_INTERVAL_MS));
}

/* -------------------------------------------------------------------------- */
/* ZMK イベントリスナー (Bluetoothプロファイル変更)                              */
/* -------------------------------------------------------------------------- */
static int ble_profile_listener(const zmk_event_t *eh) {
    const struct zmk_ble_active_profile_changed *ev = as_zmk_ble_active_profile_changed(eh);
    if (ev) {
        led_work_data.profile_index = ev->index;
        // ワークをキューに投入（すでに実行中の場合はスキップ/上書きされる）
        k_work_reschedule(&led_work_data.dwork, K_NO_WAIT);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(ble_profile_ctrl, ble_profile_listener);
ZMK_SUBSCRIPTION(ble_profile_ctrl, zmk_ble_active_profile_changed);

/* -------------------------------------------------------------------------- */
/* ZMK イベントリスナー (バッテリー残量変化)                                    */
/* -------------------------------------------------------------------------- */
static int battery_level_listener(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
    if (ev) {
        if (ev->state_of_charge <= BATTERY_LOW_THRESHOLD) {
            if (!led_work_data.is_battery_low) {
                led_work_data.is_battery_low = true;
                k_work_reschedule(&led_work_data.dwork, K_NO_WAIT); // 低下した瞬間に警告点滅
            }
        } else {
            led_work_data.is_battery_low = false;
        }
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(battery_ctrl, battery_level_listener);
ZMK_SUBSCRIPTION(battery_ctrl, zmk_battery_state_changed);

/* -------------------------------------------------------------------------- */
/* 初期化関数                                                                 */
/* -------------------------------------------------------------------------- */
static int bnd_led_init(const struct device *dev) {
    if (led_r.port)
        gpio_pin_configure_dt(&led_r, GPIO_OUTPUT_INACTIVE);
    if (led_g.port)
        gpio_pin_configure_dt(&led_g, GPIO_OUTPUT_INACTIVE);
    if (led_b.port)
        gpio_pin_configure_dt(&led_b, GPIO_OUTPUT_INACTIVE);

    // 起動時はすべて消灯 (Active Lowなので確実にする)
    set_rgb(false, false, false);

    // 遅延付きワークの初期化
    k_work_init_delayable(&led_work_data.dwork, led_work_handler);
    led_work_data.is_battery_low = false;
    led_work_data.profile_index = 0;

    // 起動直後に最初の点滅ループを開始
    k_work_schedule(&led_work_data.dwork, K_MSEC(500));

    return 0;
}

// カーネル初期化段階で自動実行
SYS_INIT(bnd_led_init, APPLICATION, CONFIG_APPLICATION_INIT_PRIORITY);