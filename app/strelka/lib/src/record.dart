/// A Belka's record as RECORD.md has it: MUF, Strelka's profile MUFS (NIC-SDK, MUF.md) — blocks
/// of 512 B, the head and its continuation, the set's table, the constants, each stream's blocks
/// as they fill — the data, the high-g channel where it is kept, the information, the temperature
/// and the cell — an index after every 200 blocks, the end, the head's blocks again after it; every
/// number little-endian, every block ending in a CRC-32 over the 508 bytes before it. Read block by
/// block as it comes in, Strelka's glue as tools/strelka_record.py is: a block of another session
/// put aside. What the application needs of it to write the C3D: the head, the place and the units
/// from the table, and the steps on the set's grid, converted as tools/strelka_record.py converts
/// them, which this follows.
library;

import 'dart:convert';
import 'dart:typed_data';

import 'places.dart';

const int blockBytes = 512;

/// A file's whole part, 2 GiB less a block: a file so long goes on in its next part, `_2`, `_3`,
/// begun with the head again; a shorter one is the record's last (RECORD.md, The file).
const int partBytes = 0x80000000 - blockBytes;
const double periodS = 0.020;
const String recordMark = 'MUFS';
const int kindHead = 0x01;
const int kindHeadMore = 0x02;
const int kindEnd = 0x03;
const int kindTable = 0x04;
const int kindInfo = 0x05;
const int kindConst = 0x06;
const int kindIndex = 0x07;
const int kindData = 0x10;
const int kindHg = 0x11; // the high-g channel's stream, beside the data
const int kindSlow = 0x12; // the temperature and the cell, a step a second
const int _payload = 28; // where a block's steps begin
const int _missing = -32768; // a step lost: every value
const int _noCalTime = 0xFFFFFFFF;
const int kindBelka = 0; // 64/0's `kind`, the table's letters
const int kindKryska = 1;
const int kindZvjozdocka = 2;

bool _isNumbered(int kind) =>
    (kind >= kindEnd && kind <= kindIndex) ||
    kind == kindData ||
    kind == kindHg ||
    kind == kindSlow;

/// A unit's kind as a letter: B a Belka, K Kryska, Z Zvjozdočka.
String kindLetter(int kind) => const {kindKryska: 'K', kindZvjozdocka: 'Z'}[kind] ?? 'B';

final Uint32List _crcTable = () {
  final t = Uint32List(256);
  for (var n = 0; n < 256; n++) {
    var c = n;
    for (var k = 0; k < 8; k++) {
      c = (c & 1) != 0 ? 0xEDB88320 ^ (c >> 1) : c >> 1;
    }
    t[n] = c;
  }
  return t;
}();

/// CRC-32, IEEE, zlib's.
int crc32(Uint8List data, [int start = 0, int? end]) {
  var c = 0xFFFFFFFF;
  for (var i = start; i < (end ?? data.length); i++) {
    c = _crcTable[(c ^ data[i]) & 0xFF] ^ (c >> 8);
  }
  return c ^ 0xFFFFFFFF;
}

bool blockOk(Uint8List b) =>
    b.length == blockBytes &&
    crc32(b, 0, blockBytes - 4) == ByteData.sublistView(b).getUint32(blockBytes - 4, Endian.little);

String _text(Uint8List b, int at, int len) {
  var end = at;
  while (end < at + len && b[end] != 0) {
    end++;
  }
  return utf8.decode(b.sublist(at, end), allowMalformed: true); // UTF-8, as the head keeps it
}

/// A group, as MUF's head has it (MUF.md, 6): the stream it lies in, its first value in the step
/// and how many, their type letter, the scale — a value's step is mantissa × 10^exp10 — its name,
/// unit and range.
class RecordGroup {
  RecordGroup(this.stream, this.first, this.count, this.type, this.exp10, this.mantissa,
      this.name, this.unit, this.range);

  factory RecordGroup.parse(Uint8List b, int at) {
    final d = ByteData.sublistView(b);
    final m = d.getInt16(at + 6, Endian.little);
    return RecordGroup(b[at], b[at + 1], b[at + 2], String.fromCharCode(b[at + 3]),
        d.getInt8(at + 5), m == 0 ? 1 : m, _text(b, at + 12, 8), _text(b, at + 20, 8),
        d.getUint16(at + 29, Endian.little));
  }

