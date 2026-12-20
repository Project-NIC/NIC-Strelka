/// The firmware over the cable, held to MCUboot's serial recovery (boot_serial.c): the CRC by its
/// check value, the lines by Python's binascii.crc_hqx and base64, and an upload whole against a
/// made-up recovery that refuses what MCUboot would — a line over 127 B, a frame over 1 024 B or
/// 8 lines, a field it does not read — and loses an answer once.
library;

import 'dart:async';
import 'dart:convert';
import 'dart:typed_data';

import 'package:cryptography/cryptography.dart';
import 'package:strelka/strelka.dart';
import 'package:test/test.dart';

/// A made-up MCUboot recovery: lines in, answers out, the image kept.
class FakeRecovery {
  final StreamController<Uint8List> out = StreamController();
  final List<String> faults = [];
  final BytesBuilder _line = BytesBuilder();
  final List<int> _acc = [];
  int _lines = 0, size = 0, resets = 0, holds = 0;
  Uint8List image = Uint8List(0);
  bool loseOnce = true;
  int deaf = 0; // the frames it drops, setting its console up again

  Future<void> write(Uint8List bytes) async {
    for (final b in bytes) {
      _line.addByte(b);
      if (b == 10) _takeLine(_line.takeBytes());
    }
  }

  void _takeLine(Uint8List raw) {
    if (raw.length > 127) faults.add('a line of ${raw.length} B');
    final l = raw.sublist(0, raw.length - 1);
    if (l[0] == 6 && l[1] == 9) {
      _acc.clear();
      _lines = 0;
    } else if (!(l[0] == 4 && l[1] == 20)) {
      return;
    }
    _lines++;
    _acc.addAll(base64.decode(ascii.decode(l.sublist(2))));
    if (_acc.length < 2 || _acc.length != (_acc[0] << 8 | _acc[1]) + 2) return;
    if (_lines > 8 || _acc.length > 1024) faults.add('a frame of $_lines lines, ${_acc.length} B');
    final f = Uint8List.fromList(_acc.sublist(2));
    _acc.clear();
    if (crc16(f) != 0) return faults.add('a CRC wrong');
    if (deaf > 0) {
      deaf--;
      return;
    }
    final h = SmpHeader.parse(f);
    final body = decodeCborMap(Uint8List.sublistView(f, 8, f.length - 2));
    if (h.group == groupImg && h.cmd == 1) {
      if (body.keys.any((k) => !{'image', 'data', 'len', 'off'}.contains(k))) {
        faults.add('fields ${body.keys}');
      }
      final off = body['off'] as int;
      if (off == 0) {
        size = body['len'] as int;
        image = Uint8List(0);
      }
      if (off == image.length) image = Uint8List.fromList([...image, ...body['data'] as Uint8List]);
      if (off == 512 && loseOnce) {
        // its answer lost: asked again
        loseOnce = false;
        return;
      }
      _answer(h, {'rc': 0, 'off': image.length});
    } else if (h.group == groupOs && h.cmd == 5) {
      resets++;
      _answer(h, {'rc': 0});
    } else if (h.group == groupOs && h.cmd == 1) {
      holds++; // the console's echo control: 0, whatever it carries
      _answer(h, {'rc': 0});
    } else {
      _answer(h, {'rc': 8});
    }
  }

  void _answer(SmpHeader h, Map<String, Object?> body) {
    final lines = recoveryLines(smpFrame(h.op + 1, h.group, h.seq, h.cmd, body: body));
    out.add(Uint8List.sublistView(lines, 0, 7)); // in pieces, as a port gives them
    out.add(Uint8List.sublistView(lines, 7));
  }
}

void main() {
  test('CRC-16/CCITT from 0: its check value, and 0 over a frame with its CRC', () {
    expect(crc16(ascii.encode('123456789')), 0x31C3);
    expect(crc16([...ascii.encode('123456789'), 0x31, 0xC3]), 0);
  });

  test('the lines as Python builds them', () async {
    final f = Uint8List.fromList([
      2,
      0,
      0,
      7,
      0,
      1,
      0x2a,
      1,
      0xa1,
      0x63,
      ...ascii.encode('off'),
      0x18,
      0x64,
    ]);
    expect(recoveryLines(f), [6, 9, ...ascii.encode('ABECAAAHAAEqAaFjb2ZmGGREqw=='), 10]);
    final big = Uint8List.fromList([for (var i = 0; i < 512; i++) i & 255]);
    final lines = recoveryLines(big);
    expect(lines.length, 706);
    expect(
      (await Sha256().hash(lines)).bytes.map((b) => b.toRadixString(16).padLeft(2, '0')).join(),
      '1ef90c2498bafbf50ae026cceaa9c9b8d453d695a0e592346f4d940da8390e14',
    );
  });

  test('an answer read through noise and a line broken in two', () {
    final r = RecoveryReader();
    final lines = recoveryLines(smpFrame(opWriteRsp, groupOs, 9, 5, body: {'rc': 0}));
    expect(r.add([...ascii.encode('boot banner\r\n'), ...lines.sublist(0, 5)]), isEmpty);
    final got = r.add(lines.sublist(5));
    expect(got, hasLength(1));
    expect(SmpHeader.parse(got.single).seq, 9);
  });

  test('an image uploaded whole over the cable, an answer lost once, then the restart', () async {
    final rec = FakeRecovery();
    // the lost answer waited for briefly here, so that it costs the test no 5 s
    final c = RecoveryClient(rec.out.stream, rec.write, wait: const Duration(milliseconds: 200));
    final image = Uint8List.fromList([for (var i = 0; i < 5000; i++) (i * 31 + 7) & 255]);
    final seen = <int>[];
    await updateOverCable(c, image, onProgress: (d, t) => seen.add(d));
    expect(rec.faults, isEmpty);
    expect(rec.image, image);
    expect(rec.size, image.length);
    expect(rec.resets, 1);
    expect(seen.last, image.length);
    await restartFromRecovery(c);
    expect(rec.resets, 2);
    await c.close();
  });

  test('the recovery held through the frames lost as it sets its console up again', () async {
    final rec = FakeRecovery()..deaf = 3;
    final c = RecoveryClient(rec.out.stream, rec.write);
    await holdRecovery(c, wait: const Duration(milliseconds: 20));
    expect(rec.holds, 1);
    expect(rec.deaf, 0);
    rec.deaf = 1000;
    await expectLater(holdRecovery(c, tries: 3, wait: const Duration(milliseconds: 20)),
        throwsA(isA<SmpError>().having((e) => e.rc, 'rc', Rc.timeout)));
    await c.close();
  });
}
