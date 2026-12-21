<!-- Licensed under Sovereign Individual License v1.0 — see LICENSE file -->
# OpenDash BLE OTA — Wireless Firmware Flashing

> **Last updated:** 2026-12-07 — protocol table corrected to match
> [`common/include/opendash_bt_ota.h`](common/include/opendash_bt_ota.h) (CTRL
> BEGIN/END/ABORT/VERSION/RESUME, the STATUS state enum, and the 0xFF04 OFFSET
> resume char); added the center **self-OTA** workflow (`ota self`), the
> resume / mid-OTA-disconnect recipe, the real `ble_ota.py` CLI surface, and the
> center task-WDT + USB-CH340 troubleshooting notes.

Flash any OpenDash node from this laptop over Bluetooth Low Energy — no USB
cable, no opening the dash.

The companion tool is [`ble_ota.py`](ble_ota.py). It uses
[`bleak`](https://bleak.readthedocs.io/) on top of the laptop's built-in
Bluetooth adapter (BlueZ on Linux).

---

## 1. One-time host setup

Linux (Fedora/Ubuntu/Arch — anything with BlueZ + DBus):

```bash
# Verify BlueZ is up
systemctl is-active bluetooth            # should print: active

# Install bleak into the system Python (or a venv)
python3 -m pip install --break-system-packages bleak
# or, in a venv:
#   python3 -m venv .venv && . .venv/bin/activate && pip install bleak
```

No pairing is required — OpenDash OTA uses an unauthenticated GATT service
(see the protocol details below). You also don't need to be `root`; the
`bluetooth` group is enough on most distros. If you hit "permission denied"
on `hci0`, add yourself:

```bash
sudo usermod -aG bluetooth $USER && newgrp bluetooth
```

---

## 2. Put a node into BLE OTA mode

A node will not advertise the OTA service until you ask it to. There are three
ways:

| Method | When to use |
| --- | --- |
| **Center dash → Config → OTA Flash → pick node** | Normal in-vehicle workflow. The center sends `MSG_ENTER_BT_OTA` over ESP-NOW; the slave reboots into OTA mode. |
| **Hold `BOOT` (GPIO0) during power-on** (boards that support it) | Useful if ESP-NOW is broken on the target node. |
| **Direct UART command** | `idf.py -p /dev/ttyACM<n> monitor` and send `ota <node>` (a slave) or **`ota self`** (the center — it has no external trigger and enters BLE OTA locally). |

> **OTAs the center itself?** The center is the ESP-NOW master, so nothing sends
> it `ENTER_BT_OTA`. Use the serial command **`ota self`** (or `ota center`). It
> runs `ui_manager_suspend()` → `display_pause_for_ota()` (deletes the RGB panel
> to free 2.4 GHz radio bandwidth) → `opendash_bt_ota_enter()`, and reboots when
> the transfer completes. The center then advertises as `OpenDash-CENTER-OTA`.

Once in OTA mode the node:

1. Lights its BLE-OTA banner / LED if it has one.
2. Advertises as `OpenDash-<NODE_NAME>-OTA`, e.g. `OpenDash-RELAY_8CH_B-OTA`.
3. The center dash shows a flashing **BLE OTA** badge for that node (driven
   by the `STATUS_REPORT.flags.BLE_OTA` bit — see
   [common/include/opendash_protocol.h](common/include/opendash_protocol.h)).

---

## 3. Discover devices

```bash
python3 ble_ota.py --list
```

Sample output:

```
Scanning for 'OpenDash*' advertisers (10s)...

  NAME                              ADDRESS            RSSI
  --------------------------------  -----------------  -----
  OpenDash-RELAY_8CH_B-OTA          AA:BB:CC:11:22:33  -54 dBm
  OpenDash-MOS_4CH_A-OTA            AA:BB:CC:11:22:44  -71 dBm
```

If nothing shows up:

- The node isn't actually in OTA mode (still running normal firmware → BLE
  service is not advertised).
- Bluetooth adapter is rfkill'd: `rfkill list` then `rfkill unblock bluetooth`.
- BlueZ scanning is paused: `bluetoothctl power on; bluetoothctl scan on`
  in another terminal for a few seconds, then retry.

---

## 4. Flash

By name prefix (most common — the script picks the first match):

```bash
python3 ble_ota.py --device "OpenDash-RELAY_8CH_B-OTA" \
    relay-8ch-b/build/opendash_relay_8ch_b.bin
```

Or by MAC address (skips the scan, fastest):

```bash
python3 ble_ota.py --address AA:BB:CC:11:22:33 \
    relay-8ch-b/build/opendash_relay_8ch_b.bin
```

The full flow you'll see:

```
Firmware: relay-8ch-b/build/opendash_relay_8ch_b.bin  (945,312 bytes)
Connecting to AA:BB:CC:11:22:33...
Connected. Subscribing to status notifications...
Sending START command...
Sending 945,312 bytes in 1847 chunks of 512B...
  [████████████████████]  100%  945,312/945,312 B
Sending END command...
Waiting for verification and reboot...
  [STATUS] VERIFYING  100%  err=0
  [STATUS] DONE       100%  err=0

OTA transfer complete — device should be rebooting with new firmware.
```

**Transfer time (measured):** throughput is ~3.5–9 KB/s depending on link
quality and whether the BlueZ `AcquireWrite` fast path is active. A ~2.4 MB
pod image takes roughly **4–12 min**; the **center is larger (~3.5 MB)** and
takes on the order of **6–10 min**. BLE is the bottleneck, not flash — budget
time accordingly. The node allows up to **30 min** once a client connects
(`1800000` ms in `opendash_bt_ota.c`); make sure your *client-side* cap clears
that, or you'll kill a transfer that's still making progress (see §4.1).

### Useful options (full `ble_ota.py` CLI)

| Flag | Effect |
| --- | --- |
| `--node {left,right}` | Convenience: sets the default `--device` prefix to `OpenDash-<NODE>-OTA`. |
| `--device PREFIX, -d` | Name prefix to scan for (default `OpenDash`). E.g. `-d "OpenDash-CENTER"`. |
| `--address MAC, -a` | Skip scan; connect directly to a known MAC. |
| `--scan-timeout SEC` | How long to scan for the device (default 20 s). |
| `--connect-retries N` | Reconnect + re-discover retries before failing (default 4; use 6 for flaky links). |
| `--done-timeout SEC` | Seconds to wait for COMPLETE/ERROR after END (default 45 s). |
| `--chunk-size N` | Bytes per data write (default **384**, clamped 64–512; 512 is the MTU limit). |
| `--chunk-delay-ms` | Delay between data chunks (default 1.2 ms). |
| `--pause-every` / `--pause-ms` | Longer pause every N chunks (defaults 24 / 10 ms) to drain the host queue. |
| `--flush-delay-ms` | Delay before END so the peripheral drains queued writes (default 1600 ms). |
| `--no-response` | Write-without-response + server-paced flow control via 0xFF04 (faster, less reliable). |
| `--allow-timeout-success` | Pass if COMPLETE is missed but the OTA advertiser disappears after VERIFY. |
| `--no-notify` | Poll STATUS instead of subscribing to notifications. |
| `--list, -l` | Scan only, print all `OpenDash-*-OTA` advertisers, exit. |

### 4.1 Center (large ~3.5 MB image) — proven recipe

The center image is larger than the pods, so give it room. Two-part flow — open
the serial port once to trigger, then push over BLE:

```bash
# 1. Trigger OTA on the center, then CLOSE the monitor (the port must be free)
idf.py -p /dev/ttyACM0 monitor
#    > ota self
#    (center now advertises as OpenDash-CENTER-OTA; exit the monitor)

# 2. Push the image — 512-byte chunks, a few connect retries
python3 ble_ota.py --device "OpenDash-CENTER" \
    --chunk-size 512 --connect-retries 6 \
    center/build/opendash_center.bin
```

A 384-byte / 400 s client cap is too tight for a ~3.5 MB center image — it
timed out at ~7 min in-flight. Use 512-byte chunks and a generous cap. If the
link drops, **re-run the same command**: the client reads the **0xFF04 OFFSET**
characteristic and resumes at the last verified byte instead of re-erasing.

---

## 5. Per-node firmware paths

After a successful `idf.py -C <node> build`, the image is at
`<node>/build/opendash_<node>.bin`. Common ones:

| Node | Binary path |
| --- | --- |
| center | `center/build/opendash_center.bin` |
| left | `left/build/opendash_leftright.bin` |
| right | `right/build/opendash_leftright.bin` |
| gps | `gps/build/opendash_gps.bin` |
| pod1 | `pod1/build/opendash_pod1.bin` |
| pod2 | `pod2/build/opendash_pod2.bin` |
| relay-4ch-hd | `relay-4ch-hd/build/opendash_relay_4ch_hd.bin` |
| relay-8ch-a | `relay-8ch-a/build/opendash_relay_8ch_a.bin` |
| relay-8ch-b | `relay-8ch-b/build/opendash_relay_8ch_b.bin` |
| mos-4ch-a | `mos-4ch-a/build/opendash_mos_4ch_a.bin` |
| mos-4ch-b | `mos-4ch-b/build/opendash_mos_4ch_b.bin` |

> ⚠️ Flash the **application** image only (`opendash_*.bin`), not
> `bootloader.bin` or the merged `*-full.bin`. BLE OTA writes to the next OTA
> slot only.

---

