# openIFWD

Open-source flashing and diagnostic utility for the **Samsung GT-S5222 (Star 3 Duos)** — Infineon **PMB8815 / XMM2150** (`ARM1176JZF-S / ARMv6KZ`, `MIDR 0x410FB767`) + Samsung `KFM1G16Q2C` `128 MB` OneNAND.

Communicates under Linux via `libusb-1.0` (`-p usb`) or UART (`-p /dev/ttyUSB*` / `/dev/ttyACM*`).

> **USB Identity Note:** Mask Boot ROM (`0xE2200000`) enumerates as `0421:0106` (`SCU+0x70` bit 30 = `0`) or `058b:0041` (bit 30 = `1`); PSI/EBL/agent DWC2 (`0xE4800000`) uses `058b:0041`. Both stages share `058b:0041` when bit 30 is set.

---

## Architecture & Boot Flow

1. **Boot ROM Handshake:**
   - **USB (`-p usb`):** Waits for `058b:0041` and uploads vendor Stage-1 PSI (`--psi`, SHA-256 verified against trusted hashes unless `--skip-psi-sha256` is passed) to SYSRAM `0x00080000`.
   - **UART (`-p /dev/ttyUSB0 -b 115200`):** Sends `"AT"` bursts at 5 ms intervals during power-on handshake and reads the 12-byte telemetry frame (`0xF0 0x0A ... 0xFF`).
2. **Stage-2 Agent (`open_flasher`, OFLS v2):**
   Once PSI initializes clocks and `64 MB` SDRAM, `openIFWD` uploads the embedded `open_flasher` agent to `0x60000000` (entry `0x60000400`), replacing proprietary EBL. The agent initializes OneNAND (`0x40000000`) and emits a 16-byte `RESP`/`PONG` beacon on `EP 0x83` with `PROTOCOL_VERSION = 2`.
3. **Batched Wire Protocol (OFLS v2):**
   Bulk reads and writes transfer up to 64 pages (`128 KB` main or `135 KB` raw) per USB command using `0x60100000` SDRAM DMA chunks (`32768 B`), pre-write CRC32 verification on the agent, per-page ECC/read status reporting, and automatic fallback if connected to a `v1` agent. See [`docs/OPENIFWD_AND_HARDWARE_SPEC.md`](../docs/OPENIFWD_AND_HARDWARE_SPEC.md).

---

## OneNAND Partition Map (`128 MB`, 1024 Blocks x 128 KB)

| Blocks | Offset | Size | Partition / Contents |
|---|---|---|---|
| `0` | `0x00000000` | 128 KB | `BSR` (`psi_flash`) |
| `1` | `0x00020000` | 128 KB | Boot config / metadata |
| `2..9` | `0x00040000` | 1 MB | `EBL` / `SLB` (payload in blocks `2..4`) |
| `10..331` | `0x00140000` | 40.25 MB | `CODE` / `BSY` |
| `332..339` | `0x02980000` | 1 MB | `CSC` / `CDS` (`CJKT` container) |
| `340..977` | `0x02A80000` | 79.75 MB | `IFS` / `DFFS` (XSR2 + FAT16 filesystem) |
| `978..985` | `0x07A40000` | 1 MB | `DYN_EEP` (runtime RF/network NVRAM) |
| `986..997` | `0x07B40000` | 1.5 MB | `STATIC_EEP` (factory calibrations, Product Code, **IMEI** in Block 992 Page 0) |
| `998..1023` | `0x07CC0000` | 3.25 MB | XSR BBM pool, Block 995 boot flag, `XSRPART` (1022), factory tags (1023) |

> **NVRAM Guard:** Software protection on both host and agent rejects erase/write on blocks `978..1023` (`ERR_NVRAM_PROTECTED = 0xEE01`), except Block `995` for FUS boot-flag updates. Erasing `986..997` destroys factory calibrations and IMEI (`Block 992`). Bypass only via `--force-dangerous-erase`.

---

## Capabilities

