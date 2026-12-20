/// The firmware (APP.md, What it must do, 13; The menus, 6; the sketch
/// app/mockups/en/settings-e-firmware.png): the signed images fetched from the public repository's
/// folder and kept on the phone, checked; the units of the set with the version each runs, a bar
/// and its state; the Belkas updated by SMP through Povodok one at a time, a unit off taking it
/// when it is on; Povodok's own over the cable: restarted into MCUboot's serial recovery by
/// MCUmgr's restart with its boot_mode, then its image sent on the recovery's USB serial port
/// (cable.dart), and a Povodok left in the recovery reached from the join screen, the screen then
/// without a client (FIRMWARE.md, The firmware's own updates). The screens have run on no device.
library;

import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:material_ui/material_ui.dart';
import 'package:strelka/strelka.dart';

import 'cable.dart';
import 'data.dart';
import 'l10n/app_localizations.dart';
import 'main.dart';

/// A unit in the table: Povodok, n null, or a Belka by its number; its 64/0 and its update's state.
class FirmwareRow {
  FirmwareRow(this.n, this.info, {this.reachable = true});

  final int? n;
  final Map<String, Object?> info;
  final bool reachable;
  String state = '';
  double? progress;
}

enum RowState { waiting, taking, done, current, off, failed, cable }

class FirmwareScreen extends StatefulWidget {
  const FirmwareScreen(
      {super.key,
      this.client,
      this.dir,
      this.source,
      this.loadRows,
      this.update,
      this.toRecovery,
      this.openCable,
      this.cableHere,
      this.poll = const Duration(milliseconds: 500),
      this.settle = const Duration(seconds: 1)});

  final SmpClient? client;      // Povodok's, the units updated through it one at a time

  /// For the tests: the phone's folder, the folder fetched from, the units, the update.
  final Directory? dir;
  final Uri? source;
  final Future<List<FirmwareRow>> Function()? loadRows;
  final Future<void> Function(int n, Uint8List image, void Function(int, int) progress)? update;

  /// For the tests: Povodok sent into its recovery, its port opened, whether the system has one,
  /// how often the port is looked for after the restart, how long after it is found the first
  /// frame waits.
  final Future<void> Function()? toRecovery;
  final Future<CablePort?> Function()? openCable;
  final bool? cableHere;
  final Duration poll, settle;

  @override
  State<FirmwareScreen> createState() => _FirmwareScreenState();
}

class _FirmwareScreenState extends State<FirmwareScreen> {
  FirmwareSet? _fw;
  List<FirmwareRow>? _rows;
  final Map<FirmwareRow, RowState> _state = {};
  bool _busy = false;
  String? _note, _trouble;

  @override
  void initState() {
    super.initState();
    unawaited(_load());
  }

  Future<Directory> _dir() async =>
      widget.dir ?? Directory('${(await phoneDir()).path}/firmware');

  Future<void> _load() async {
    try {
      final fw = await keptFirmware(await _dir());
      final rows = await (widget.loadRows ?? _readRows)();
      if (!mounted) return;
      setState(() {
        _fw = fw;
        _rows = rows;
        _mark();
      });
    } on Exception catch (e) {
      if (mounted) setState(() => _trouble = '$e');
    }
  }

  /// The units: the Belkas of the set, asked through Povodok, then Povodok itself; without a
  /// client, Povodok alone, in its recovery, its version unknown.
  Future<List<FirmwareRow>> _readRows() async {
    final c = widget.client;
    if (c == null) return [FirmwareRow(null, const {})];
    final set = await c.read(groupStrelka, Strelka.set);
    final belkas = [
      for (final b in set['belkas'] as List<Object?>? ?? const [])
        (b as Map<Object?, Object?>)['n'] as int
    ]..sort();
    final units = await unitsOnSet(c, belkas);
    return [
      for (final u in units) FirmwareRow(u.n, u.info, reachable: u.reachable),
      FirmwareRow(null, await c.read(groupStrelka, Strelka.info)),
    ];
  }