## 6. Protocol reference

Authoritative definitions: [`common/include/opendash_bt_ota.h`](common/include/opendash_bt_ota.h).

GATT service exposed by every node in OTA mode:

| Item | UUID | Properties | Notes |
| --- | --- | --- | --- |
| Service | `0x00FF` (full: `000000ff-0000-1000-8000-00805f9b34fb`) | — | Primary |
| `CTRL` | `0xFF01` | write w/ response | 1-byte command (table below); `RESUME` carries a 4-byte LE offset |
| `DATA` | `0xFF02` | write **without** response | ≤512-byte chunks of raw firmware |
| `STATUS` | `0xFF03` | notify | 3-byte payload: `[state, progress%, err]` |
| `OFFSET` | `0xFF04` | read | 4-byte LE `bytes_received` — lets a reconnecting client resume |

`CTRL` commands:

| Value | Meaning |
| --- | --- |
| `0x01` | **BEGIN** — erase the OTA partition, prepare for data |
| `0x02` | **END** — finalize, validate, set the boot partition |
| `0x03` | **ABORT** — discard the partial image |
| `0x04` | **VERSION** — request the current firmware version |
| `0x05` | **RESUME** — continue an in-flight session; payload `[0x05][offset_LE:4]` |

`STATUS` state codes (`opendash_ota_state_t`):

| Value | Meaning |
| --- | --- |
| `0x00` | IDLE |
| `0x01` | READY (advertising, waiting for a connection) |
| `0x02` | CONNECTED |
| `0x03` | RECEIVING firmware data |
| `0x04` | VERIFYING the image |
| `0x05` | **COMPLETE** (device reboots shortly) |
| `0xFF` | **ERROR** (see `err` byte) |

The client treats `COMPLETE (0x05)` and `ERROR (0xFF)` as terminal — it stops
waiting as soon as either arrives. `RECEIVING → VERIFYING → COMPLETE` is the
happy path it waits for (it will not declare success on a bare connect).

---

## 7. Troubleshooting

| Symptom | Likely cause / fix |
| --- | --- |
| `(none found …)` on `--list` | Node isn't in OTA mode yet. Center: serial `ota self`; slaves: Center → Config → OTA Flash. |
| Connect succeeds, then drops after BEGIN | MTU too small / interference. Move closer; rerun. |
| Stalls partway through chunks | Other Bluetooth traffic on the same host — disable other BLE clients (e.g. `bluetoothctl`'s `agent on`). |
| **Center reboots mid-transfer (`task_wdt: ui_task`)** | Fixed — the center now drops its task-WDT subscription on suspend (`ui_manager_suspend()`) and deinits the WDT in `opendash_bt_ota_enter()`. Rebuild if you still see it on old firmware. |
| **"Center down" over USB-serial (EPROTO / Errno 71)** | The CH340 *serial link* degraded, not the firmware — the board is up the whole time. Re-enumerate the port (power-cycle, or `sudo` USB unbind/rebind on `1-4.2.1`) and retry. |
| **3.5 MB center image times out client-side** | 384-byte chunks + a short cap is too tight. Use `--chunk-size 512` and a generous cap; re-running the client resumes from the 0xFF04 offset. |
| `STATUS ERROR 0xFF  err=1` (image header bad) | Wrong binary — flashed `bootloader.bin` or the wrong node's image. |
| `STATUS ERROR 0xFF  err=2` (write fail) | Flash partition issue. Reflash over USB to recover. |
| Adapter not present | `rfkill unblock bluetooth`, or USB-detach/attach the BT dongle. |

---

## 8. Related docs

- [common/include/opendash_bt_ota.h](common/include/opendash_bt_ota.h) — the **authoritative** GATT layout, CTRL commands, STATUS states, and the 0xFF04 resume char.
- [common/src/opendash_bt_ota.c](common/src/opendash_bt_ota.c) — the server: resume-on-disconnect, MTU 517 + 2M PHY, adv watchdog, 5-min adv / 30-min completion windows, `esp_restart()`.
- [BLE OTA on round pods (LEFT/RIGHT)](CHANGELOG.md) — the v0.4.0-beta bandwidth-starvation recipe (panel delete + core pinning + 2M PHY).
- [BLUETOOTH_PAIRING.md](BLUETOOTH_PAIRING.md) — companion-app pairing (not OTA).
- [common/include/opendash_protocol.h](common/include/opendash_protocol.h) — `STATUS_REPORT.flags.BLE_OTA` bit definition.
- [center/main/ui_manager.c](center/main/ui_manager.c) — dash-side BLE OTA banner + OTA Flash menu.
- [center/partitions.csv](center/partitions.csv) — center A/B layout (4 MB `factory` / `ota_0` / `ota_1`); the ~3.5 MB app fits one slot.