  final int stream, first, count, exp10, mantissa, range;
  final String type, name, unit;

  /// A value's step in nano-units (tools/strelka_record.py, _nano).
  int get stepNano {
    var e = exp10 + 9;
    if (e >= 0) {
      var v = mantissa;
      for (; e > 0; e--) {
        v *= 10;
      }
      return v;
    }
    var div = 1;
    for (; e < 0; e++) {
      div *= 10;
    }
    return (mantissa / div).round();
  }

  /// What 32 768 steps make.
  int get full => (stepNano * 32768 / 1e9).round();
}

int _i16(ByteData d, int at) => d.getInt16(at, Endian.little);

/// The session's head (RECORD.md, The head): the head's block and its continuation, the
/// constants after the table — and what the tools take of them: the accelerometer and the gyro of
/// the data stream, the high-g channel's where the record keeps it, step 0's period and time, the
/// calibration; the place and the units from the set's table, filled by the RecordReader.
class RecordHead {
  RecordHead._(Uint8List b) {
    final d = ByteData.sublistView(b);
    session = d.getUint16(6, Endian.little);
    belka = b[8];
    chip = d.getUint64(9, Endian.little);
    heads = b[22];
    timeUs = d.getUint64(24, Endian.little);
    tzMin = d.getInt8(32) * 15;
    sensorName = _text(b, 33, 16);
    _groups = b[21];
    for (var s = 0; s < b[20] && s < 18; s++) {
      final at = 64 + 8 * s;
      if (b[at] == kindData) rateHz = d.getUint32(at + 1, Endian.little) ~/ 1000;
    }
    for (var g = 0; g < 8 && groups.length < _groups; g++) {
      groups.add(RecordGroup.parse(b, 208 + 36 * g));
    }
  }

  /// A head for steps that came another way than a record, the live view saved (live_file.dart):
  /// the fields given, the time and the sensor's own rate unknown, zeros.
  RecordHead.of({
    required this.session,
    required this.belka,
    required this.chip,
    required this.rateHz,
    required this.n,
    required this.accG,
    required this.gyroDps,
    required this.place,
    required Map<int, int> units,
    this.sensorName = '',
    this.hgRange = 0,
    this.hgStepNg = 0,
    this.hgCal = const [0, 0, 0, 0, 0, 0],
    this.hgCalRange = 0,
    this.accStepNg = 0,
    this.gyroStepNdps = 0,
    this.accCal = const [0, 0, 0, 0, 0, 0],
    this.gyroScale = const [0, 0, 0],
    this.gyroZero = const [0, 0, 0],
    this.calTime = 0,
    this.calTemp = 0,
    this.calAccG = 0,
    this.calGyroDps = 0,
  }) {
    calibrated = calTime != 0;
    accRange = accG;
    gyroRange = gyroDps;
    this.units.addAll(units);
  }

  int session = 0, belka = 0, chip = 0, rateHz = 0, n = 1, heads = 1;

  /// Step 0's time, µs since 1970, 0 unknown, and its period: the time of any step known by its
  /// place on the grid.
  int timeUs = 0, period0 = 0;
  int get timePeriod => period0;

  /// How the time was kept (0 steered by the SYNC, 1 the sensor's own drawn onto the grid), the
  /// zone in minutes.
  int clock = 0, tzMin = 0;

  int _groups = 0;

  /// The head's groups, in their order.
  final List<RecordGroup> groups = [];

  /// The high-g channel kept in its own stream: its range, step, six readings and the range of
  /// its calibration; hgRange 0 none.
  int hgRange = 0, hgStepNg = 0, hgCalRange = 0;
  List<int> hgCal = const [0, 0, 0, 0, 0, 0];
  bool get hasHg => hgRange != 0;
  List<int> accCal = const [0, 0, 0, 0, 0, 0], gyroZero = const [0, 0, 0];

  /// The gyro's scale, 32 768 for 1 as the unit keeps it; the record's 10 000 for 1 turned back.
  List<num> gyroScale = const [32768, 32768, 32768];

  /// A calibration kept, by its readings; its time, s since 1970, 0 none or unknown.
  bool calibrated = false;
  int calTime = 0;

  /// The calibration's temperature, 0.01 °C.
  int calTemp = 0;