  void _mark() {
    for (final r in _rows ?? const <FirmwareRow>[]) {
      _state[r] = !r.reachable
          ? RowState.off
          : _fw != null && fwOf(r.info) == _fw!.version
              ? RowState.current
              : r.n == null
                  ? RowState.cable            // Povodok: one image slot, over the cable alone
                  : _state[r] == RowState.done
                      ? RowState.done
                      : RowState.waiting;
    }
  }

  Future<void> _fetch() async {
    final t = AppLocalizations.of(context);
    setState(() {
      _busy = true;
      _trouble = _note = null;
    });
    try {
      final fw = await fetchFirmware(await _dir(), source: widget.source);
      if (!mounted) return;
      setState(() {
        if (fw == null) {
          _note = t.fwNotPublished;
        } else {
          _fw = fw;
          _note = t.fwFetched(fw.version);
        }
        _mark();
      });
    } on Exception catch (e) {
      if (mounted) setState(() => _trouble = '$e');
    } finally {
      if (mounted) setState(() => _busy = false);
    }
  }

  Future<void> _give(FirmwareRow r, Uint8List image, void Function(int, int) progress) async {
    final n = r.n!;
    if (widget.update != null) return widget.update!(n, image, progress);
    await updateUnit(widget.client!.toUnit(n), image, onProgress: progress);
  }

  /// Every Belka not on the version, one at a time; Povodok's row is never waiting.
  Future<void> _updateAll() async {
    final fw = _fw;
    if (fw == null) return;
    setState(() {
      _busy = true;
      _trouble = _note = null;
    });
    for (final r in _rows ?? const <FirmwareRow>[]) {
      if (r.n == null) continue;                    // Povodok's own over the cable alone
      if (_state[r] != RowState.waiting && _state[r] != RowState.failed) continue;
      final image = imageFor(fw, r.info);
      if (image == null) continue;
      setState(() => _state[r] = RowState.taking);
      try {
        await _give(r, image, (done, total) {
          if (mounted) setState(() => r.progress = done / total);
        });
        if (mounted) setState(() => _state[r] = RowState.done);
      } on Exception catch (e) {
        if (mounted) {
          setState(() {
            _state[r] = RowState.failed;
            _trouble = '${_name(r)}: $e';
          });
        }
      }
    }
    if (mounted) setState(() => _busy = false);
  }

  /// Povodok's own image over the cable: its port opened if it is in its recovery already, else
  /// Povodok asked into it and its port looked for as it starts again; then the image sent and
  /// Povodok started on it.
  Future<void> _overCable(FirmwareRow r) async {
    final t = AppLocalizations.of(context);
    final image = _fw?.images['povodok'];
    if (image == null) return;
    await _onCable(r, (c) => updateOverCable(c, image, onProgress: (done, total) {
          if (mounted) setState(() => r.progress = done / total);
        }));
    if (mounted && _state[r] == RowState.done) setState(() => _note = t.fwRestarted);
  }

  /// A Povodok left in its recovery started again on the image it has.
  Future<void> _leaveRecovery(FirmwareRow r) => _onCable(r, restartFromRecovery);

  Future<void> _onCable(FirmwareRow r, Future<void> Function(RecoveryClient c) work) async {
    final t = AppLocalizations.of(context);
    final open = widget.openCable ?? openRecoveryPort;
    setState(() {
      _busy = true;
      _trouble = _note = null;
      _state[r] = RowState.taking;
      r.progress = null;
    });
    CablePort? port;
    try {
      port = await open();
      if (port == null) {
        final c = widget.client;
        if (widget.toRecovery != null) {
          await widget.toRecovery!();
        } else if (c != null) {
          await povodokToRecovery(c);
        }
        if (mounted) setState(() => _note = t.fwToRecovery);
        for (var i = 0; i < 30 && port == null; i++) {
          await Future<void>.delayed(widget.poll);
          port = await open();
        }
        if (port == null) throw Exception(t.fwNoPort);
        // MCUboot, its console up for its 3 s wait with the cable in, sets it up again as it
        // enters the recovery at the boot mode's word (boot/zephyr/main.c), dropping what it read
        await Future<void>.delayed(widget.settle);
      }
      final c = RecoveryClient(port.input, port.write);
      try {
        await work(c);
      } finally {
        await c.close();
      }
      if (mounted) setState(() => _state[r] = RowState.done);
    } on SmpError catch (e) {
      if (mounted) {
        setState(() {
          _state[r] = RowState.failed;
          _trouble = e.rc == Rc.badState ? t.fwCableFirst : '${_name(r)}: $e';
        });
      }
    } on Exception catch (e) {
      if (mounted) {
        setState(() {
          _state[r] = RowState.failed;
          _trouble = '${_name(r)}: $e';
        });
      }
    } finally {
      await port?.close();
      if (mounted) setState(() => _busy = false);
    }
  }

