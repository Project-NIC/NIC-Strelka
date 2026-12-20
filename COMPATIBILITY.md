<div align="center">

# Compatibility

**What runs on which system, from which version, and why not elsewhere.**

↑ [NIC-Strelka](README.md)

</div>

---

Every line rests on its maker's own page, the sources numbered at the end; where only a third
party's page was found, it says so. **Nothing here has run on a board or a phone yet:** there is
no board, and the application has been analysed and tested as widgets on Linux, built for no
device. The rest is by the documents alone, each to be tried with the first boards. A dash: not
made for it.

## What the user meets

| what | Windows | macOS | Linux | Android | iPhone, iPad | what it needs |
|---|---|---|---|---|---|---|
| **Pušinka, the application** (Flutter) | 10, 11 | 12 on; an Intel Mac to 26 | Debian 10 to 13, Ubuntu 20.04 to 24.04 LTS | API level 24 on (Android 7.0) | iOS 15 on | Flutter 3.47 or later; the floors are Flutter 3.50's [1]; the platform folders made by `flutter create`, the network declared in them: Android's `INTERNET` in the main manifest, macOS's sandbox let out to the network both ways [19]; built for API level 36, Flutter 3.50's target [20], a target of 37 asks Android 17's local-network permission first [19]; the cable's two plugins ask no more [21, 22], those still to choose may |
| **Povodok on the USB lead**, a network adapter (CDC-NCM), at 192.168.7.1 | Windows 11 (`UsbNcm.sys`); Microsoft lists it for 11, not 10 [2] | a driver of its own, by makers of such adapters [3]; no Apple page found | the kernel's `cdc_ncm` [4] | 13 on, the interface named `eth`; 15 on, `usb` too [5]; a phone whose port works as a host [6] | iPhone 15 and later, as a USB-to-Ethernet adapter [7]; the NCM class by an Apple engineer's forum answer alone [8] | a MAC address with the locally-administered bit clear, so that Linux names it `eth` [4]; on Android the sockets bound to the wired network [9]; on an iPhone the wired interface asked for and the local network declared, iOS 14 on [10] |
| **Povodok on Wi-Fi**, a client at 5 GHz | as Pušinka | as Pušinka | as Pušinka | as Pušinka | as Pušinka | an access point at 5 GHz: a phone's hotspot, a laptop, a building's network; four Povodoks on one phone's hotspot to be tried |
| **the Povodoks found by name**, mDNS and DNS-SD, `_strelka._tcp` | as Pušinka | as Pušinka | as Pušinka | as Pušinka | as Pušinka, the local network declared [10] | a plugin for the search, still to choose; Povodok's address on the lead needs none |
| **Povodok's Wi-Fi given over Bluetooth LE** | as Pušinka | as Pušinka | as Pušinka | as Pušinka | as Pušinka | a plugin for Bluetooth LE with pairing, still to choose |
| **a Belka on its cable**, a USB disk in FAT or exFAT | Windows 10, 11 (`Usbstor.sys`) [2]; exFAT and FAT32 among its file systems [11] | MS-DOS (FAT) and ExFAT [12] | the kernel's `usb-storage`, `vfat` and `exfat` | 6.0 on, a USB disk as portable storage [13]; the common kernel builds `vfat` and `exfat` [5]; a phone whose port works as a host [6] | iPhone 15 and later [7]; exFAT, FAT32 and FAT among its formats [14] | `STRELKA.SET` put on the disk by hand; by the application once a plugin opens the disk |
| **a Belka's or a Kryska's firmware through the application**, SMP over TCP, Povodok passing it on by radio | as Pušinka | as Pušinka | as Pušinka | as Pušinka | as Pušinka | images signed by the maker's key, none yet |
| **Povodok's own firmware through Pušinka, on its USB cable**: Povodok asked into MCUboot's serial recovery (USB CDC-ACM), the image sent on that serial port | Windows 10, 11 (`Usbser.sys`, loaded by itself) [2]; the port by `flutter_libserialport` [21] | as Pušinka; the port by `flutter_libserialport` [21]; the sandbox let out to serial devices, `com.apple.security.device.serial`, in Apple's archived reference alone [23] | the kernel's `cdc-acm`; the port by `flutter_libserialport` [21]; the user in the port's group, `dialout` by systemd's rules [24] | as Pušinka, a phone whose port works as a host [6]; the port by `usb_serial`, its own CDC-ACM driver, the user asked once to let the application use the device [22] | **no:** neither plugin is made for iOS [21, 22] | the cable in; Povodok not recording, else it refuses; the port told by its name, *Povodok recovery*; tried against a simulated recovery, on no Povodok or phone yet |
| **a unit's firmware when its own does not start**, a Belka's, a Zvjozdočka's, an Ugoljok's or a Kryska's, on its cable: restarted by magnet A, its recovery held by Pušinka's first frame within its 3 s | Windows 10, 11 (`Usbser.sys`) [2]; the port by `flutter_libserialport` [21] | as Pušinka; the port by `flutter_libserialport` [21], the sandbox as above [23] | the kernel's `cdc-acm`; the port by `flutter_libserialport` [21], the port's group as above [24] | as Pušinka, a phone whose port works as a host [6]; the port by `usb_serial` [22], given without asking by the application's filter for the device, allowed once [25] — asked for each time, the 3 s would pass | **no:** neither plugin is made for iOS [21, 22] | Pušinka, or an SMP client on a computer: AuTerm, mcumgr-client, smpmgr or mcumgr-toolkit [15]; tried against a simulated recovery, on no unit or phone yet |
| **the first firmware, through the SWD pads** | Windows 11 x64; Windows 10 at Nordic's lowest tier [16] | macOS 15; 13, 14 and 26 at the lowest tier [16] | Ubuntu 24.04 x64; 22.04 at the middle tier [16] | — | — | an SWD probe and Nordic's nRF Util |

