"""NIC-Strelka — a Belka's record, read, written and exported.

The record is RECORD.md's: MUF, Strelka's profile MUFS. A session is one file of blocks of 512 B,
written by NIC-SDK's writer: the head and its continuation, the set's table, the constants, then
each stream's blocks as they fill — the data, the high-g channel where it is kept, the
information, the temperature and the cell — an index after every 200 blocks, the end, and the
head's blocks again after it. NIC-SDK's reader reads it. This is Strelka's glue around the two:
what the head, the groups and the constants say, a block of another session left in a file's room
put aside, the steps on the set's grid, the calibration, the CSV — one reference for the firmware
and the application in both directions.

    python3 tools/strelka_record.py session.MUFS            the head, the table, the streams, the end
    python3 tools/strelka_record.py session.MUFS out.csv    the steps as CSV
"""

import csv
import io
import math
import os
import struct
import sys
import tempfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# NIC-SDK checked out beside NIC-Strelka, or where NIC_SDK says
sys.path.insert(0, os.path.join(os.environ.get("NIC_SDK", os.path.join(os.path.dirname(ROOT),
                                                                      "NIC-SDK")), "tools"))
import muf  # noqa: E402
import mufwrite  # noqa: E402

BLOCK = 512
STEPS = 40                       # steps in a data block, 12 B each
HG_STEPS = 80                    # steps in a high-g block, 6 B each
INFO_STEPS = 120                 # steps in an information block, 4 B each
SLOW_STEPS = 120                 # the temperature and the cell, a step a second
PERIOD_S = 0.020
MISSING = (-32768,) * 6          # a step lost: its six values; a reading is never −32 768
HG_MISSING = (-32768,) * 3
NO_SIGNAL = -128                 # the SYNC's signal when none was heard
NO_CAL_TIME = 0xFFFFFFFF
TIME_RADIO = 2                   # the head's time source: a radio's sync (MUF.md, A.1)
KIND_HEAD, KIND_HEAD_MORE, KIND_END, KIND_TABLE = 0x01, 0x02, 0x03, 0x04
KIND_INFO, KIND_CONST, KIND_INDEX = 0x05, 0x06, 0x07
KIND_DATA, KIND_HG, KIND_SLOW = 0x10, 0x11, 0x12
NUMBERED = (KIND_END, KIND_TABLE, KIND_INFO, KIND_CONST, KIND_INDEX, KIND_DATA, KIND_HG, KIND_SLOW)
CLOCKS = {0: "steered", 1: "the sensor's own, drawn onto the grid"}
END_WHY = {0: "unfinished", 1: "the SYNC's state said stop", 2: "switched off by magnet A",
           3: "the cell low", 4: "the card full", 5: "a fault",
           16: "switched off by the application", 17: "the set silent, every Povodok gone"}
KINDS = {0: "B", 1: "K", 2: "Z"}  # a Belka, Kryska, Zvjozdočka: 64/0's `kind`, the table's
CONST = struct.Struct("<IBBIh6h3h3H")      # the constants' step, 36 B; the high-g's six after
INFO_STEP = struct.Struct("<hbB")


def block_ok(block):
    return len(block) == BLOCK and zlib.crc32(block[:-4]) == struct.unpack("<I", block[-4:])[0]


def _clip(v):
    """A reading never the value MUF takes for one lost."""
    return max(-32767, min(32767, v))


# --- the profile: what NIC-SDK's writer is given ------------------------------------------------

def scale(nano):
    """A step in nano-units as MUF's mantissa and power of ten (firmware/common/record.c,
    rec_scale): exact where it fits 16 bits, else rounded, a half up, to the most digits that do."""
    if not nano:
        return 1, 0
    m, e = nano, -9
    while m % 10 == 0:
        m, e = m // 10, e + 1
    while m > 32767:
        m, e = (m + 5) // 10, e + 1
    return m, e


def _group(stream, first, count, typ, name, unit, nano, rng=0, ref=0):
    mantissa, exp10 = scale(nano)
    return dict(stream=stream, first=first, count=count, type=typ, name=name, unit=unit,
                mantissa=mantissa, exp10=exp10, range=rng, ref=ref)


