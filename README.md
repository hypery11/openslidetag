# OpenSlideTag

**English** · [繁體中文](README.zh-Hant.md)

[![CI workflow](https://github.com/hypery11/openslidetag/actions/workflows/ci.yml/badge.svg)](https://github.com/hypery11/openslidetag/actions/workflows/ci.yml)
[![v0.2.0](https://img.shields.io/badge/release-v0.2.0-blue)](CHANGELOG.md)
[![Software license MIT](https://img.shields.io/badge/software-MIT-blue)](LICENSE)

**Send photos to your KODAK SlideTag (STK01) from a browser, without installing an app or creating an account.** Crop a photo in your browser, preview it in six colors at 240 × 240 pixels, then send it over Web Bluetooth to one of 12 slots. OpenSlideTag is an independent open-source editor.

**[Open photo editor](https://hypery11.github.io/openslidetag/?lang=en)** · [Try the simulator without a tag](https://hypery11.github.io/openslidetag/?lang=en&demo=1) · [Photo transfer guide and troubleshooting](https://hypery11.github.io/openslidetag/kodak-slidetag.html)

[![Open the editor to preview Mount Fuji in six colors on a simulated e-paper keychain](assets/social-preview.png)](https://hypery11.github.io/openslidetag/?lang=en)

[Quick start](#quick-start) · [Features](#features) · [Documentation](#documentation) · [Roadmap](ROADMAP.md) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Report a security issue](SECURITY.md)

Choose **Star** at the top of this repository to save OpenSlideTag for your next photo update.

**Project status**

We’ve [tested image transfers and slideshows](docs/11-test-plan.md) on an STK01. We’re still prototyping our own 1.54-inch e-paper keychain. Its [firmware modules](firmware/README.md) run in host tests, but there’s no complete firmware image to flash yet. OpenSlideTag is not certified for Apple Find My or Google Find Hub.

## Quick start

### Preview and send photos in a browser

1. [Open the studio](https://hypery11.github.io/openslidetag/?lang=en) and select **Choose images** or drop in a photo. The preview updates automatically. Adjust the crop or try **Dithering**.
2. To send a photo to a real tag, use a browser with Web Bluetooth, such as Chrome on Android, macOS or Windows. Disconnect other apps from the tag and press its back button once to wake it.
3. Select **Connect device** → **Choose Bluetooth device**, then pick your SlideTag. **Choose a slot you can safely overwrite** (0–11). A slot without a thumbnail may still contain a photo.
4. Select **Send to device** and confirm. Keep the tab open. After the transfer, allow about 30 seconds for the e-paper display to refresh.

Don’t have a tag, or using Safari on an iPhone? [Try a simulated transfer](https://hypery11.github.io/openslidetag/?lang=en&demo=1) or save a six-color PNG. The simulator never requests Bluetooth access.

<details>
<summary>Watch the demo or run the editor locally</summary>

![Web console demo](assets/demo.gif)

For local development, run this command from the repository root with Node.js and npm installed. No additional packages are required.

```sh
npm --prefix web start
```

Open [http://localhost:8787](http://localhost:8787). Web Bluetooth requires `localhost` or HTTPS. See the [web console notes](web/README.md) for details. Press `Ctrl+C` in the terminal to stop the server.

</details>

### Convert images offline with Python

Run these commands from the repository root with Python 3.12 on macOS or Linux. Try the included [four-color test image](assets/test_quadrants_preview.png) first, then point `--input` at your own photo.

```sh
python3 -m venv .venv
source .venv/bin/activate
python -m pip install -r tools/requirements.txt
python tools/eink_convert.py --input assets/test_quadrants_preview.png \
  --output frame.bin --preview preview.png
```

Open `preview.png` to check the 240 × 240 result. The raw frame in `frame.bin` uses 4 bits per pixel and is 28,800 bytes long. For text or QR codes, add `--no-dither` to turn off dithering.

<details>
<summary>Run the protocol self-check and troubleshoot BLE connections</summary>

The protocol self-check uses only the Python standard library. Look for `xte_protocol self-check OK` in the output.

```sh
python3 tools/xte_protocol.py
```

To inspect your tag, complete the Python setup above and wake the device. Run the scan first. In the second command, replace `YOUR_DEVICE_ADDRESS` with your tag’s address from the scan results. On macOS, use the CoreBluetooth UUID. On Linux, use the MAC address.

```sh
python tools/ble_scan.py --timeout 15
python tools/ble_dump.py --address YOUR_DEVICE_ADDRESS
```

Scan results can include information about other devices nearby. Read the [data sharing guidelines](CONTRIBUTING.md#what-you-can-share) before posting any output.

</details>

## Features

| Task | Tool | Tag required? |
| --- | --- | --- |
| Preview photos, text cards, color swatches, and test patterns | [Web console](web/README.md) | No |
| Generate a six-color PNG preview and a raw frame | [eink_convert.py](tools/eink_convert.py) | No |
| Check XTE command frames, data pages, and the XTEK image format | [xte_protocol.py](tools/xte_protocol.py) | No |
| Send an image over BLE to one of 12 slots | [Web console](web/README.md) or [send_photo.py](tools/send_photo.py) | Yes |
| Display or delete an image, configure a slideshow, sync the clock, ring the tag, or keep it awake | [Web console](web/README.md) | Yes |
| Scan for BLE advertisements and inspect GATT services | [ble_scan.py](tools/ble_scan.py) and [ble_dump.py](tools/ble_dump.py) | Yes |

## Documentation

Start with the [studio guide](web/README.md), [sample images](assets/templates/README.md), [firmware tests](firmware/README.md) or [hardware plan](hardware/README.md). The detailed engineering notes below are in Traditional Chinese.

| Topic | Chapters |
| --- | --- |
| Product and hardware | [01 Product overview](docs/01-product-overview.md) · [02 FCC filings](docs/02-fcc-analysis.md) · [03 Hardware analysis and teardown](docs/03-hardware-reverse.md) |
| Image transfer and display | [04 BLE protocol and device tests](docs/04-ble-protocol-reverse.md) · [05 E Ink Spectra 6 display](docs/05-eink-spectra6.md) |
| Item tracking and app analysis | [06 Find My and Find Hub](docs/06-findmy-findhub.md) · [07 App analysis](docs/07-app-reverse.md) |
| Prototyping and testing | [08 V1 specifications](docs/08-openslidetag-v1-spec.md) · [09 Bill of materials and prototyping](docs/09-bom-manufacturing.md) · [10 Legal and intellectual property considerations](docs/10-legal-ip.md) · [11 Test plan and results](docs/11-test-plan.md) |
| Firmware research | [12 OTA firmware analysis](docs/12-firmware-analysis.md) · [13 Firmware internals](docs/13-firmware-deep-reverse.md) · [14 Features inferred from firmware](docs/14-firmware-treasures.md) |
| Architecture and emulation | [15 FMNA architecture](docs/15-fmna-architecture.md) · [16 Unicorn emulation progress](docs/16-emulation.md) |

## Help with device testing

We’re looking for clear photos of PCB markings, display labels, and the battery compartment, plus measurements of current draw in standby and during a display refresh. You can also help by documenting how BLE behavior changes before, during, and after pairing, or by sharing public links to internal photos from the FCC filing (FCC ID `2BXNB-STK01`).

Read the [contributing guide](CONTRIBUTING.md), then use the [hardware test report form](https://github.com/hypery11/openslidetag/issues/new?template=hardware_report.yml) to share results with identifying details removed. Report security or privacy issues privately as described in the [security policy](SECURITY.md).

## Clean-room development and certification

OpenSlideTag is independent of RETO Production, the maker of the KODAK SlideTag. We study how the tag works so we can develop compatible tools and firmware and publish hardware designs you can prototype yourself. Use these tools only on devices you own or have permission to test.

Our clean-room approach is to write our own implementation from [protocol notes](docs/04-ble-protocol-reverse.md) and device observations. We haven’t had that process independently audited. We do not distribute the manufacturer’s firmware, decompiled app code, or trademarked artwork. [Chapter 06](docs/06-findmy-findhub.md) explains the certification requirements for Apple Find My and Google Find Hub and describes alternatives to both networks.

## Licensing

- Software and tools are available under the [MIT License](LICENSE).
- Where applicable, hardware designs are also available under [CERN-OHL-S v2](LICENSE).
- Documentation is licensed under CC BY-SA 4.0. These licenses do not cover third-party trademarks.
