# OpenSlideTag
[繁體中文](README.md)

[![CI workflow](https://img.shields.io/badge/CI-workflow-lightgrey)](.github/workflows/ci.yml)
[![Unreleased](https://img.shields.io/badge/release-unreleased-lightgrey)](CHANGELOG.md)
[![Software license MIT](https://img.shields.io/badge/software-MIT-blue)](LICENSE)

<!-- Once the repository is on GitHub, replace OWNER/REPO with its path and use this live badge in place of the CI placeholder above.
[![CI](https://github.com/OWNER/REPO/actions/workflows/ci.yml/badge.svg)](https://github.com/OWNER/REPO/actions/workflows/ci.yml)
-->

![OpenSlideTag project preview](assets/social-preview.png)

![Web console demo](assets/demo.gif)

OpenSlideTag is a collection of open-source tools and hardware designs for e-paper keychains. Use the web console to preview a photo in **six colors at 240 × 240 pixels** and send it to your KODAK SlideTag (STK01) over Bluetooth Low Energy (BLE). You can also convert images offline with Python.

[Quick start](#quick-start) · [Features](#features) · [Documentation](#documentation) · [Contributing](CONTRIBUTING.md) · [Changelog](CHANGELOG.md) · [Report a security issue](SECURITY.md)

**Project status**

We’ve [tested image transfers and slideshows](docs/11-test-plan.md) on a KODAK SlideTag (STK01). We’re still prototyping our own 1.54-inch e-paper keychain. Its [firmware](firmware/README.md) defines interfaces for the display, image gallery, and BLE, but there’s no complete firmware image to flash yet. OpenSlideTag is not certified for Apple Find My or Google Find Hub.

## Quick start

Run the commands from the repository root. The web console and Python tools work independently.

### Preview and send photos in a browser

With Node.js and npm installed, start the web console. No additional npm packages are required.

```sh
npm --prefix web start
```

1. Open [http://localhost:8787](http://localhost:8787) in desktop Chrome or Edge. If the console opens in Chinese, click **EN**. Click **Six colors** to preview a test pattern. You can do this without Bluetooth or a tag.
2. Choose a photo under **圖片檔案** (image file) and click **Convert to 6-color preview**. You can also drag a photo onto the preview area to convert it automatically.
3. To send the image, disconnect any other apps from the tag. Press the button on the back of the tag once to wake it, then click **Connect to SlideTag** and select your device.
4. Under **槽位** (slot), **select a slot you can safely overwrite**. Check **模式** (display mode), then click **Upload to device**. Wait for the e-paper display to refresh and check the image on the tag.

Use `localhost` or HTTPS for Web Bluetooth. If the tag won’t connect, check that your browser supports Web Bluetooth and has permission to use it. See the [web console guide](web/README.md) for details. When you’re done, press `Ctrl+C` in the terminal to stop the server.

### Convert images offline with Python

This example uses Python 3.12 on macOS or Linux. Try the included [four-color test image](assets/test_quadrants_preview.png) first, then point `--input` at your own photo.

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

Scan results can include information about other devices nearby. Read the [data sharing guidelines](CONTRIBUTING.md#可公開的資料) before posting any output.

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

The following chapters are in Traditional Chinese.

| Topic | Chapters |
| --- | --- |
| Product and hardware | [01 Product overview](docs/01-product-overview.md) · [02 FCC filings](docs/02-fcc-analysis.md) · [03 Hardware analysis and teardown](docs/03-hardware-reverse.md) |
| Image transfer and display | [04 BLE protocol and device tests](docs/04-ble-protocol-reverse.md) · [05 E Ink Spectra 6 display](docs/05-eink-spectra6.md) |
| Item tracking and app analysis | [06 Find My and Find Hub](docs/06-findmy-findhub.md) · [07 App analysis](docs/07-app-reverse.md) |
| Prototyping and testing | [08 V1 specifications](docs/08-openslidetag-v1-spec.md) · [09 Bill of materials and prototyping](docs/09-bom-manufacturing.md) · [10 Legal and intellectual property considerations](docs/10-legal-ip.md) · [11 Test plan and results](docs/11-test-plan.md) |
| Firmware research | [12 OTA firmware analysis](docs/12-firmware-analysis.md) · [13 Firmware internals](docs/13-firmware-deep-reverse.md) · [14 Features inferred from firmware](docs/14-firmware-treasures.md) |
| Architecture and emulation | [15 FMNA architecture](docs/15-fmna-architecture.md) · [16 Unicorn emulation progress](docs/16-emulation.md) |

Before building a prototype, review the [wiring plan](hardware/README.md) and [firmware interfaces](firmware/README.md).

## Help with device testing

We’re looking for clear photos of PCB markings, display labels, and the battery compartment, plus measurements of current draw in standby and during a display refresh. You can also help by documenting how BLE behavior changes before, during, and after pairing, or by sharing public links to internal photos from the FCC filing (FCC ID `2BXNB-STK01`).

Read the [contributing guide](CONTRIBUTING.md), then use the **實機驗證** (hardware test report) issue form to share results with identifying details removed. Report security or privacy issues privately as described in the [security policy](SECURITY.md).

## Clean-room development and certification

OpenSlideTag is independent of RETO Production, the maker of the KODAK SlideTag. We study how the tag works so we can develop compatible tools and firmware and publish hardware designs you can prototype yourself. Use these tools only on devices you own or have permission to test.

We use a clean-room process for our own designs. We do not distribute the manufacturer’s firmware, decompiled app code, or trademarked artwork. [Chapter 06](docs/06-findmy-findhub.md) explains the certification requirements for Apple Find My and Google Find Hub and describes alternatives to both networks.

## Licensing

- Software and tools are available under the [MIT License](LICENSE).
- Where applicable, hardware designs are also available under [CERN-OHL-S v2](LICENSE).
- Documentation is licensed under CC BY-SA 4.0. These licenses do not cover third-party trademarks.
