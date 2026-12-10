#pragma once

/**
 * nRF52 BLE connection parameters (RAK4631 and other ARCH_NRF52 targets).
 *
 * Units:
 *   - min_conn_interval / max_conn_interval: 1.25 ms (e.g. 24 = 30 ms)
 *   - slave_latency: number of connection events the peripheral may skip
 *   - conn_sup_timeout: 10 ms (e.g. 600 = 6 s)
 *
 * Must satisfy: conn_sup_timeout * 10 ms > (1 + slave_latency) * max_conn_interval * 1.25 ms * 2
 *
 * The firmware uses a fast profile during connect / PhoneAPI config sync, then switches to the
 * slow profile for steady state (same pattern as NimbleBluetooth on ESP32).
 *
 * --- Test presets (copy one block over the DEFAULT block below) ---
 *
 * PRESET: MeshCore companion (15–30 ms, higher latency)
 *   FAST:  min=12, max=24, latency=0, timeout=200
 *   SLOW:  min=12, max=24, latency=4, timeout=200
 *
 * PRESET: Power save ~100 ms
 *   FAST:  min=24, max=40, latency=0, timeout=600
 *   SLOW:  min=64, max=96, latency=4, timeout=600
 *
 * PRESET: Power save ~200 ms (app will feel sluggish)
 *   FAST:  min=40, max=80, latency=0, timeout=600
 *   SLOW:  min=128, max=192, latency=6, timeout=800
 *
 * PRESET: Aggressive power save ~400 ms (may upset some phones)
 *   FAST:  min=80, max=120, latency=0, timeout=600
 *   SLOW:  min=256, max=320, latency=10, timeout=1000
 */

// DEFAULT — aligned with NimbleBluetooth requestHighThroughput / requestLowerPowerConnection
/*
#define NRF52_BLE_CONN_FAST_MIN_INTERVAL 6    // 7.5 ms
#define NRF52_BLE_CONN_FAST_MAX_INTERVAL 12   // 15 ms
#define NRF52_BLE_CONN_FAST_SLAVE_LATENCY 0
#define NRF52_BLE_CONN_FAST_SUP_TIMEOUT 600   // 6 s

#define NRF52_BLE_CONN_SLOW_MIN_INTERVAL 24   // 30 ms
#define NRF52_BLE_CONN_SLOW_MAX_INTERVAL 40   // 50 ms
#define NRF52_BLE_CONN_SLOW_SLAVE_LATENCY 2
#define NRF52_BLE_CONN_SLOW_SUP_TIMEOUT 600   // 6 s
*/

// Power save ~100 ms
#define NRF52_BLE_CONN_FAST_MIN_INTERVAL 80
#define NRF52_BLE_CONN_FAST_MAX_INTERVAL 120
#define NRF52_BLE_CONN_FAST_SLAVE_LATENCY 0
#define NRF52_BLE_CONN_FAST_SUP_TIMEOUT 600

#define NRF52_BLE_CONN_SLOW_MIN_INTERVAL 128
#define NRF52_BLE_CONN_SLOW_MAX_INTERVAL 192
#define NRF52_BLE_CONN_SLOW_SLAVE_LATENCY 6
// Apple limits (Accessory Design Guidelines): timeout 2-6 s, max interval x (latency + 1) <= 2 s and x 3 < timeout.
// 240 ms x 7 = 1.68 s, x 3 = 5.04 s < 6 s. iOS rejects an update that breaks them (8 s did).
#define NRF52_BLE_CONN_SLOW_SUP_TIMEOUT 600
// PPCP (GAP preferred connection parameters) — steady-state hint for centrals that read it
#define NRF52_BLE_PPCP_MIN_INTERVAL NRF52_BLE_CONN_SLOW_MIN_INTERVAL
#define NRF52_BLE_PPCP_MAX_INTERVAL NRF52_BLE_CONN_SLOW_MAX_INTERVAL
#define NRF52_BLE_PPCP_SLAVE_LATENCY NRF52_BLE_CONN_SLOW_SLAVE_LATENCY
#define NRF52_BLE_PPCP_SUP_TIMEOUT NRF52_BLE_CONN_SLOW_SUP_TIMEOUT
