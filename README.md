# FlooCatchLinux

Linux receiver app for the FlooGoo FMA120 Auracast receiver.

This project is a separate Linux-native implementation next to `FlooCatchMac`. It reuses the receiver protocol and state-machine behavior, but uses Linux-native desktop/runtime choices:

- C++
- Qt 6 Widgets
- QSerialPort for CDC serial transport
- dedicated Linux audio backend abstraction

## Status

Current implementation includes:

- Auracast parser ported from the macOS app
- serial session logic for scanning, sync selection, and PIN handling
- Qt desktop UI
- PipeWire-based Linux audio loop integration
- installable desktop launcher and icon metadata for `.deb` / `.rpm`

## Build

### Ubuntu 24.04 / Linux Mint 22.x

Install the build dependencies:

```bash
sudo apt update
sudo apt install build-essential cmake qt6-base-dev qt6-serialport-dev
```

Build:

```bash
cmake -S . -B build
cmake --build build
```

Run:

```bash
./build/FlooCatchLinux
```

### Ubuntu 22.04 / Linux Mint 21.x

Linux Mint 21.x is based on Ubuntu 22.04. Its stock Qt 6.2 packages are older than the project's Qt 6.4 requirement. For a source build, install Qt 6.4 or newer separately, including Qt Serial Port, and point CMake at its installation prefix:

```bash
sudo apt update
sudo apt install build-essential cmake
```

Then build and run:

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/qt6
cmake --build build
./build/FlooCatchLinux
```

If you want to test a specific UI language without changing the whole desktop session:

```bash
LANG=ja_JP.UTF-8 ./build/FlooCatchLinux
LANG=zh_CN.UTF-8 ./build/FlooCatchLinux
LANG=fr_FR.UTF-8 ./build/FlooCatchLinux
```

### Runtime Notes

- `pw-loopback`, `pw-cli`, and `wpctl` should be available on the target Linux system for audio loopback and device routing.
- The FMA120 should have `FMA120`, `FlooGoo`, or `Flairmesh` in its port name, description, manufacturer, or USB serial number.
- On Ubuntu and Mint, users may need the correct USB/serial device permissions depending on their system configuration.

## Install a release

Download the x86-64 packages from [GitHub Releases](https://github.com/Flairmesh/FlooCatchLinux/releases). On Ubuntu 24.04 or Linux Mint 22.x, install the `.deb` with APT to resolve dependencies:

```bash
sudo apt install ./floocatchlinux_1.1.0_amd64.deb
```

Launch **FlooCatch** from the applications menu. The `.deb` requires the Ubuntu 24.04 package baseline and is incompatible with Mint 20.x. The RPM uses Fedora-style dependency names.
