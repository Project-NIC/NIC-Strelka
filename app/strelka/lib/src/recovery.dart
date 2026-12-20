/// MCUboot's serial recovery over the cable (FIRMWARE.md, The firmware's own updates): Povodok's
/// own image, which comes over the cable alone. The frames are SMP's as on TCP, sent as MCUboot's
/// boot_serial.c reads them: the length of the frame and its CRC (u16, big-endian), the frame,
/// its CRC-16 (CCITT from 0, big-endian), all of it in base64 lines of 123 B at most — 6 9 the
/// first line's mark, 4 20 the next ones', a newline each — and a frame of 1 024 B at most, in
/// 8 lines at most. The port under it is the application's: Android's USB host, or a computer's
/// serial port.
library;

import 'dart:async';
import 'dart:convert';
import 'dart:math';
import 'dart:typed_data';

import 'smp.dart';

/// CRC-16/CCITT from 0 (XMODEM): MCUboot's crc16_ccitt over a frame; 0 over a frame and its CRC.
int crc16(List<int> data) {
  var crc = 0;
  for (final b in data) {
    crc ^= b << 8;
    for (var i = 0; i < 8; i++) {
      crc = (crc & 0x8000) != 0 ? ((crc << 1) ^ 0x1021) & 0xFFFF : (crc << 1) & 0xFFFF;
    }
  }
  return crc;
}

/// The bytes a line carries: 120 characters of base64, the line 123 B with its mark and newline,
/// under MCUboot's 128 (BOOT_MAX_LINE_INPUT_LEN).
const int _lineBytes = 90;

/// [frame] as the lines MCUboot reads.
Uint8List recoveryLines(Uint8List frame) {
  final c = crc16(frame);
  final all = Uint8List(frame.length + 4)
    ..[0] = (frame.length + 2) >> 8
    ..[1] = (frame.length + 2) & 0xFF
    ..setRange(2, 2 + frame.length, frame)
    ..[frame.length + 2] = c >> 8
    ..[frame.length + 3] = c & 0xFF;
  final out = BytesBuilder(copy: false);
  for (var o = 0; o < all.length; o += _lineBytes) {
    out
      ..add(o == 0 ? const [6, 9] : const [4, 20])
      ..add(ascii.encode(base64.encode(all.sublist(o, min(o + _lineBytes, all.length)))))
      ..addByte(10);
  }
  return out.takeBytes();
}

/// MCUboot's answers out of the bytes its port gives: each frame whole, its CRC right, without it.
class RecoveryReader {
  final List<int> _line = [];
  final List<int> _acc = [];

  /// The frames made whole by [bytes].
  List<Uint8List> add(List<int> bytes) {
    final out = <Uint8List>[];
    for (final b in bytes) {
      if (b != 10) {
        if (_line.length < 256) _line.add(b);
        continue;
      }
      var l = List<int>.of(_line);
      _line.clear();
      if (l.isNotEmpty && l.last == 13) l = l.sublist(0, l.length - 1);
      if (l.length < 2) continue;
      if (l[0] == 6 && l[1] == 9) {
        _acc.clear();
      } else if (!(l[0] == 4 && l[1] == 20)) {
        continue; // a line of no frame
      }
      try {
        _acc.addAll(base64.decode(ascii.decode(l.sublist(2))));
      } on FormatException {
        _acc.clear();
        continue;
      }
      if (_acc.length > 2 && _acc.length == (_acc[0] << 8 | _acc[1]) + 2) {
        final f = Uint8List.fromList(_acc.sublist(2));
        _acc.clear();
        if (f.length >= 2 && crc16(f) == 0) out.add(Uint8List.sublistView(f, 0, f.length - 2));
      }
    }
    return out;
  }
}

/// SMP over MCUboot's serial recovery, one request at a time, its answer known by its sequence;
/// [input] the port's bytes, [write] what sends to it, [wait] how long an answer is waited for.
class RecoveryClient {
  RecoveryClient(Stream<Uint8List> input, this._write, {this.wait = const Duration(seconds: 5)}) {
    _sub = input.listen(_take);
  }