## Why not elsewhere

- **Pušinka in a browser:** the application speaks TCP and UDP to Povodok, and a web page has no
  sockets of its own; Flutter's web build is not used.
- **Android before 7.0, iOS before 15, macOS before 12, Windows before 10:** Flutter 3.50 supports
  none of them [1].
- **The lead on Windows 10:** Microsoft lists its CDC-NCM driver for Windows 11 alone [2]; Windows
  10 takes Povodok on Wi-Fi.
- **The lead on Android before 13:** not checked; Android takes a wired network by the interface's
  name, and the names it takes are documented from 13 on [5].
- **The lead and the disk on an iPhone before 15:** those have Lightning, not USB-C, and Apple's
  page names the USB devices for the iPhone 15 and later [7]; an adapter for Lightning is not
  checked. Wi-Fi serves them.
- **Povodok's firmware, and a unit's that does not start, on an iPhone or an iPad:** both go over
  the cable alone, on MCUboot's serial port; neither plugin that gives Pušinka the port is made for
  iOS [21, 22], the phones' SMP application speaks Bluetooth alone [15], and no other way was
  found. An Android phone or a computer serves them. The Belkas' and the Kryskas' firmware goes
  through Pušinka over the network, from an iPhone too.

## Building and testing

| what | where | what it needs | tried |
|---|---|---|---|
| the firmware of the Belka, Povodok and Kryska | Windows 11 x64, macOS 26 ARM64, Ubuntu 24.04 LTS x64 [17] | the nRF Connect SDK v3.4.0, NIC-SDK | built on Linux |
| the application, `app/` | a computer with Flutter | Flutter 3.47 or later, Dart 3.8 | Linux, Flutter 3.50: analysed and tested |
| the Python tools and checks, `tools/`, `calc/` | a computer | Python 3.8 or later by vermin 1.6 [18]; `cryptography`, `cbor2`, `zcbor`, `numpy`, `c3d`, `ezc3d`, `intelhex` as each tool asks | Linux, Python 3.12 (the repository's check) and 3.13 |
| the C3D files | the software of a gait laboratory | C3D | read back by `c3d` and `ezc3d` in the tests; opened in no laboratory's software yet |

## Sources

1. Flutter, Supported deployment platforms, as of Flutter 3.50
   ([docs.flutter.dev](https://docs.flutter.dev/reference/supported-platforms)).
2. Microsoft, USB device class drivers included in Windows
   ([learn.microsoft.com](https://learn.microsoft.com/en-us/windows-hardware/drivers/usbcon/supported-usb-classes)).
3. Third parties, not Apple: SEGGER, emUSB-Device CDC-NCM
   ([segger.com](https://segger.com/products/connectivity/emusb-device/add-ons/cdc-ncm-class));
   Audinate, USB Ethernet adaptors for macOS
   ([audinate.com](https://www.audinate.com/learning/faqs/dvs-usb-ethernet-adaptor-choice-for-macos-systems)).
4. Linux, `drivers/net/usb/cdc_ncm.c` and `usbnet.c`: the name `eth` unless the address is zero or
   locally administered
   ([github.com/torvalds/linux](https://github.com/torvalds/linux/blob/master/drivers/net/usb/usbnet.c)).
5. Android, `EthernetTracker.java`: the interfaces taken, `eth\d+` on 13 and 14, `(usb|eth)\d+`
   from 15 ([android.googlesource.com](https://android.googlesource.com/platform/packages/modules/Connectivity/+/refs/heads/main/service-t/src/com/android/server/ethernet/EthernetTracker.java));
   the common kernel builds `cdc_ncm`, `usb-storage`, `vfat` and `exfat`
   ([gki_defconfig](https://android.googlesource.com/kernel/common/+/refs/heads/android15-6.6/arch/arm64/configs/gki_defconfig)).
6. Android 15 Compatibility Definition, 7.7.2, USB host mode: "if device implementations include
   a USB port supporting host mode", they "MUST implement the Android USB host API"
   ([source.android.com](https://source.android.com/docs/compatibility/15/android-15-cdd)).
7. Apple, Charge and connect with the USB-C connector on your iPhone: iPhone 15 and later,
   external storage devices, USB to Ethernet adapters
   ([support.apple.com](https://support.apple.com/en-us/105099)).
8. Apple Developer Forums, thread 802640
   ([developer.apple.com](https://developer.apple.com/forums/thread/802640)): an engineer's
   answer, not a document.
9. Android, Reading network state: the system chooses the default network
   ([developer.android.com](https://developer.android.com/develop/connectivity/network-ops/reading-network-state)).
10. Apple, `NSLocalNetworkUsageDescription`: iOS and iPadOS 14.0, macOS 11.0
    ([developer.apple.com](https://developer.apple.com/documentation/bundleresources/information-property-list/nslocalnetworkusagedescription)).
11. Microsoft, File system functionality comparison: NTFS, exFAT, UDF and FAT32
    ([learn.microsoft.com](https://learn.microsoft.com/en-us/windows/win32/fileio/filesystem-functionality-comparison)).
12. Apple, Disk Utility User Guide, File system formats: MS-DOS (FAT) and ExFAT
    ([support.apple.com](https://support.apple.com/guide/disk-utility/file-system-formats-dsku19ed921c/mac)).
13. Android, Storage: "Android 6.0 added USB support" as portable storage
    ([source.android.com](https://source.android.com/docs/core/storage)).
14. Apple, iPhone User Guide, external storage devices: APFS, HFS+, exFAT, FAT32 or FAT
    ([support.apple.com](https://support.apple.com/guide/iphone/external-storage-devices-iph95baac91f/ios)).
15. Zephyr, MCUmgr, its list of tools and libraries: nRF Connect Device Manager on Android and iOS
    over Bluetooth; the others on a computer
    ([docs.zephyrproject.org](https://docs.zephyrproject.org/latest/services/device_mgmt/mcumgr.html)).
16. Nordic, nRF Connect SDK v3.4.0, *Requirements reference*, "Supported operating systems
    (proprietary tools)", Tier 1 to 3.
17. The same, "Supported operating systems (firmware)".
18. The lowest Python by the code's syntax and library
    ([pypi.org/project/vermin](https://pypi.org/project/vermin/)).
19. Flutter, Networking: `INTERNET` in the main manifest
    ([docs.flutter.dev](https://docs.flutter.dev/data-and-backend/networking)); Building macOS
    apps, the entitlements: `network.client` in both files, `network.server` in the release's too
    ([docs.flutter.dev](https://docs.flutter.dev/platform-integration/macos/building)); Request
    local network permissions on Android: enforced for a target of Android 17, API level 37
    ([docs.flutter.dev](https://docs.flutter.dev/platform-integration/android/local-network-permission)).
20. Flutter 3.50, `packages/flutter_tools/gradle/src/main/kotlin/FlutterExtension.kt`: compile and
    target SDK 36, the lowest 24.
21. `flutter_libserialport` 0.6.0: Android, Linux, macOS and Windows; MIT, libserialport LGPL-3.0;
    macOS 10.11 and API level 21 its own floors, by its podspec and its Gradle file
    ([pub.dev](https://pub.dev/packages/flutter_libserialport)).
22. `usb_serial` 0.6.0: Android alone, API level 21 its floor; the CDC-ACM driver of
    usb-serial-for-android; the device's permission asked as it opens
    ([pub.dev](https://pub.dev/packages/usb_serial)).
23. Apple, Entitlement Key Reference (archived), Enabling App Sandbox:
    `com.apple.security.device.serial`, "Interaction with serial devices"
    ([developer.apple.com](https://developer.apple.com/library/archive/documentation/Miscellaneous/Reference/EntitlementKeyReference/Chapters/EnablingAppSandbox.html)).
24. systemd, `rules.d/50-udev-default.rules.in`: `tty[A-Z]*[0-9]`, `ttyACM0` among them, given the
    group `dialout`
    ([github.com/systemd/systemd](https://github.com/systemd/systemd/blob/main/rules.d/50-udev-default.rules.in)).
25. Android, USB host overview: an application with an intent filter for the device "automatically
    receives permission if the user allows your application to handle the intent"
    ([developer.android.com](https://developer.android.com/develop/connectivity/usb/host)).
