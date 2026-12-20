import 'dart:async';
import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:cryptography/cryptography.dart';
import 'package:cupertino_ui/cupertino_ui.dart' show GlobalCupertinoLocalizations;
import 'package:flutter_localizations/flutter_localizations.dart' show GlobalWidgetsLocalizations;
import 'package:flutter_test/flutter_test.dart';
import 'package:material_ui/material_ui.dart';
import 'package:pusinka/cable.dart';
import 'package:pusinka/firmware.dart';
import 'package:pusinka/l10n/app_localizations.dart';
import 'package:strelka/strelka.dart';

Widget localized(Widget child) => MaterialApp(
      locale: const Locale('en'),
      localizationsDelegates: const [
        AppLocalizations.delegate,
        GlobalMaterialLocalizations.delegate,
        GlobalWidgetsLocalizations.delegate,
        GlobalCupertinoLocalizations.delegate,
      ],
      supportedLocales: AppLocalizations.supportedLocales,
      home: child,
    );

/// An image with MCUboot's header, version 0.8.6, and a body (tools/strelka_images.py, fake_image).
Uint8List image(int size) {
  final b = Uint8List(32 + size);
  ByteData.sublistView(b)
    ..setUint32(0, 0x96F3B83D, Endian.little)
    ..setUint16(8, 32, Endian.little)
    ..setUint32(12, size, Endian.little);
  b[20] = 0;
  b[21] = 8;
  b[22] = 6;
  for (var i = 0; i < size; i++) {
    b[32 + i] = (0x5A + i) & 0xFF;
  }
  return b;
}

/// A made-up MCUboot recovery behind a port: the image kept, the restarts and holds counted, the
/// first [deaf] frames dropped as it sets its console up again.
class FakeRecovery {
  FakeRecovery({this.deaf = 0});

  final StreamController<Uint8List> _out = StreamController();
  final RecoveryReader _reader = RecoveryReader();
  final BytesBuilder image = BytesBuilder();
  int resets = 0, holds = 0, deaf;

  CablePort port() => CablePort(_out.stream, _write, () async {});

  Future<void> _write(Uint8List bytes) async {
    for (final f in _reader.add(bytes)) {
      if (deaf > 0) {
        deaf--;
        continue;
      }
      final h = SmpHeader.parse(f);
      final body = decodeCborMap(Uint8List.sublistView(f, 8));
      final Map<String, Object?> answer;
      if (h.group == groupImg && h.cmd == 1) {
        if (body['off'] == image.length) image.add(body['data'] as Uint8List);
        answer = {'rc': 0, 'off': image.length};
      } else if (h.group == groupOs && h.cmd == 1) {
        holds++;
        answer = {'rc': 0};
      } else {
        resets++;
        answer = {'rc': 0};
      }
      _out.add(recoveryLines(smpFrame(h.op + 1, h.group, h.seq, h.cmd, body: answer)));
    }
  }
}