  final Future<void> Function(Uint8List bytes) _write;
  final Duration wait;
  final RecoveryReader _reader = RecoveryReader();
  late final StreamSubscription<Uint8List> _sub;
  Completer<Uint8List>? _waiting;
  int _waitingSeq = -1;
  int _seq = 0;

  void _take(Uint8List bytes) {
    for (final f in _reader.add(bytes)) {
      final w = _waiting;
      if (w != null && f.length >= smpHeaderBytes && f[6] == _waitingSeq) {
        _waiting = null;
        w.complete(f);
      }
    }
  }

  /// A request and its answer's map, sent [tries] times at most, each answer waited for [wait]
  /// or the client's; the answer's error as an [SmpError], none at all as [Rc.timeout].
  Future<Map<String, Object?>> request(
    int op,
    int group,
    int cmd, {
    Map<String, Object?> body = const {},
    int tries = 3,
    Duration? wait,
  }) async {
    final seq = _seq = (_seq + 1) & 0xFF;
    final lines = recoveryLines(smpFrame(op, group, seq, cmd, body: body));
    for (var t = 0; t < tries; t++) {
      final c = _waiting = Completer<Uint8List>();
      _waitingSeq = seq;
      await _write(lines);
      try {
        final f = await c.future.timeout(wait ?? this.wait);
        return smpAnswer(decodeCborMap(Uint8List.sublistView(f, smpHeaderBytes)));
      } on TimeoutException {
        _waiting = null;
      }
    }
    throw const SmpError(Rc.timeout);
  }

  Future<void> close() => _sub.cancel();
}

/// The recovery held: MCUboot's console echo control, 0/1, which it answers 0 whatever it carries,
/// sent until it answers — every frame it takes keeps it in the recovery past its 3 s wait with the
/// cable in (boot_serial.c, boot_serial_input), and a frame sent while it sets its console up a
/// second time, entering the recovery at the boot mode's word or with no image to start, is lost,
/// and sent again.
Future<void> holdRecovery(
  RecoveryClient c, {
  int tries = 30,
  Duration wait = const Duration(milliseconds: 300),
}) =>
    c.request(opWrite, groupOs, 1, tries: tries, wait: wait);

/// The data a request carries over the cable: its frame then within MCUboot's 1 024 B and 8 lines.
const int recoveryPiece = 512;

/// [image] into the unit through its serial recovery: MCUboot's upload, 1/1, from the offset it
/// gives, the length with the first piece and no hash — the recovery reads none — written straight
/// over the image it had; then its restart, 0/5, the new image started. [onProgress] the bytes it
/// has.
Future<void> updateOverCable(
  RecoveryClient c,
  Uint8List image, {
  void Function(int done, int total)? onProgress,
}) async {
  var off = 0;
  while (off < image.length) {
    final end = min(off + recoveryPiece, image.length);
    final rsp = await c.request(
      opWrite,
      groupImg,
      1,
      body: {
        if (off == 0) ...{'image': 0, 'len': image.length},
        'off': off,
        'data': Uint8List.sublistView(image, off, end),
      },
    );
    final next = rsp['off'];
    if (next is! int || next <= off) throw const SmpError(Rc.corrupt); // it takes it not
    off = next;
    onProgress?.call(off, image.length);
  }
  await restartFromRecovery(c);
}

/// The restart out of the recovery, 0/5: with no image sent, the one it has started again.
Future<void> restartFromRecovery(RecoveryClient c) async {
  try {
    await c.request(opWrite, groupOs, 5, tries: 1);
  } on SmpError catch (e) {
    if (e.rc != Rc.timeout) rethrow; // gone to restart before it answered
  }
}

/// Povodok sent into its serial recovery: MCUmgr's restart, 0/5, with its boot_mode 1 — refused
/// with 6, a bad state, off the cable or while the set records (FIRMWARE.md, The firmware's own
/// updates). Its port, "Povodok recovery", comes up as Povodok starts again.
Future<void> povodokToRecovery(SmpClient c) => c.write(groupOs, 5, body: {'boot_mode': 1});

/// The names MCUboot's port gives itself on USB (each project's sysbuild/mcuboot.conf): Povodok's
/// recovery's, and that of the Belka's image, which runs on Zvjozdočka, Ugoljok and Kryska too.
const String povodokRecovery = 'Povodok recovery';
const String unitRecovery = 'Strelka recovery';