- **Firmware Flashing (`flash`):** Unpacks Tag 12 payloads (stripping 28-byte subheaders), programs Block 0 (`--flash-psi`), multi-block SLB (`--slb`), `CODE`/`BSY` (`--bsy` / `--fls`), `CSC`/`CDS` (`--cds`), and experimental `IDF@` -> FAT16 -> XSR2 flashing (`--dffs --experimental-dffs`, optional `--format-ifs`). Auto-detects companion `.fls`/`.dffs` files unless `--no-auto` is passed.
- **Direct OneNAND Tools (`flasher-*`):** `flasher-boot`, `flasher-ping`, `flasher-id` (`MANUF_ID 0x00EC`, `DEV_ID 0x0030` / `0x0055`), `flasher-erase` (decodes `CTRL_STATUS`/`WP_STATUS`/`INT_STATUS` on failure), `flasher-write` (batch streaming or `--page X` single-page), `flasher-read` (`-x`/`--all`/`--spare`), `flasher-test-ecc`, `flasher-boot-flag` (`--get`/`--set`), `flasher-reset`.
- **Dumping (`dump-*` / `scan-*`):**
  - `dump-nand`: main-only (`ram_dumper`, 2048 B/page) or `--spare` (`open_flasher` OFLS v2 batched 2112 B/page + CRC32 + `.errlog`).
  - `dump-nvram`: backs up blocks `978..985` (`DYN_EEP`, main or `--spare`).
  - `dump-bootrom`: reads 32 KB mask Boot ROM at `0x00400000`.
  - `dump-otp`: read-only OneNAND OTP area (64 pages).
  - `dump-memory` / `scan-memory` / `scan-pages` / `ram-boot` / `cpuid`.
- **FLS Inspection:** `info <file.fls>`, `unpack <file.fls> [out_dir]`.
- **GTK+ 3 GUI (`openifwd-gui`):** File pickers, USB polling, progress bars, and Polkit (`pkexec`) privilege escalation.

---

## Build & Test

### Dependencies
- **Arch Linux:** `sudo pacman -S base-devel pkgconf libusb gtk3`
- **Debian / Ubuntu:** `sudo apt install build-essential pkg-config libusb-1.0-0-dev libgtk-3-dev`

### Compile & Run Unit Tests
```bash
make clean && make -j$(nproc)
make test
```

Produces `openifwd`, `openifwd-gui`, and `test_runner`.

---

## Usage Examples

```bash
# Scan serial/USB ports
./openifwd scan

# Full firmware flash over USB (auto-detects SLB/CDS/DFFS in directory)
sudo ./openifwd flash -p usb --psi S5222XXMJ1_psi.fls --fls S5222XXMJ1_BSY.fls

# Selected partitions only (with experimental DFFS -> IFS/XSR2)
sudo ./openifwd flash -p usb --psi S5222XXMJ1_psi.fls \
    --slb S5222XXMJ1_slb.fls --bsy S5222XXMJ1_BSY.fls \
    --cds S5222XXMJ1_CDS.fls --dffs S5222OXEMJ1_CSC.dffs \
    --experimental-dffs --no-auto

# Raw NAND dump (OFLS v2 batched 2112 B/page + CRC32 + errlog)
sudo ./openifwd dump-nand -p usb -b 0 -c 1024 --spare --psi S5222XXMJ1_psi.fls -o nand_full_raw.bin

# Safe NVRAM backup (DYN_EEP 978..985) and STATIC_EEP (986..997, contains IMEI)
sudo ./openifwd dump-nvram -p usb --spare -o nvram_raw.bin
sudo ./openifwd dump-nand -p usb -b 986 -c 12 --spare --psi S5222XXMJ1_psi.fls -o static_eep_raw.bin

# Boot ROM & OTP dumps
sudo ./openifwd dump-bootrom -p usb --psi S5222XXMJ1_psi.fls -o bootrom_32k.bin
sudo ./openifwd dump-otp -p usb -o s5222_otp.bin

# Direct page inspection / writing
sudo ./openifwd flasher-read -p usb -b 2 --page 0 --hex --spare
sudo ./openifwd flasher-write -p usb -b 10 -i partition_payload.bin --verify
```

---

## License

GPL-3.0-or-later. See [LICENSE](../LICENSE).