/// The firmware's screen: the version kept on the phone, the units each with its own and its
/// state — waiting, up to date, off, over the cable — and the Belkas updated one at a time;
/// Povodok's image over the cable alone, never by the screen.
void main() {
  late Directory dir;

  setUpAll(() async {
    dir = await Directory.systemTemp.createTemp('pusinka_fw');
    final images = <String, Object?>{};
    for (final kind in ['belka', 'povodok']) {
      final b = image(2000 + kind.length);
      await File('${dir.path}/$kind.bin').writeAsBytes(b);
      final sha = (await Sha256().hash(b)).bytes;
      images[kind] = {
        'file': '$kind.bin.gz',
        'size': b.length,
        'sha256': [for (final x in sha) x.toRadixString(16).padLeft(2, '0')].join(),
      };
    }
    await File('${dir.path}/manifest.json')
        .writeAsString(jsonEncode({'version': '0.8.6', 'images': images}));
  });

  tearDownAll(() => dir.delete(recursive: true));

  testWidgets('the units, their versions and states; the Belkas updated, Povodok by its cable',
      (tester) async {
    final given = <(int, int)>[];
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
        dir: dir,
        loadRows: () async => [
          FirmwareRow(1, {'who': 2, 'kind': 0, 'fw': [0, 8, 5]}),
          FirmwareRow(7, {'who': 2, 'kind': 1, 'fw': [0, 8, 6]}),
          FirmwareRow(3, const {}, reachable: false),
          FirmwareRow(null, {'who': 0, 'n': 0, 'fw': [0, 8, 5]}),
        ],
        update: (n, image, progress) async {
          given.add((n, image.length));
          progress(image.length, image.length);
        },
      )));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    expect(find.text('Firmware 0.8.6 on the phone, signed and checked'), findsOneWidget);
    expect(find.text('waiting'), findsOneWidget);
    expect(find.text('over the cable'), findsOneWidget);
    expect(find.text('up to date ✓'), findsOneWidget);
    expect(find.text('off: later'), findsOneWidget);
    expect(find.text('K7'), findsOneWidget);
    expect(find.text('P1'), findsOneWidget);
    await tester.runAsync(() async {
      await tester.tap(find.text('Update all'));
      await Future<void>.delayed(const Duration(milliseconds: 100));
    });
    await tester.pump();
    expect(given, [(1, 2037)]);                     // the Belka's image; Povodok's not given
    expect(find.text('done ✓'), findsOneWidget);
    expect(find.text('over the cable'), findsOneWidget);
  });

  testWidgets('Povodok asked into its recovery, its port found, its image sent over the cable',
      (tester) async {
    final rec = FakeRecovery();
    var asked = 0, opened = 0;
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
        dir: dir,
        cableHere: true,
        poll: const Duration(milliseconds: 10),
        loadRows: () async => [FirmwareRow(null, {'who': 0, 'n': 0, 'fw': [0, 8, 5]})],
        toRecovery: () async => asked++,
        openCable: (product) async {
          expect(product, 'Povodok recovery');
          return opened++ == 0 ? null : rec.port();                // there after the restart
        },
      )));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    await tester.runAsync(() async {
      await tester.tap(find.text('send it over the cable'));
      await Future<void>.delayed(const Duration(milliseconds: 500));
    });
    await tester.pump();
    final want = File('${dir.path}/povodok.bin').readAsBytesSync();
    expect(asked, 1);
    expect(rec.image.toBytes(), want);
    expect(rec.resets, 1);
    expect(rec.holds, 1);
    expect(find.text('done ✓'), findsOneWidget);
    expect(find.text('Povodok starts on its new firmware: join it again'), findsOneWidget);
  });

  testWidgets('a unit whose firmware does not start rescued: restarted by hand, held, the image',
      (tester) async {
    final rec = FakeRecovery(deaf: 2);       // its first frames lost as it sets its console up
    final asked = <String>[];
    var looks = 0;
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
        dir: dir,
        cableHere: true,
        poll: const Duration(milliseconds: 5),
        openCable: (product) async {
          asked.add(product);
          if (product != 'Strelka recovery') return null;
          return ++looks < 4 ? null : rec.port();                   // the magnet held a while
        },
      )));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    expect(find.text('B, K'), findsOneWidget);
    expect(find.text('a unit whose firmware does not start — a Belka, a Kryska'), findsOneWidget);
    await tester.runAsync(() async {
      await tester.tap(find.text('send it over the cable').last);
      await Future<void>.delayed(const Duration(milliseconds: 1500));
    });
    await tester.pump();
    expect(asked.toSet(), {'Strelka recovery'});
    expect(rec.image.toBytes(), File('${dir.path}/belka.bin').readAsBytesSync());
    expect(rec.holds, 1);
    expect(rec.resets, 1);
    expect(find.text('the unit starts on the firmware sent'), findsOneWidget);
  });

  testWidgets('from the join screen, no client: Povodok in its recovery started again',
      (tester) async {
    final rec = FakeRecovery();
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
          dir: dir, cableHere: true, openCable: (product) async => rec.port())));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    expect(find.text('P1'), findsOneWidget);
    await tester.runAsync(() async {
      await tester.tap(find.text('restart without a firmware').first);
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    expect(rec.resets, 1);
    expect(rec.image.length, 0);
  });

  testWidgets('the recovery refused off the cable; no serial port on this system', (tester) async {
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
        dir: dir,
        cableHere: true,
        loadRows: () async => [FirmwareRow(null, {'who': 0, 'n': 0, 'fw': [0, 8, 5]})],
        toRecovery: () async => throw const SmpError(Rc.badState),
        openCable: (product) async => null,
      )));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    await tester.runAsync(() async {
      await tester.tap(find.text('send it over the cable'));
      await Future<void>.delayed(const Duration(milliseconds: 200));
    });
    await tester.pump();
    expect(find.text('refused: the cable in first, and not while the set records'), findsOneWidget);
    await tester.runAsync(() async {
      await tester.pumpWidget(localized(FirmwareScreen(
        key: UniqueKey(),
        dir: dir,
        cableHere: false,
        loadRows: () async => [FirmwareRow(null, {'who': 0, 'n': 0, 'fw': [0, 8, 5]})],
      )));
      await Future<void>.delayed(const Duration(milliseconds: 300));
    });
    await tester.pump();
    expect(find.textContaining('not on this system'), findsOneWidget);
  });
}
