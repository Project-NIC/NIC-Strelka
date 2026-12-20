/// The USB cable to MCUboot's serial recovery, its own port (FIRMWARE.md, The firmware's own
/// updates), known by its name alone — "Povodok recovery", or "Strelka recovery" for a Belka, a
/// Zvjozdočka, an Ugoljok or a Kryska, both with MCUboot's VID and PID: on Android by its USB host
/// API (usb_serial, its CDC-ACM driver from usb-serial-for-android; Android asks the user's leave
/// for the device, unless the application's filter for it was allowed, app/README.md), on Windows,
/// macOS and Linux by the system's serial port (flutter_libserialport). Neither plugin is made for
/// an iPhone or an iPad, and none is offered there. Run on no device yet.
library;

import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_libserialport/flutter_libserialport.dart';
import 'package:strelka/strelka.dart';
import 'package:usb_serial/usb_serial.dart';

/// A port open to the recovery: its bytes in, a write out, closed after.
class CablePort {
  CablePort(this.input, this.write, this.close);

  final Stream<Uint8List> input;
  final Future<void> Function(Uint8List bytes) write;
  final Future<void> Function() close;
}

/// Whether this system gives the application a USB serial port.
bool get cableOffered =>
    Platform.isAndroid || Platform.isWindows || Platform.isMacOS || Platform.isLinux;

/// The port of the recovery named [product] — [povodokRecovery] or [unitRecovery], by its name, the
/// VID and PID being MCUboot's defaults for both — opened at 115 200 Bd, 8N1; null while it is not
/// there.
Future<CablePort?> openRecoveryPort(String product) async {
  if (Platform.isAndroid) return _android(product);
  if (cableOffered) return _computer(product);
  return null;
}

Future<CablePort?> _android(String product) async {
  final devices = await UsbSerial.listDevices();
  UsbDevice? d;
  for (final x in devices) {
    if (x.productName == product) d = x;
  }
  if (d == null) return null;
  final p = await d.create(UsbSerial.CDC);
  if (p == null || !await p.open()) return null;
  await p.setPortParameters(115200, UsbPort.DATABITS_8, UsbPort.STOPBITS_1, UsbPort.PARITY_NONE);
  await p.setDTR(true);
  final input = p.inputStream;
  if (input == null) {
    await p.close();
    return null;
  }
  return CablePort(input, p.write, () async {
    await p.close();
  });
}

Future<CablePort?> _computer(String product) async {
  for (final name in SerialPort.availablePorts) {
    final p = SerialPort(name);
    if (p.productName != product) {
      p.dispose();
      continue;
    }
    if (!p.openReadWrite()) {
      p.dispose();
      return null;
    }
    final cfg = SerialPortConfig()
      ..baudRate = 115200
      ..bits = 8
      ..stopBits = 1
      ..parity = SerialPortParity.none
      ..setFlowControl(SerialPortFlowControl.none);
    p.config = cfg;
    cfg.dispose();
    final reader = SerialPortReader(p);
    return CablePort(reader.stream, (b) async {
      p.write(b, timeout: 2000);
    }, () async {
      reader.close();
      p.close();
      p.dispose();
    });
  }
  return null;
}
