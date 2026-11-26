# LowMesh changes to Meshtastic firmware

Private fork. Local git only: the `upstream` remote can fetch but has push disabled, and the folder is in `D:\LowMesh\.gitignore`.

- **Base:** `v2.8.2.d5f1619` (alpha)
- **Branch:** `lowmesh`, one commit per area
- **Previous base:** tag `ranger-2.7.26` is `firmware-2.7.26.54e0d8d_RANGER` exactly, split into the same areas on `v2.7.26.54e0d8d`.

## Build

```
pio run -e lowmesh-pocket-scout
pio run -e lowmesh-pocket-ranger
pio run -e lowmesh-pocket-solar
pio run -e lowmesh-pocket-ranger-gpsdebug   # raw NMEA, 5 Hz, GPS status every 2 s
```

Output: `.pio/build/<env>/firmware-<env>-*.uf2`

MeshCore pins a different `framework-arduinoadafruitnrf52`. Build it with `meshcore-lowmesh\lowmesh_build.cmd` (separate PlatformIO core dir), and never build both at once.

## Upgrading to a new Meshtastic release

```
git fetch --depth 1 upstream tag <new-tag>
git switch -c lowmesh-next lowmesh
git rebase --onto <new-tag> v2.8.2.d5f1619 lowmesh-next
# fix conflicts commit by commit, build, test, then move `lowmesh` to lowmesh-next
```

## Device family

| Device | Variant folder | Env | Status |
|---|---|---|---|
| Pocket-Scout (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-scout` | builds; same PCB |
| Pocket-Ranger (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-ranger` | ported, builds |
| Pocket-Solar (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-solar` | builds; same PCB |
| BaseCamp-PoE | – | – | needs hardware details |

Scout, Ranger and Solar share one PCB, so they share the variant; each env adds `LOWMESH_DEVICE_POCKET_{SCOUT,RANGER,SOLAR}`. PRO = GNSS + SHT40. Plan: decide PRO at boot by whether the SHT40 answers on I2C.

On each upgrade, run `git diff <old-tag> <new-tag> -- variants/nrf52840/rak4631` and port anything relevant into `lowmesh_pocket`.

## Change list

Every change to a shared `src/` file is behind a flag that only the `lowmesh_pocket` envs set, except the `SafeFile` flush. With the flags off, the code is upstream's line for line. `variantDefaultModuleConfig()` can't be used for module defaults: upstream calls it from `installDefaultConfig()`, before `installDefaultModuleConfig()` overwrites them.

| Area | What | Where | Gate | Upstream |
|---|---|---|---|---|
| Board | LC76G GNSS wiring (VCC 36, RST 34, PPS 25, 3D-fix 24), BUTTON1 on 33, BUTTON3/4 off, blue LED on LED1, WisBlock IO consts, ringtone override off | `variants/nrf52840/lowmesh_pocket/variant.h/.cpp` | own variant | n/a |
| Board | Battery curve down to 2.9 V | `variant.h` `OCV_ARRAY` | own variant | n/a |
| Board | Default region US, GPS mode DISABLED | env `USERPREFS_*` flags | own env | n/a |
| Board | Skip nrfutil DFU zip (crashes on Windows) | `disable_dfu_zip.py` | own env | n/a |
| Board | Env inherits `${nrf52_base.extra_scripts}`. 2.8.2's `nrf52_lto.py` keeps the framework core and ISR objects out of whole-image LTO; without it the link fails with "offset out of range" in FreeRTOS `port.c`. Keep this in any new LowMesh env. | `lowmesh_pocket/platformio.ini` | own env | n/a |
| LoRa | Real duty-cycled RX: minSymbols 4, so the 8-symbol wake window is shorter than the 16-symbol preamble and the SX1262 sleeps. 2.8.2 itself uses continuous RX. | `src/mesh/SX126xInterface.cpp` | `LOWMESH_RX_DUTY_MIN_SYMBOLS` | no |
| BLE | Fast conn params during config, slow (latency 6) after; PPCP; adv 152 ms–1 s; +4 dBm TX | `src/platform/nrf52/NRF52Bluetooth.cpp`, `NRF52BleConnParams.h` | `LOWMESH_BLE_CONN_PARAMS` | no |
| BLE | Device name `LowMesh_MT_xxxx` | `src/main.cpp` | `LOWMESH_BLE_NAME_PREFIX` | no |
| Buzzer/button | Boot beep; long-long press toggles buzzer (`INPUT_BROKER_BUZZER_TOGGLE`); buzzer off by default | `buzz.*`, `InputBroker.*`, `SystemCommandsModule.cpp`, `main.cpp`, `NodeDB.cpp` (ext-notif defaults) | `LOWMESH_BUZZER` | no |
| Buzzer/button | Device defaults: buzzer mode ALL, button on PIN_BUTTON1, buzzer pin unset | `variant.cpp` `variantDefaultConfig()` | own variant | n/a |
| Buzzer/button | Nag timeout 5 s | env `USERPREFS_RINGTONE_NAG_SECS=5` | own env | n/a |
| Notify/LED | Stop RTTTL when buzzer is off, cap thread delay while nagging, power down buzzer pin (~110 mA leak), nRF52 high drive, prime tone | `ExternalNotificationModule.cpp` | `LOWMESH_BUZZER` | candidate |
| Notify/LED | Nag cutoff only armed on a new nag (upstream re-arms every packet, so it never expires) | `ExternalNotificationModule.cpp` | `LOWMESH_BUZZER` | **PR candidate** |
| Notify/LED | Status LED doesn't fight ext-notif on a shared pin | `StatusLEDModule.cpp` | `LOWMESH_BUZZER` | **PR candidate** |
| GNSS | L76K/LC76G NMEA baud discovery, CAS init, passive detect, L76K probed before Airoha, GPS_DEBUG status. | `src/gps/GPS.cpp/.h` | `GPS_L76K`, `GPS_DEBUG` | partly |
| Fix | `SafeFile` flush before close | `src/SafeFile.cpp` | none | **PR candidate** |

Dropped in the 2.8.2 port:
- **SHT4x readSerial fallback.** 2.8.2 replaced `SHT4XSensor` with the generic `SHTXXSensor`, which doesn't call `readSerial()`. Verify on hardware that the SHT40 is detected.
- **Start melody block in `main.cpp`.** Upstream moved it after `lateInitVariant()`. The boot beep stays after router creation.

## To do

- Add `src/lowmesh/`: device identity, PRO detection and the custom app command module.