  /// The unit's place, from the set's table.
  String place = '';
  String sensorName = '';
  int accG = 0, gyroDps = 0, accStepNg = 0, gyroStepNdps = 0, sensorHz = 0;
  int accRange = 0, gyroRange = 0;

  /// The ranges the calibration was made at, ±g and ±°/s; 0 the session's own.
  int calAccG = 0, calGyroDps = 0;

  /// The session's units, each one's number and kind, from the set's table; empty when unknown.
  final Map<int, int> units = {};

  /// The head of a head's block, or null when it is none. Whole once its continuation and the
  /// constants are read (RecordReader).
  static RecordHead? parse(Uint8List b) => _isHead(b, kindHead) ? RecordHead._(b) : null;

  static bool _isHead(Uint8List b, int kind) =>
      b.length == blockBytes &&
      String.fromCharCodes(b.sublist(0, 4)) == recordMark &&
      b[4] == 1 &&
      b[5] == kind;

  bool get _groupsWhole => groups.length >= _groups;

  void _more(Uint8List b) {
    for (var g = 0; g < 13 && groups.length < _groups; g++) {
      groups.add(RecordGroup.parse(b, 12 + 36 * g));
    }
  }

  RecordGroup? _group(String name) => groups.where((g) => g.name == name).firstOrNull;

  /// The groups read into the fields; the constants' step where it came, its last 12 B the
  /// high-g channel's calibration where the record keeps the channel (RECORD.md, The constants).
  void _settle(Uint8List? constants) {
    final acc = groups.where((g) => g.stream == kindData && g.unit == 'g').firstOrNull;
    final gyro = groups.where((g) => g.stream == kindData && g.unit == 'dps').firstOrNull;
    accRange = acc?.range ?? 0;
    accStepNg = acc?.stepNano ?? 0;
    accG = acc?.full ?? 0;
    gyroRange = gyro?.range ?? 0;
    gyroStepNdps = gyro?.stepNano ?? 0;
    gyroDps = gyro?.full ?? 0;
    calAccG = _group('ACC_CAL')?.range ?? 0;
    calGyroDps = _group('GYRO_Z0')?.range ?? 0;
    final hg = groups.where((g) => g.stream == kindHg).firstOrNull;
    if (hg != null) {
      hgRange = hg.range;
      hgStepNg = hg.stepNano;
      hgCalRange = _group('HG_CAL')?.range ?? 0;
    }
    if (constants == null) return;
    final d = ByteData.sublistView(constants);
    period0 = d.getUint32(0, Endian.little);
    n = constants[4];
    clock = constants[5];
    calibrated = _i16(d, 12) != _missing;
    if (calibrated) {
      final t = d.getUint32(6, Endian.little);
      calTime = t == _noCalTime ? 0 : t;
      calTemp = _i16(d, 10) == _missing ? 0 : _i16(d, 10);
      accCal = [for (var i = 0; i < 6; i++) _i16(d, 12 + 2 * i)];
      gyroZero = [for (var i = 0; i < 3; i++) _i16(d, 24 + 2 * i)];
      gyroScale = [
        for (var i = 0; i < 3; i++) d.getUint16(30 + 2 * i, Endian.little) * 32768 / 10000
      ];
    }
    if (hgRange != 0 && _i16(d, 36) != _missing) {
      hgCal = [for (var i = 0; i < 6; i++) _i16(d, 36 + 2 * i)];
    }
  }

  /// The high-g channel's three in g: by its step, or by its own calibration
  /// (tools/strelka_record.py, hg_convert and hg_calibration).
  List<double> hgConvert(List<int> raw) {
    if (!calibrated || hgCal.every((v) => v == 0)) {
      final step = hgStepNg != 0 ? hgStepNg * 1e-9 : (hgRange / 32768);
      return [for (final v in raw) v * step];
    }
    final k = hgCalRange != 0 && hgRange != 0 ? hgCalRange / hgRange : 1.0;
    final c = [for (final v in hgCal) v * k];
    return [
      for (var i = 0; i < 3; i++)
        (raw[i] - (c[2 * i] + c[2 * i + 1]) / 2) /
            ((c[2 * i] - c[2 * i + 1]) / 2 == 0 ? 1.0 : (c[2 * i] - c[2 * i + 1]) / 2),
    ];
  }