  /// Povodok's buttons for the cable, or why there are none on this system.
  Widget? _cableButtons(AppLocalizations t, FirmwareRow r) {
    final s = _state[r];
    if (r.n != null || (s != RowState.cable && s != RowState.failed)) return null;
    if (!(widget.cableHere ?? cableOffered)) return Text(t.fwCableNot);
    return Wrap(spacing: 8, children: [
      TextButton(
          onPressed: _busy || _fw?.images['povodok'] == null ? null : () => _overCable(r),
          child: Text(t.fwSendCable)),
      if (widget.client == null)
        TextButton(
            onPressed: _busy ? null : () => _leaveRecovery(r), child: Text(t.fwLeaveRecovery)),
    ]);
  }

  String _name(FirmwareRow r) => r.n == null
      ? 'P${(r.info['n'] as int? ?? 0) + 1}'
      : '${kindLetter(r.info['kind'] as int? ?? kindBelka)}${r.n}';

  String _stateText(AppLocalizations t, RowState s) => switch (s) {
        RowState.waiting => t.fwWaiting,
        RowState.taking => t.fwTaking,
        RowState.done => t.fwDone,
        RowState.current => t.fwCurrent,
        RowState.off => t.fwOff,
        RowState.failed => t.fwFailed,
        RowState.cable => t.fwCable,
      };

  @override
  Widget build(BuildContext context) {
    final t = AppLocalizations.of(context);
    final fw = _fw;
    final rows = _rows;
    final waiting = _state.entries
        .any((e) => e.key.n != null && (e.value == RowState.waiting || e.value == RowState.failed));
    return Scaffold(
      appBar: AppBar(title: Text(t.fwTitle)),
      body: ListView(padding: const EdgeInsets.all(12), children: [
        Text(fw == null ? t.fwNone : t.fwReady(fw.version),
            style: const TextStyle(color: Look.yellow)),
        const SizedBox(height: 8),
        Wrap(spacing: 8, children: [
          OutlinedButton(onPressed: _busy ? null : _fetch, child: Text(t.fwFetch)),
          FilledButton(
              onPressed: _busy || fw == null || !waiting ? null : _updateAll,
              child: Text(t.fwUpdateAll)),
        ]),
        const SizedBox(height: 8),
        if (rows == null && _trouble == null)
          const Center(child: CircularProgressIndicator())
        else
          for (final r in rows ?? const <FirmwareRow>[])
            ListTile(
              dense: true,
              leading: Text(_name(r), style: const TextStyle(color: Look.yellow)),
              title: Text(fwOf(r.info), style: const TextStyle(color: Look.white)),
              subtitle: _state[r] == RowState.taking
                  ? LinearProgressIndicator(value: r.progress)
                  : _cableButtons(t, r),
              trailing: Text(_stateText(t, _state[r] ?? RowState.waiting)),
            ),
        const SizedBox(height: 8),
        Text(t.fwHow, style: const TextStyle(fontSize: 12)),
        if (_note != null)
          Padding(
            padding: const EdgeInsets.only(top: 8),
            child: Text(_note!, style: const TextStyle(color: Color(0xFF55FF55))),
          ),
        if (_trouble != null)
          Padding(
            padding: const EdgeInsets.only(top: 8),
            child: Text(_trouble!, style: TextStyle(color: Theme.of(context).colorScheme.error)),
          ),
      ]),
    );
  }
}
