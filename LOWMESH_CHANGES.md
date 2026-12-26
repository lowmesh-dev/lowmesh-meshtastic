# LowMesh changes to Meshtastic firmware

Public fork: https://github.com/lowmesh-dev/lowmesh-meshtastic. Releases (uf2/zip/hex per device) are on its Releases page. The `upstream` remote (meshtastic/firmware) is fetch-only.

- **Base:** `v2.8.2.d5f1619` (alpha)
- **Branches:** one per Meshtastic version, one commit per area
  - `lowmesh-2.8` (default): on `v2.8.2.d5f1619`, Pocket-Scout/Ranger/Solar
  - `lowmesh-2.7`: the earlier Ranger-only firmware on `v2.7.26.54e0d8d`, kept for reference (none of the later fixes)
- **Releases:** tag `lowmesh-v<version>` on the commit the release files were built from

## Build

```
pio run -e lowmesh-pocket-scout
pio run -e lowmesh-pocket-ranger
pio run -e lowmesh-pocket-solar
pio run -e lowmesh-pocket-ranger-gpsdebug   # raw NMEA, 5 Hz, GPS status every 2 s
```

Output in `.pio/build/<env>/`, named `firmware-<env>-<Meshtastic version>.<upstream commit>`:

| File | Use |
|---|---|
| `.uf2` | Drag onto the bootloader USB drive (double-tap reset) |
| `.zip` | nRF DFU package: BLE OTA from the nRF/Meshtastic apps, or `adafruit-nrfutil dfu serial` over USB |
| `.hex` | SWD flashing (J-Link, nrfjprog, pyOCD) |

The LowMesh version inside the build carries the fork's `HEAD` commit (e.g. `1.0.0.9e7fe03`), so commit and push before building a release; old builds stay in the folder.

MeshCore pins a different `framework-arduinoadafruitnrf52`. Build it with `meshcore-lowmesh\lowmesh_build.cmd` (separate PlatformIO core dir), and never build both at once.

## Upgrading to a new Meshtastic release

```
git fetch upstream tag <new-tag>
git switch -c lowmesh-<new> lowmesh-2.8
git rebase --onto <new-tag> v2.8.2.d5f1619 lowmesh-<new>
# fix conflicts commit by commit, update custom_meshtastic_sha, build, test,
# push the new branch and make it the default; keep lowmesh-2.8 as it is
```

## Device family