  /// Steps in one period at the record's rate: 1 at 50 Hz, 640 at 32 kHz.
  int get stepsAPeriod {
    final s = (rateHz * periodS).round();
    return s < 1 ? 1 : s;
  }

  /// Six raw values into g and °/s: by the ranges, by the sensor's own steps where the head gives
  /// them, and by the calibration where there is one and [calibrated] is left true — false for the
  /// live view's steps, which the Belka calibrated (tools/strelka_record.py, convert).
  List<double> convert(List<int> raw, {bool calibrated = true}) {
    var acc = accG / 32768;
    var gyro = gyroDps / 32768;
    if (accStepNg != 0 && gyroStepNdps != 0) {
      acc = accStepNg * 1e-9;
      gyro = gyroStepNdps * 1e-9;
    }
    if (!this.calibrated || !calibrated) {
      return [for (var i = 0; i < 3; i++) raw[i] * acc, for (var i = 3; i < 6; i++) raw[i] * gyro];
    }
    // made in other ranges than the session's: the readings by the nominal steps (RECORD.md)
    final ka = calAccG == 0 ? 1.0 : calAccG / (accRange != 0 ? accRange : accG);
    final kg = calGyroDps == 0 ? 1.0 : calGyroDps / (gyroRange != 0 ? gyroRange : gyroDps);
    final c = [for (final v in accCal) v * ka];
    final zero = [for (var i = 0; i < 3; i++) (c[2 * i] + c[2 * i + 1]) / 2];
    final perG = [
      for (var i = 0; i < 3; i++)
        ((c[2 * i] - c[2 * i + 1]) / 2) == 0 ? 1.0 : (c[2 * i] - c[2 * i + 1]) / 2
    ];
    final scale = [for (final s in gyroScale) s / 32768 == 0 ? 1.0 : s / 32768];
    return [
      for (var i = 0; i < 3; i++) (raw[i] - zero[i]) / perG[i],
      for (var i = 0; i < 3; i++) (raw[3 + i] - gyroZero[i] * kg) * gyro / scale[i],
    ];
  }
}

List<List<int>?> _steps(Uint8List b, int size) {
  final d = ByteData.sublistView(b);
  final n = b[1] * size <= blockBytes - 4 - _payload ? b[1] : (blockBytes - 4 - _payload) ~/ size;
  return [
    for (var i = 0; i < n; i++)
      () {
        final raw = [for (var a = 0; a < size ~/ 2; a++) _i16(d, _payload + size * i + 2 * a)];
        return raw.every((v) => v == _missing) ? null : raw;
      }(),
  ];
}

/// A data block's steps on the set's grid: its number, the first step's grid index — step 0 at
/// the first step of period PERIOD0 — and the raw six of each, null for a step lost.
class DataBlock {
  DataBlock(this.session, this.number, this.firstIndex, this.steps);

  final int session, number, firstIndex;
  final List<List<int>?> steps;

  static DataBlock? parse(Uint8List b, RecordHead head) {
    if (b[0] != kindData) return null;
    final d = ByteData.sublistView(b);
    return DataBlock(d.getUint16(2, Endian.little), d.getUint32(4, Endian.little),
        head.period0 * head.stepsAPeriod + d.getUint32(8, Endian.little), _steps(b, 12));
  }
}

/// A high-g block's steps on the set's grid, as a data block's: its own first step on the data's
/// grid, the raw three of each, null for a step lost.
class HgBlock {
  HgBlock(this.session, this.number, this.firstIndex, this.steps);

  final int session, number, firstIndex;
  final List<List<int>?> steps;

  static HgBlock? parse(Uint8List b, RecordHead head) {
    if (b[0] != kindHg) return null;
    final d = ByteData.sublistView(b);
    return HgBlock(d.getUint16(2, Endian.little), d.getUint32(4, Endian.little),
        head.period0 * head.stepsAPeriod + d.getUint32(8, Endian.little), _steps(b, 6));
  }
}

/// A record coming in by its bytes, in order: whole blocks read as they complete, the head, its
/// continuation and the constants kept, the place and the units put into it from the set's table,
/// the data and the high-g blocks handed on. A block failing its CRC skipped, as a reader must; a
/// block of another session — an earlier file's left in the room this one took — put aside; the
/// head's blocks again, after the end or at a part's start, passed over (RECORD.md, The file).
class RecordReader {
  RecordReader(this.onData, {this.onHg});