def profile(session, belka, chip, fw=(0, 0, 0), rate_hz=100, n=1, clock=0, first_period=0,
            time_us=0, time_period=None, tz_min=0, sensor="", cal_temp=0, cal_time=0,
            acc=(16, 488000), gyro=(2000, 70000000), high_g=False, hg=None, cal=None,
            cal_acc=None, cal_gyro=None, cal_hg=None):
    """A session's head, streams, groups and constants as a Belka gives them to the writer
    (firmware/common/record.c). acc, gyro and hg — the high-g channel kept beside, or None — are
    each (range, step in nano-units); cal a dict of acc and hg (six readings each), gyro_zero and
    gyro_scale (three each, the scale 32 768 for 1 as the unit keeps it), or None; cal_acc,
    cal_gyro and cal_hg the (range, step) the calibration was made at, the session's where None.
    The phone's time, given at time_period, is moved to step 0's, first_period."""
    time_period = first_period if time_period is None else time_period
    cal_acc, cal_gyro = cal_acc or acc, cal_gyro or gyro
    cal_hg = cal_hg or hg
    start = time_us + (first_period - time_period) * 20000 if time_us else 0
    head = dict(letter="S", session=session, unit=belka, chip=chip, fw=tuple(fw),
                time_source=TIME_RADIO, start_us=start, tz_q=int(tz_min / 15), name=sensor[:16])
    mhz = rate_hz * 1000
    streams = [(KIND_DATA, mhz, STEPS, 12, 0)]
    if hg:
        streams.append((KIND_HG, mhz, HG_STEPS, 6, 0))
    streams += [(KIND_INFO, mhz, INFO_STEPS, 4, 0), (KIND_SLOW, 1000, SLOW_STEPS, 4, 0),
                (KIND_CONST, 0, 1, 48 if hg else 36, 0)]
    groups = [_group(KIND_DATA, 0, 3, "h", "ACC_HG" if high_g else "ACC", "g", acc[1], acc[0]),
              _group(KIND_DATA, 3, 3, "h", "GYRO", "dps", gyro[1], gyro[0])]
    if hg:
        groups.append(_group(KIND_HG, 0, 3, "h", "ACC_HG", "g", hg[1], hg[0], ref=1))
    groups += [_group(KIND_INFO, 0, 1, "h", "OFFSET", "ns", 10 ** 9),
               _group(KIND_INFO, 1, 1, "b", "SIGNAL", "dBm", 10 ** 9),
               _group(KIND_INFO, 2, 1, "B", "RADIO", "", 0),
               _group(KIND_SLOW, 0, 1, "h", "TEMP", "degC", 10 ** 7),
               _group(KIND_SLOW, 1, 1, "H", "CELL", "mV", 10 ** 9),
               _group(KIND_CONST, 0, 1, "I", "PERIOD0", "s", 2 * 10 ** 7),
               _group(KIND_CONST, 1, 1, "B", "N", "", 0),
               _group(KIND_CONST, 2, 1, "B", "CLOCK", "", 0),
               _group(KIND_CONST, 3, 1, "I", "CAL_TIME", "s", 10 ** 9),
               _group(KIND_CONST, 4, 1, "h", "CAL_TEMP", "degC", 10 ** 7),
               _group(KIND_CONST, 5, 6, "h", "ACC_CAL", "g", cal_acc[1], cal_acc[0]),
               _group(KIND_CONST, 11, 3, "h", "GYRO_Z0", "dps", cal_gyro[1], cal_gyro[0]),
               _group(KIND_CONST, 14, 3, "H", "GYRO_K", "", 10 ** 5)]
    if hg:
        groups.append(_group(KIND_CONST, 17, 6, "h", "HG_CAL", "g", cal_hg[1], cal_hg[0]))
    m = -32768
    if cal:
        # the unit keeps 32 768 for 1; the record 10 000, MUF's scale a power of ten
        k = [(s * 10000 + 16384) // 32768 for s in cal["gyro_scale"]]
        constants = CONST.pack(first_period, n, clock, cal_time or NO_CAL_TIME, cal_temp,
                               *cal["acc"], *cal["gyro_zero"], *k)
        hg_cal = tuple(cal.get("hg", (m,) * 6))
    else:
        constants = CONST.pack(first_period, n, clock, NO_CAL_TIME, m, *(m,) * 6, *(m,) * 3,
                               *(0xFFFF,) * 3)
        hg_cal = (m,) * 6
    if hg:
        constants += struct.pack("<6h", *hg_cal)
    return dict(head=head, streams=streams, groups=groups, constants=constants, rate_hz=rate_hz,
                hg=bool(hg))


def compose(p, table, steps, step_of, entry_of, hg_of=None, temp_centi=0, cell_mv=0, why=1,
            dropped=0):
    """A session's file as a Belka composes it (firmware/common/session.c): the profile p given to
    NIC-SDK's writer with the set's table (None none), then steps 0 to steps - 1. step_of(k) step
    k's six, MISSING a lost one; entry_of(k) its (offset_ns, signal, povodok, syncs), the signal
    and the Povodok None where none; hg_of(k) its high-g three; the temperature and the cell a
    step a second; the end. A list of the blocks — without the head's blocks after the end, which
    the card's writer puts there (RECORD.md, The file)."""
    out = []
    w = mufwrite.Writer(out.append, p["head"], p["streams"], p["groups"], table_csv=table or "",
                        constants=p["constants"])
    data, k_hg = 0, 1 if p["hg"] else None
    info = 2 if p["hg"] else 1
    slow = info + 1
    for k in range(steps):
        raw = tuple(step_of(k))
        lost = raw == MISSING
        w.step(data, struct.pack("<6h", *(MISSING if lost else [_clip(v) for v in raw])))
        if k_hg is not None:
            h = tuple(hg_of(k)) if hg_of else HG_MISSING
            w.step(k_hg, struct.pack("<3h", *(HG_MISSING if h == HG_MISSING else
                                              [_clip(v) for v in h])))
        offset, signal, povodok, syncs = entry_of(k)
        who = ((0xF if povodok is None else povodok & 0xF) << 4) | (syncs & 0xF)
        w.step(info, INFO_STEP.pack(-32768 if lost else _clip(offset),
                                    NO_SIGNAL if signal is None else signal, who))
        if k % p["rate_hz"] == 0:
            w.step(slow, struct.pack("<hH", temp_centi, cell_mv))
    w.dropped = dropped
    w.end(why)
    return out


def heads_of(blocks):
    """The head's blocks of a composed file: what the writer puts again after its end."""
    return [b for b in blocks if b[:4] == b"MUFS"]


def units_bytes(units):
    """The session's units as 64/1 carries them: a bit a unit, then 2 bits each for its kind
    (COMMANDS.md, 64/1)."""
    mask, kinds = 0, 0
    for n, kind in units.items():
        mask |= 1 << n
        kinds |= kind << (2 * n)
    return mask.to_bytes(8, "little"), kinds.to_bytes(16, "little")


def units_of(mask, kinds):
    """The session's units read back from 64/1: each unit's number and kind."""
    m, k = int.from_bytes(mask, "little"), int.from_bytes(kinds, "little")
    return {n: (k >> (2 * n)) & 3 for n in range(64) if m >> n & 1}


# --- the file read: Strelka's glue before NIC-SDK's reader ---------------------------------------

def own_blocks(data):
    """The file with every block of another session — an earlier file's, left in the room this
    one took at its start — made zeros, the room unwritten, which NIC-SDK's reader skips; and
    what the glue counts on the way: the blocks of another session, the blocks failing their CRC,
    the numbers missing among the file's own."""
    data = data[:len(data) // BLOCK * BLOCK]
    blocks = [data[i:i + BLOCK] for i in range(0, len(data), BLOCK)]
    head = next((b for b in blocks if block_ok(b) and b[:4] == b"MUFS" and b[5] == KIND_HEAD),
                None)
    if head is None:
        raise ValueError("no head: not a Strelka record")
    own = struct.unpack_from("<H", head, 6)[0]
    out, foreign, bad, numbers = [], 0, 0, set()
    for b in blocks:
        if b == bytes(BLOCK):
            out.append(b)
            continue
        if not block_ok(b):
            bad += 1
            out.append(b)
            continue
        is_head = b[:3] == b"MUF"
        session = struct.unpack_from("<H", b, 6 if is_head else 2)[0]
        if session != own or (not is_head and b[0] not in NUMBERED):
            foreign += 1
            out.append(bytes(BLOCK))
            continue
        if not is_head:
            numbers.add(struct.unpack_from("<I", b, 4)[0])
        out.append(b)
    gaps = sorted(set(range(max(numbers) + 1)) - numbers) if numbers else []
    return b"".join(out), foreign, bad, gaps


def _nano(g):
    return round(g["mantissa"] * 10 ** (g["exp10"] + 9))


def read(data):
    """One session's file: its head, as the tools take it — the session, the unit, the rate, the
    accelerometer and the gyro, their ranges, steps and calibration, the high-g channel's where the
    record keeps it, step 0's period and time, the place and the units from the set's table — the
    table's text and rows, every stream's steps by their numbers, the end (None if the file is cut
    off), the block numbers missing, how many blocks failed their CRC and how many were another
    session's."""
    clean, foreign, bad, gaps = own_blocks(data)
    with tempfile.NamedTemporaryFile(suffix=".MUFS", delete=False) as t:
        t.write(clean)
    try:
        f = muf.read(t.name)
    finally:
        os.unlink(t.name)
    if f["mark"] != "MUFS":
        raise ValueError(f"a record of {f['mark']}, not Strelka's")
    streams = {s["kind"]: s for s in f["streams"]}
    groups = {g["name"]: g for s in f["streams"] for g in s["groups"]}
    rate = streams[KIND_DATA]["rate_mhz"] // 1000
    const = f["steps"].get(KIND_CONST) or [(0, (0,) * 17)]
    c = const[0][1]
    period0, n, clock, cal_time, cal_temp = c[:5]
    # a calibration kept where its readings are; its time and temperature may be unknown
    has_cal = c[5] != -32768
    has_hg_cal = len(c) >= 23 and c[17] != -32768
    acc = next(g for g in streams[KIND_DATA]["groups"] if g["unit"] == "g")
    gyro = next(g for g in streams[KIND_DATA]["groups"] if g["unit"] == "dps")
    full = lambda g: round(_nano(g) * 32768 / 1e9)  # noqa: E731
    hgg = streams.get(KIND_HG, {}).get("groups", [None])[0] if KIND_HG in streams else None
    hg = None if hgg is None else dict(
        range=hgg["range"], step_ng=_nano(hgg), full=full(hgg),
        cal_range=groups["HG_CAL"]["range"] if "HG_CAL" in groups else 0,
        cal=tuple(c[17:23]) if has_hg_cal else (0,) * 6)
    head = dict(format=f["mark"], session=f["session"], belka=f["unit"], chip=f["chip"],
                fw="%d.%d.%d" % f["fw"], rate_hz=rate, n=n, clock=clock, period0=period0,
                time_us=f["start_us"], time_period=period0, tz_min=f["tz_q"] * 15,
                calibrated=has_cal, cal_temp=cal_temp if has_cal and cal_temp != -32768 else 0,
                cal_time=cal_time if has_cal and cal_time != NO_CAL_TIME else 0,
                groups=[g for s in f["streams"] for g in s["groups"]],
                acc_g=full(acc), gyro_dps=full(gyro),
                acc_cal=tuple(c[5:11]) if has_cal else (0,) * 6,
                gyro_zero=tuple(c[11:14]) if has_cal else (0,) * 3,
                # the record keeps 10 000 for 1; the tools, as the unit, 32 768
                gyro_scale=tuple(k * 32768 / 10000 for k in c[14:17]) if has_cal
                else (32768,) * 3,
                cal_range=(groups["ACC_CAL"]["range"], groups["GYRO_Z0"]["range"]),
                sensor=dict(id=0, name=f["name"], sheet="",
                            acc_channel=1 if acc["name"] == "ACC_HG" else 0,
                            acc_range=acc["range"], acc_step_ng=_nano(acc),
                            gyro_range=gyro["range"], gyro_step_ndps=_nano(gyro), sensor_hz=0),
                hg=hg, place="", units={})
    rows = table_rows(f["table"]) if f["table"] else []
    head["units"], place = table_units(rows)
    head["place"] = place.get(head["belka"], "")
    end = f["end"]
    if end is not None:
        end = dict(why=end["why"], why_text=END_WHY.get(end["why"], str(end["why"])),
                   steps=end["fast_steps"], blocks=end["blocks"], dropped=end["dropped"])
    info = [(k, dict(offset_ns=v[0], signal_dbm=None if v[1] == NO_SIGNAL else v[1],
                     povodok=None if v[2] >> 4 == 0xF else v[2] >> 4, syncs=v[2] & 0xF))
            for k, v in f["steps"].get(KIND_INFO, [])]
    return dict(head=head, table=f["table"] if f["table"] else None, rows=rows,
                data=f["steps"][KIND_DATA], hg=f["steps"].get(KIND_HG, []), info=info,
                slow=f["steps"].get(KIND_SLOW, []), end=end, gaps=gaps, bad=bad,
                foreign=foreign, indexes=f["indexes"])


def table_rows(text):
    """The table's lines as CSV rows, semicolons parting the fields (RECORD.md)."""
    return list(csv.reader(io.StringIO(text), delimiter=";")) if text else []


def table_units(rows):
    """The session's units from the set's table, each one's kind by its letter in the column
    `kind`, B where none; and each one's place (RECORD.md, The set's table)."""
    letters = {v: k for k, v in KINDS.items()}
    cols, units, place = None, {}, {}
    for r in rows:
        if r[:1] == ["belka"]:
            cols = r
        elif cols and r and r[0].isdigit():
            row = dict(zip(cols, r))
            units[int(r[0])] = letters.get(row.get("kind", "B"), 0)
            place[int(r[0])] = row.get("place", "")
    return units, place


# --- the steps on the set's grid ---------------------------------------------------------------

def steps_a_period(head):
    """How many steps fall in one period at the record's rate: 1 at 50 Hz, 640 at 32 kHz."""
    return max(1, round(head["rate_hz"] * PERIOD_S))


def grid_index(head, k):
    """Step k on the set's grid: the steps since period 0 (PRINCIPLE.md, The clock loop) — step 0
    at the first step of its period, PERIOD0."""
    return head["period0"] * steps_a_period(head) + k


def steps(session):
    """Every step as (grid index, step number, raw six); a lost step as MISSING."""
    head = session["head"]
    for k, raw in session["data"]:
        yield grid_index(head, k), k, raw


def hg_steps(session):
    """Every high-g step as (grid index, its x, y, z); a lost one as HG_MISSING."""
    head = session["head"]
    for k, raw in session["hg"]:
        yield grid_index(head, k), raw


def info_of(session):
    """Each step's information by its grid index."""
    head = session["head"]
    return {grid_index(head, k): e for k, e in session["info"]}


def calibrated(head):
    """A calibration kept: a record's head says so by its readings, its time perhaps unknown; a
    head the live view or a C3D file gave, by the calibration's time."""
    return head.get("calibrated", bool(head.get("cal_time")))


def calibration(head):
    """From the head's raw readings: the accelerometer's zero and its raw units a g, each axis;
    the gyro's zero and scale. None where the record carries no calibration. Made in other ranges
    than the session's, the readings are taken by the nominal steps: times the calibration's
    range over the session's (RECORD.md)."""
    if not calibrated(head):
        return None
    sn = head.get("sensor") or {}
    ka, kg = (cal / (sn.get(key) or own) if cal else 1.0 for cal, key, own in
              ((head.get("cal_range", (0, 0))[0], "acc_range", head["acc_g"]),
               (head.get("cal_range", (0, 0))[1], "gyro_range", head["gyro_dps"])))
    c = [v * ka for v in head["acc_cal"]]
    zero = [(c[2 * i] + c[2 * i + 1]) / 2 for i in range(3)]
    per_g = [(c[2 * i] - c[2 * i + 1]) / 2 or 1.0 for i in range(3)]
    return dict(acc_zero=zero, acc_per_g=per_g, gyro_zero=[v * kg for v in head["gyro_zero"]],
                gyro_scale=[s / 32768 or 1.0 for s in head["gyro_scale"]])


def convert(head, raw, cal=None):
    """Six raw i16 into g and °/s: by the ranges, and by the calibration where there is one; a sum
    of N is stored as its mean, so N changes nothing here (APP.md, The conversion)."""
    acc = head["acc_g"] / 32768
    gyro = head["gyro_dps"] / 32768
    sn = head.get("sensor")
    if sn and sn["acc_step_ng"] and sn["gyro_step_ndps"]:
        acc = sn["acc_step_ng"] * 1e-9          # the sheet's own step, where the head gives it
        gyro = sn["gyro_step_ndps"] * 1e-9
    if cal is None:
        return [v * acc for v in raw[:3]] + [v * gyro for v in raw[3:]]
    a = [(raw[i] - cal["acc_zero"][i]) / cal["acc_per_g"][i] for i in range(3)]
    g = [(raw[3 + i] - cal["gyro_zero"][i]) * gyro / cal["gyro_scale"][i] for i in range(3)]
    return a + g


def hg_calibration(head):
    """The high-g channel's zero and raw units a g, each axis, from its six readings; None where
    the record keeps no high-g channel or no calibration. Made at another range, by the nominal
    steps."""
    hg = head.get("hg")
    if not hg or not calibrated(head) or not any(hg["cal"]):
        return None
    k = hg["cal_range"] / hg["range"] if hg["cal_range"] and hg["range"] else 1.0
    c = [v * k for v in hg["cal"]]
    return dict(zero=[(c[2 * i] + c[2 * i + 1]) / 2 for i in range(3)],
                per_g=[(c[2 * i] - c[2 * i + 1]) / 2 or 1.0 for i in range(3)])


def hg_convert(head, raw, cal=None):
    """The high-g channel's three i16 into g: by its step, or by its calibration."""
    if cal is None:
        step = head["hg"]["step_ng"] * 1e-9 if head["hg"]["step_ng"] else head["hg"]["full"] / 32768
        return [v * step for v in raw]
    return [(raw[i] - cal["zero"][i]) / cal["per_g"][i] for i in range(3)]


def _f32(x):
    return struct.unpack("<f", struct.pack("<f", x))[0]


def live_gain(head, high_g=False):
    """The calibration as a zero and a gain an axis, float32 as the Belka keeps them
    (firmware/common/cal.c, cal_gain_init): a step put into the sensor's own steps as an ideal
    sensor would give it — the live view's, sent raw or turned into a quaternion (PRINCIPLE.md, The
    LIVE). high_g: the accelerometer's three the high-g channel's, by its own calibration and
    step, for the live view's codes 3 and 6. No calibration: zeros and ones."""
    zero, gain = [0.0] * 6, [1.0] * 6
    cal = calibration(head)
    if cal is None:
        return zero, gain
    step_g = ((head.get("sensor") or {}).get("acc_step_ng") or 0) * 1e-9
    acc_zero, acc_per_g = cal["acc_zero"], cal["acc_per_g"]
    if high_g:
        hcal = hg_calibration(head)
        step_g = head["hg"]["step_ng"] * 1e-9
        acc_zero, acc_per_g = (hcal["zero"], hcal["per_g"]) if hcal else ([0.0] * 3, None)
    for i in range(3):
        if acc_per_g is not None:
            zero[i] = _f32(acc_zero[i])
            gain[i] = _f32(1.0 / (acc_per_g[i] * step_g)) if step_g > 0 else 1.0
        zero[3 + i] = _f32(cal["gyro_zero"][i])
        gain[3 + i] = _f32(1.0 / cal["gyro_scale"][i])
    return zero, gain


def live_step(gain, raw):
    """A step calibrated as the Belka sends it in the live view (firmware/common/cal.c,
    cal_gain_step): float32 throughout, rounded half up, held within ±32 767; a step lost kept."""
    if tuple(raw) == MISSING:
        return tuple(raw)
    zero, g = gain
    out = []
    for i in range(6):
        y = math.floor(_f32(_f32(_f32(raw[i] - zero[i]) * g[i]) + 0.5))
        out.append(max(-32767, min(32767, y)))
    return tuple(out)


def to_csv(session, out, calibrated=True):
    """One row a step: its grid index, its own period, its time in seconds from period 0 and as UTC
    microseconds where the head knows the time, the six values in g and °/s, the high-g channel's
    three in g where the record keeps it, the step's offset, signal, Povodok and SYNCs, and
    `lost`: 1 for a step the unit never had, its values zeros, never a reading, so that the rows
    run evenly and the gap shows (APP.md, The export). A block skipped for its CRC has no rows:
    the gap is in the grid index."""
    head = session["head"]
    cal = calibration(head) if calibrated else None
    hcal = hg_calibration(head) if calibrated else None
    hg = dict(hg_steps(session)) if head.get("hg") else None
    rate = head["rate_hz"]
    info = info_of(session)
    out.write("step,period,t_s,utc_us,ax_g,ay_g,az_g,gx_dps,gy_dps,gz_dps,"
              + ("hx_g,hy_g,hz_g," if hg is not None else "") +
              "offset_ns,sync_dbm,povodok,syncs,lost\n")
    spp = steps_a_period(head)
    for g, k, raw in steps(session):
        lost = tuple(raw) == MISSING
        v = (0.0,) * 6 if lost else convert(head, raw, cal)
        utc = round(head["time_us"] + k / rate * 1e6) if head["time_us"] else ""
        e = info.get(g, {})
        values = [f"{x:.6f}" for x in v[:3]] + [f"{x:.4f}" for x in v[3:]]
        if hg is not None:
            hv = hg.get(g, HG_MISSING)
            values += [f"{x:.6f}" for x in ((0.0,) * 3 if tuple(hv) == HG_MISSING
                                            else hg_convert(head, hv, hcal))]
        offset = e.get("offset_ns", "")
        row = [g, g // spp, f"{g / rate:.6f}", utc] + values + \
              ["" if lost else offset, "" if e.get("signal_dbm") is None else e["signal_dbm"],
               "" if e.get("povodok") is None else e["povodok"], e.get("syncs", ""), int(lost)]
        out.write(",".join(str(x) for x in row) + "\n")


def describe(session):
    h = session["head"]
    groups = ", ".join(f"{g['name']} ({g['unit'] or '-'}, ±{g['range']})" if g["range"] else
                       g["name"] for g in h["groups"])
    lines = [f"session {h['session']}, Belka {h['belka']}, chip {h['chip']:016x}, firmware "
             f"{h['fw']}, {h['format']}",
             f"  {h['rate_hz']} Hz into memory, N {h['n']}, the clock "
             f"{CLOCKS.get(h['clock'], h['clock'])}, the sensor {h['sensor']['name'] or '?'}",
             f"  groups: {groups}",
             f"  step 0 at period {h['period0']}, time {h['time_us'] or 'unknown'} µs, zone "
             f"{h['tz_min']:+d} min",
             "  calibration " + ("none" if not h["calibrated"] else
                                 f"at {h['cal_time'] or 'an unknown time'}") +
             f"; place '{h['place']}'",
             f"  table: {len(session['rows'])} rows" if session["table"] is not None
             else "  table: none",
             f"  {len(session['data'])} steps, {len(session['hg'])} high-g steps, "
             f"{len(session['slow'])} seconds of the temperature and the cell, "
             f"{session['indexes']} index blocks, {len(session['gaps'])} blocks missing, "
             f"{session['bad']} with a bad CRC, {session['foreign']} of another session"]
    e = session["end"]
    lines.append(f"  end: {e['why_text']}, {e['steps']} steps, {e['blocks']} blocks, "
                 f"{e['dropped']} dropped" if e else "  end: none, cut off")
    return "\n".join(lines)


def main(argv):
    if len(argv) not in (2, 3):
        print(__doc__)
        return 2
    session = read(open(argv[1], "rb").read())
    if len(argv) == 2:
        print(describe(session))
        if session["table"]:
            print(session["table"].rstrip())
        return 0
    with open(argv[2], "w", encoding="utf-8", newline="") as f:
        to_csv(session, f)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