| Device | Variant folder | Env | Status |
|---|---|---|---|
| Pocket-Scout (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-scout` | builds; same PCB |
| Pocket-Ranger (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-ranger` | builds; same PCB |
| Pocket-Solar (std / PRO) | `variants/nrf52840/lowmesh_pocket` | `lowmesh-pocket-solar` | builds; same PCB |
| BaseCamp-PoE | – | – | needs hardware details |

Scout, Ranger and Solar share one PCB, so they share the variant; each env adds `LOWMESH_DEVICE_POCKET_{SCOUT,RANGER,SOLAR}`. PRO = GNSS + SHT40. PRO is decided at boot by whether the SHT40 answers on I2C.

On each upgrade, run `git diff <old-tag> <new-tag> -- variants/nrf52840/rak4631` and port anything relevant into `lowmesh_pocket`.

## Change list

Every change to a shared `src/` file is behind a flag that only the `lowmesh_pocket` envs set, except the `SafeFile` flush. With the flags off, the code is upstream's line for line. `variantDefaultModuleConfig()` can't be used for module defaults: upstream calls it from `installDefaultConfig()`, before `installDefaultModuleConfig()` overwrites them.

| Area | What | Where | Gate | Upstream |
|---|---|---|---|---|
| Board | LC76G GNSS wiring (VCC 36, RST 34, PPS 25, 3D-fix 24), BUTTON1 on 33, BUTTON3/4 off, blue LED on LED1, WisBlock IO consts, ringtone override off | `variants/nrf52840/lowmesh_pocket/variant.h/.cpp` | own variant | n/a |
| Board | Battery curve: 100% at 4.15 V, 0% at 2.9 V | `variant.h` `OCV_ARRAY` | own variant | n/a |
| Board | USB power detected from the nRF52840 VBUS pin (USB-C 5 V), not guessed from battery voltage above 100% | `src/Power.cpp` `isVbusIn()` | `LOWMESH_POCKET` | no |
| Board | Default region US, GPS mode DISABLED | env `USERPREFS_*` flags | own env | n/a |
| Board | Env inherits `${nrf52_base.extra_scripts}`. 2.8.2's `nrf52_lto.py` keeps the framework core and ISR objects out of whole-image LTO; without it the link fails with "offset out of range" in FreeRTOS `port.c`. Keep this in any new LowMesh env. | `lowmesh_pocket/platformio.ini` | own env | n/a |
| LoRa | Real duty-cycled RX: minSymbols 4, so the 8-symbol wake window is shorter than the 16-symbol preamble and the SX1262 sleeps. 2.8.2 itself uses continuous RX. | `src/mesh/SX126xInterface.cpp` | `LOWMESH_RX_DUTY_MIN_SYMBOLS` | no |
| BLE | Fast conn params (100–150 ms) during config, slow (160–240 ms, latency 6, 6 s timeout) after, both within Apple's limits; PPCP; adv 20 ms for 30 s then 1022.5 ms (Apple QA1931); +4 dBm TX; logs the params the phone settles on | `src/platform/nrf52/NRF52Bluetooth.cpp`, `NRF52BleConnParams.h` | `LOWMESH_BLE_CONN_PARAMS` | no |
| BLE | Device name `LowMesh_MT_XXXX` (last 2 MAC bytes, uppercase hex) | `src/main.cpp` | `LOWMESH_BLE_NAME_PREFIX` | no |
| Names | Default node names in uppercase hex: long `LowMesh AB3C`, short `AB3C` (set on first boot / factory reset only), from the last 2 MAC bytes. Upstream uses the node number, which since 2.8 comes from the public key, so a factory reset gave `22E1_0C67` as BLE name instead of `LowMesh_MT_0C67`. Units already renamed that way are corrected at boot; names the user chose are left alone. BLE name check for the default short name ignores case | `src/lowmesh/LowMeshNames.h`, `src/mesh/NodeDB.cpp`, `src/main.cpp` | `LOWMESH_UPPERCASE_NAMES`, `LOWMESH_LONG_NAME_PREFIX` | no |
| Version | Meshtastic version pinned to the upstream base commit (`custom_meshtastic_sha = d5f1619` -> `2.8.2.d5f1619`, also the file names); LowMesh version = `custom_lowmesh_version` + fork commit (`1.0.0.9e7fe03`): info packet, BLE DIS Software Rev, boot log. Update `custom_meshtastic_sha` when rebasing on a new upstream | `bin/readprops.py`, `bin/platformio-pre.py`, `bin/platformio-custom.py`, Pocket `platformio.ini`, `src/lowmesh/LowMeshDevice.*`, `NRF52Bluetooth.cpp` | `custom_meshtastic_sha`, `custom_lowmesh_version` | no |
| BLE | Service Changed indication to each bonded phone once per firmware version, so Android rediscovers the GATT table after an update (state in `/prefs/lowmesh_gatt.bin`). Secured callback also registered in NO_PIN mode | `src/lowmesh/LowMeshBleGatt.*`, 3 hooks in `NRF52Bluetooth.cpp` | `LOWMESH_BLE_SERVICE_CHANGED` | no |
| Buzzer/button | Boot beep; long-long press toggles buzzer (`INPUT_BROKER_BUZZER_TOGGLE`); buzzer off by default | `buzz.*`, `InputBroker.*`, `SystemCommandsModule.cpp`, `main.cpp`, `NodeDB.cpp` (ext-notif defaults) | `LOWMESH_BUZZER` | no |
| Buzzer/button | Device defaults: buzzer mode ALL, button on PIN_BUTTON1, buzzer pin unset | `variant.cpp` `variantDefaultConfig()` | own variant | n/a |
| Buzzer/button | Nag timeout 5 s | env `USERPREFS_RINGTONE_NAG_SECS=5` | own env | n/a |
| Notify/LED | Stop RTTTL when buzzer is off, cap thread delay while nagging, power down buzzer pin (~110 mA leak), nRF52 high drive, prime tone | `ExternalNotificationModule.cpp` | `LOWMESH_BUZZER` | candidate |
| Notify/LED | Nag cutoff only armed on a new nag (upstream re-arms every packet, so it never expires) | `ExternalNotificationModule.cpp` | `LOWMESH_BUZZER` | **PR candidate** |
| Notify/LED | Status LED doesn't fight ext-notif on a shared pin | `StatusLEDModule.cpp` | `LOWMESH_BUZZER` | **PR candidate** |
| GNSS | LC76G driven as Airoha AG3352 (no probe): boot wakes it from backup and finds the NMEA baud; upstream Airoha setup incl. one `$PAIR513` save. Each cycle: wake = VCC on, 1 s settle, RESET low 100 ms (non-blocking, in `runOnce`); sleep on the first valid fix (no 20 s hold) or after 5 min without one; sleep = `$PAIR650,0`, ack up to 1.5 s, 100 ms, VCC off (V_BCKP keeps backup data). Same as the MeshCore build. RESET held deasserted while active (shared WB_IO2). Logs the first GGA/RMC after each wake (`LC76G: first NMEA after wake`): a current UTC time means backup mode kept the module's clock, `235943` (its reset value) means it was lost. GPS_DEBUG status and 5 Hz debug rate | `src/gps/GPS.cpp/.h`, variant `GPS_AIROHA_RESET_WAKE` + `GPS_SLEEP_INT -1` | `LOWMESH_GPS_LC76G`, `GPS_DEBUG` | partly |
| GNSS | No-fix backoff (same as MeshCore): 10 failed searches at the update interval, then 2x, 4x, 8x... up to 30 min; any fix resets it. Replaces upstream's "broadcast interval after a failure" | `src/gps/GPSUpdateScheduling.cpp` | `LOWMESH_GPS_LC76G` | no |
| Position | Own position goes to the phone once per new fix (fix timestamp or coordinates changed), sent as soon as the GPS publishes it, or on the first 5 s tick the phone queue is free (no 60 s cadence); while GPS mode is ENABLED a position from the phone only sets the time (a backgrounded iPhone resends a stale cached location every minute, which replaced the GPS fix); and mesh position broadcasts are no longer copied to the phone (at channel precision they showed as a second, coarse entry). Our own broadcast delivered back to us no longer overwrites the local position (it is the channel-precision copy, without fix timestamp/quality). LC76G: no publish on the wake-time edge while the last fix is still held, so the old fix is not resent with a new time | `src/modules/PositionModule.cpp/.h`, `src/gps/GPS.cpp` | `LOWMESH_POSITION_PHONE_ONCE`, `LOWMESH_GPS_LC76G` | candidate |
| Telemetry | Environment measurement on by default (SHT40 on PRO; switches itself off without a sensor). Readings go to the phone only (every minute, or on a TELEMETRY_APP request to the own node), never broadcast on the mesh; survives the 2.8 opt-in migration. Device telemetry broadcast stays off (upstream default) | `src/mesh/NodeDB.cpp`, `src/modules/Telemetry/EnvironmentTelemetry.cpp` | `LOWMESH_ENV_TELEMETRY_LOCAL` | no |
| Fix | `SafeFile` flush before close | `src/SafeFile.cpp` | none | **PR candidate** |
| Identity | PRO detection: SHT40 at 0x44 in the boot I2C scan = PRO. Standard units get GPS mode NOT_PRESENT (GPS never created, `PIN_GPS_EN` driven off); PRO units default to `LOWMESH_PRO_DEFAULT_GPS_MODE` (DISABLED; ENABLED in the gpsdebug env) | `src/lowmesh/LowMeshDevice.*`, 2 hooks in `src/main.cpp`, `variantDefaultConfig()` | `LOWMESH_POCKET` | no |
| Identity | `hw_model` = PRIVATE_HW (255), so official apps/updaters never offer stock RAK4631 firmware | `src/platform/nrf52/architecture.h` hook | `LOWMESH_HW_VENDOR` | no |
| Identity | Info packet on port 258, BLE DIS strings, BLE advertising manufacturer data (see below) | `src/lowmesh/LowMeshModule.*`, `src/modules/Modules.cpp`, `NRF52Bluetooth.cpp` | `LOWMESH_POCKET` | no |
| Identity | USB manufacturer "LowMesh", product "LowMesh Pocket-<device>" (VID:PID still 239A:8029) | `boards/lowmesh_pocket.json`, `board_build.usb_product` per env | own env | n/a |

## Device identity (for the LowMesh app)

| Where | What |
|---|---|
| App protocol handshake | `metadata.hw_model` = 255 (PRIVATE_HW), `my_info.pio_env` = `lowmesh-pocket-<device>` |
| App protocol, port 258 | Send a MeshPacket to your own node number, `decoded.portnum` = 258, `want_response` = true, payload `{0x01}` (or empty). The reply comes back on port 258. Same over BLE, USB serial and TCP. |
| BLE scan (advertising) | Manufacturer data (AD type 0xFF), 7 bytes: company id `0xFFFF` (LE) `FF FF`, `'L' 'M'`, format version, device type, flags |
| BLE Device Information Service | Manufacturer `LowMesh`, Model `Pocket-Ranger PRO` / `Pocket-Ranger`, Hardware Rev `LOWMESH_HW_REV`, Firmware Rev = Meshtastic version, Software Rev = LowMesh version |
| USB descriptor | Manufacturer `LowMesh`, Product `LowMesh Pocket-<device>` |

Info reply payload, format v1:

| Offset | Size | Field |
|---|---|---|
| 0 | 2 | `'L' 'M'` |
| 2 | 1 | format version (1) |
| 3 | 1 | device type: 1 Pocket-Scout, 2 Pocket-Ranger, 3 Pocket-Solar |
| 4 | 1 | flags: bit0 PRO, bit1 GNSS, bit2 SHT40 |
| 5 | 1 | reserved (0) |
| 6 | … | NUL-terminated strings: company, model, hardware rev, Meshtastic version, LowMesh version |

Example (Pocket-Ranger PRO): `4C 4D 01 02 07 00` `LowMesh\0` `Pocket-Ranger\0` `1.0\0` `2.8.2.d5f1619\0` `1.0.0.9e7fe03\0`.

Dropped in the 2.8.2 port:
- **SHT4x readSerial fallback.** 2.8.2 replaced `SHT4XSensor` with the generic `SHTXXSensor`, which doesn't call `readSerial()`. Verify on hardware that the SHT40 is detected.
- **Start melody block in `main.cpp`.** Upstream moved it after `lateInitVariant()`. The boot beep stays after router creation.

## To do

- Custom app commands (voice enable, …) on the LowMesh module.
- BaseCamp-PoE variant.
- A Bluetooth SIG company id to replace `0xFFFF`; own USB VID/PID (`boards/lowmesh_pocket.json` still uses `0x239A`).