  final void Function(DataBlock block) onData;
  final void Function(HgBlock block)? onHg;
  final BytesBuilder _pending = BytesBuilder(copy: false);
  final Map<int, Uint8List> _table = {};
  int _tableBytes = -1;
  bool _tableRead = false;
  RecordHead? _head;
  bool _whole = false;

  /// Blocks of another session put aside.
  int foreign = 0;

  /// The head once whole: its continuation and the constants read, or a stream's block come.
  RecordHead? get head => _whole ? _head : null;

  /// A head's block read: a record of Strelka's, its head perhaps not yet whole.
  bool get begun => _head != null;

  /// The head is whole, the set's table in it where the record has one.
  bool get settled => _whole;

  /// The set's table once its blocks have all come (RECORD.md, The set's table); null till then,
  /// and for a record that has none.
  String? get table {
    if (_tableBytes < 0) return null;
    final all = BytesBuilder(copy: false);
    for (var i = 0; all.length < _tableBytes; i++) {
      final part = _table[i];
      if (part == null) return null;
      all.add(part);
    }
    return utf8.decode(all.takeBytes().sublist(0, _tableBytes), allowMalformed: true);
  }

  void add(Uint8List bytes) {
    _pending.add(bytes);
    if (_pending.length < blockBytes) return;
    final all = _pending.takeBytes();
    var at = 0;
    for (; at + blockBytes <= all.length; at += blockBytes) {
      _block(Uint8List.sublistView(all, at, at + blockBytes));
    }
    if (at < all.length) _pending.add(Uint8List.sublistView(all, at));
  }

  void _block(Uint8List b) {
    if (!blockOk(b)) return;
    final d = ByteData.sublistView(b);
    if (String.fromCharCodes(b.sublist(0, 3)) == 'MUF') {
      final h = _head;
      if (h == null) {
        _head = RecordHead.parse(b);
      } else if (d.getUint16(6, Endian.little) != h.session) {
        foreign++;
      } else if (!_whole && RecordHead._isHead(b, kindHeadMore) && !h._groupsWhole) {
        h._more(b);
      }
      return;
    }
    final own = _head;
    if (own == null) return;
    if (d.getUint16(2, Endian.little) != own.session || !_isNumbered(b[0])) {
      foreign++;
      return;
    }
    if (b[0] == kindTable) {
      _tableBytes = d.getUint16(12, Endian.little);
      _table[d.getUint32(4, Endian.little)] = Uint8List.fromList(b.sublist(14, blockBytes - 4));
      final text = _tableRead ? null : table;
      if (text != null) _units(own, text);
      return;
    }
    if (b[0] == kindConst) {
      if (!_whole) {
        own._settle(Uint8List.fromList(b.sublist(_payload, _payload + 48)));
        _whole = true;
      }
      return;
    }
    final data = b[0] == kindData || b[0] == kindHg;
    if (!data) return;
    if (!_whole) {
      own._settle(null); // the constants lost: step 0 at period 0, no calibration
      _whole = true;
    }
    final dataBlock = DataBlock.parse(b, own);
    if (dataBlock != null) onData(dataBlock);
    final hg = onHg == null ? null : HgBlock.parse(b, own);
    if (hg != null) onHg!(hg);
  }

  /// The session's units and the unit's place from the table's rows under the line naming the
  /// columns, each unit's kind by its letter, B where none (tools/strelka_record.py, table_units).
  void _units(RecordHead own, String text) {
    _tableRead = true;
    List<String>? cols;
    for (final r in tableRows(text)) {
      if (r.isNotEmpty && r[0] == 'belka') {
        cols = r;
      } else if (cols != null && r.isNotEmpty && RegExp(r'^[0-9]+$').hasMatch(r[0])) {
        final row = {for (var i = 0; i < r.length && i < cols.length; i++) cols[i]: r[i]};
        final n = int.parse(r[0]);
        own.units[n] =
            const {'K': kindKryska, 'Z': kindZvjozdocka}[row['kind'] ?? 'B'] ?? kindBelka;
        if (n == own.belka) own.place = row['place'] ?? '';
      }
    }
  }
}
