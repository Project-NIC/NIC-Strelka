"""The record tool on a record made here, as RECORD.md has it: Strelka's profile of MUF written by
NIC-SDK's writer and read back through Strelka's glue and NIC-SDK's reader — the head, the groups
and the constants, the set's table with the session's units, the steps on the grid at 100 Hz and at
32 kHz, a step lost, the information stream, a block with a bad CRC skipped and a missing block
counted, the end, the head's blocks after it, another session's blocks left in the room, and the
conversion by the steps and by the six positions' calibration."""

import io
import os
import struct
import sys
import zlib

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import strelka_record as rec  # noqa: E402

TABLE = ("kind;horse\nname;Bára\nnote;\"Od jara kulhá vpravo vpředu.\nKlusána na kruhu.\"\n"
         "belka;chip;code;place;kind\n3;1122334455667788;HD;hlava, nánosník;B\n"
         "2;0123456789ABCDF0;WI;kohoutek;K\n")
ACC_STEP, GYRO_STEP = 488281, 61035156  # an ICM's at ±16 g and ±2 000 °/s: the range / 32 768
HG = (320, 10417000)
CAL = dict(acc=(16384, -16384, 16384, -16384, 16384 + 100, -16384 + 100), gyro_zero=(0, 0, 100),
           gyro_scale=(32768, 32768, 16384), hg=(96, -96, 96, -96, 100, -92))


def make_session(session=7, belka=3, steps=130, rate_hz=100, first_period=1000, time_us=0,
                 cal=False, table=TABLE, lose=(), bad=None, drop=None, hg=False, closed=True):
    """A session of `steps` steps, m = k mod 300: ax = m, ay = -m, az = 16384 (8 g at ±16 g),
    gx = 0, gy = 100 m, gz = 100 - 100 m, and with hg the high-g channel's (m, 2m, 96) — composed
    by strelka_record.compose, as the Belka composes it; the numbered block `bad` spoilt, the
    numbered block `drop` left out; closed, the head's blocks after the end as the card's
    writer puts them."""
    p = rec.profile(session, belka, 0x1122334455667788, fw=(0, 5, 0), rate_hz=rate_hz, n=10,
                    first_period=first_period, time_us=time_us, tz_min=120,
                    sensor="LSM6DSV320X" if hg else "ICM-42686-P", cal_temp=2550,
                    cal_time=1_760_000_000 if cal else 0, acc=(16, ACC_STEP),
                    gyro=(2000, GYRO_STEP), hg=HG if hg else None, cal=CAL if cal else None)

    def step_of(k):
        m = k % 300                         # the values kept within 16 bits for long records
        return rec.MISSING if k in lose else (m, -m, 16384, 0, 100 * m, 100 - 100 * m)

    blocks = rec.compose(p, table, steps, step_of,
                         lambda k: (k % 7 - 3, -60 - k % 5, k % 4, 1 + k % 4),
                         hg_of=lambda k: rec.HG_MISSING if k in lose else
                         (k % 300, 2 * (k % 300), 96), temp_centi=2512, cell_mv=3290)
    heads = rec.heads_of(blocks)
    body = blocks[len(heads):]
    if bad is not None:
        body[bad] = body[bad][:100] + bytes([body[bad][100] ^ 0xFF]) + body[bad][101:]
    if drop is not None:
        del body[drop]
    return b"".join(heads + body + (heads if closed else []))


def test_round_trip():
    s = rec.read(make_session(time_us=1_760_000_000_000_000))
    h = s["head"]
    assert h["session"] == 7 and h["belka"] == 3 and h["fw"] == "0.5.0" and h["format"] == "MUFS"
    assert h["rate_hz"] == 100 and h["n"] == 10 and h["acc_g"] == 16 and h["gyro_dps"] == 2000
    assert h["place"] == "hlava, nánosník" and h["tz_min"] == 120 and h["hg"] is None
    assert h["units"] == {3: 0, 2: 1}                  # the session's units from the set's table
    assert h["period0"] == 1000 and h["time_us"] == 1_760_000_000_000_000 and not h["calibrated"]
    assert s["table"] == TABLE and \
        s["rows"][2] == ["note", "Od jara kulhá vpravo vpředu.\nKlusána na kruhu."]
    assert s["rows"][5] == ["2", "0123456789ABCDF0", "WI", "kohoutek", "K"]
    assert len(s["data"]) == 130 and len(s["info"]) == 130 and s["slow"][1] == (1, (2512, 3290))
    assert s["gaps"] == [] and s["bad"] == 0 and s["foreign"] == 0 and s["indexes"] == 1
    assert s["end"]["why_text"] == "the SYNC's state said stop" and s["end"]["steps"] == 130
    # the steps as MUF keeps them: 488 281 ng is 4 883 × 10⁻⁷ g, rounded to 16 bits
    acc, gyro = h["sensor"]["acc_step_ng"] * 1e-9, h["sensor"]["gyro_step_ndps"] * 1e-9
    assert h["sensor"]["acc_step_ng"] == 488300 and h["sensor"]["gyro_step_ndps"] == 61040000
    out = io.StringIO()
    rec.to_csv(s, out)
    rows = out.getvalue().strip().split("\n")
    assert len(rows) == 1 + 130, len(rows)
    k, period, t, utc, ax, ay, az, gx, gy, gz, off, dbm, pov, syncs, lost = rows[1 + 3].split(",")
    assert k == str(1000 * 2 + 3) and period == "1001" and t == f"{(2003) / 100:.6f}"
    assert utc == str(1_760_000_000_000_000 + 3 * 10_000)
    assert abs(float(ax) - 3 * acc) < 1e-6 and abs(float(az) - 16384 * acc) < 1e-5
    assert abs(float(gy) - 300 * gyro) < 1e-3
    assert off == str(3 % 7 - 3) and dbm == str(-60 - 3 % 5) and pov == "3" and syncs == "4" and \
        lost == "0"
    print("ok the round trip, the table, the grid and the information stream")


def test_lost_and_bad():
    # the numbered blocks: 0 the table, 1 the constants, 2 to 4 data, 5 information, 6 data, ...
    s = rec.read(make_session(lose=(5, 6), bad=3, drop=5))
    assert s["bad"] == 1 and s["gaps"] == [3, 5], (s["bad"], s["gaps"])
    assert sum(1 for g, k, raw in rec.steps(s) if tuple(raw) == rec.MISSING) == 2
    out = io.StringIO()
    rec.to_csv(s, out)
    rows = out.getvalue().strip().split("\n")
    # 130 steps less the data block skipped for its CRC; the two lost kept, zeros and `lost` 1;
    # the dropped block was the information of steps 0 to 119: their offsets empty
    assert len(rows) == 1 + 130 - 40, len(rows)
    lost = [r.split(",") for r in rows[1:] if r.endswith(",1")]
    assert len(lost) == 2 and all(float(x) == 0 for x in lost[0][4:10]), lost
    assert rows[1].split(",")[10] == "" and rows[-1].split(",")[10] == str(129 % 7 - 3)
    print("ok a step lost, a bad block skipped, a missing block counted")


def test_raw_rate_places():
    s = rec.read(make_session(steps=1300, rate_hz=32000, first_period=5))
    h = s["head"]
    assert rec.steps_a_period(h) == 640 and rec.grid_index(h, 680) == 6 * 640 + 40
    assert len(s["info"]) == 1300 and len(s["slow"]) == 1
    out = io.StringIO()
    rec.to_csv(s, out)
    row = out.getvalue().split("\n")[1 + 680].split(",")
    assert row[0] == str(6 * 640 + 40) and row[1] == "6"
    print("ok the places in a period at 32 kHz")


def test_calibration():
    s = rec.read(make_session(cal=True, steps=40))
    cal = rec.calibration(s["head"])
    assert cal["acc_zero"] == [0, 0, 100] and cal["acc_per_g"] == [16384, 16384, 16384]
    assert cal["gyro_scale"][2] == 0.5 and cal["gyro_zero"][2] == 100
    assert s["head"]["cal_time"] == 1_760_000_000 and s["head"]["cal_temp"] == 2550
    gyro = s["head"]["sensor"]["gyro_step_ndps"] * 1e-9
    v = rec.convert(s["head"], (16384, 0, 16484, 0, 0, 100 + 328), cal)
    assert abs(v[0] - 1.0) < 1e-9 and abs(v[2] - 1.0) < 1e-9
    assert abs(v[5] - 328 * gyro / 0.5) < 1e-6
    assert abs(rec.convert(s["head"], (16384, 0, 0, 0, 0, 328))[0] - 16384 * 4883e-7) < 1e-9
    # made at ±8 g and ±1000 °/s, the session at ±16 g and ±2000 °/s: the readings by the
    # nominal steps, half
    other = dict(s["head"], cal_range=(8, 1000))
    cal = rec.calibration(other)
    assert cal["acc_per_g"] == [8192, 8192, 8192] and cal["gyro_zero"][2] == 50
    print("ok the conversion by the ranges and by the calibration, made in other ranges too")


def test_head():
    """The head byte by byte where it matters (MUF.md, A.1; RECORD.md): the mark, the session,
    the Belka, the time source, step 0's time moved from the phone's period, the zone in quarter
    hours, the sensor's name, the streams; the groups and the constants read back whole — the
    hoof's LSM6DSV320X with its high-g channel — and the conversion by the sheet's own step:
    30 720 steps at ±320 g are 320 g."""
    p = rec.profile(1, 2, 3, fw=(0, 9, 0), rate_hz=200, n=1, clock=1, first_period=8, time_us=5,
                    time_period=6, tz_min=-90, sensor="LSM6DSV320X", cal_temp=2400, cal_time=7,
                    acc=(16, 488000), gyro=(4000, 140000000), hg=(320, 10417000),
                    cal=dict(acc=(0,) * 6, gyro_zero=(0,) * 3, gyro_scale=(32768,) * 3,
                             hg=(96, -96, 97, -95, 98, -94)))
    blocks = rec.compose(p, None, 1, lambda k: (0,) * 6, lambda k: (0, None, None, 0))
    head = blocks[0]
    assert head[0:6] == b"MUFS\x01\x01" and head[6:8] == (1).to_bytes(2, "little")
    assert head[8] == 2 and head[9:17] == (3).to_bytes(8, "little") and head[17:20] == b"\0\x09\0"
    assert head[22] == 2 and head[23] == 2 and struct.unpack_from("<Q", head, 24)[0] == 5 + 40000
    assert head[32] == 256 - 6 and head[33:44] == b"LSM6DSV320X" and head[44:49] == bytes(5)
    assert [head[64 + 8 * i] for i in range(5)] == [0x10, 0x11, 0x05, 0x12, 0x06]
    assert struct.unpack_from("<I", head, 65)[0] == 200000 and head[69:71] == bytes([40, 12])
    s = rec.read(b"".join(blocks))
    h = s["head"]
    assert h["tz_min"] == -90 and h["clock"] == 1 and h["sensor"]["name"] == "LSM6DSV320X"
    assert [g["name"] for g in h["groups"]] == [
        "ACC", "GYRO", "ACC_HG", "OFFSET", "SIGNAL", "RADIO", "TEMP", "CELL", "PERIOD0", "N",
        "CLOCK", "CAL_TIME", "CAL_TEMP", "ACC_CAL", "GYRO_Z0", "GYRO_K", "HG_CAL"]
    assert h["hg"] == dict(range=320, step_ng=10417000, full=341, cal_range=320,
                           cal=(96, -96, 97, -95, 98, -94))
    assert h["cal_range"] == (16, 4000) and h["sensor"]["acc_channel"] == 0
    assert h["period0"] == 8 and h["cal_time"] == 7 and h["cal_temp"] == 2400
    assert s["info"] == [(0, dict(offset_ns=0, signal_dbm=None, povodok=None, syncs=0))]
    assert abs(rec.hg_convert(h, (30720, 0, 0))[0] - 320.01) < 0.01
    cal = rec.hg_calibration(h)
    assert cal["zero"] == [0, 1, 2] and cal["per_g"] == [96, 96, 96]
    # the high-g channel alone, in the data stream: its accelerometer named ACC_HG
    p = rec.profile(1, 2, 3, acc=(320, 10417000), gyro=(4000, 140000000), high_g=True)
    alone = rec.read(b"".join(rec.compose(p, None, 1, lambda k: (0,) * 6,
                                          lambda k: (0, None, None, 0))))["head"]
    assert alone["sensor"]["acc_channel"] == 1 and alone["acc_g"] == 341 and alone["hg"] is None
    # another profile's mark: not Strelka's record
    other = bytearray(head)
    other[3] = ord("X")
    other[508:] = zlib.crc32(bytes(other[:508])).to_bytes(4, "little")
    try:
        rec.read(bytes(other) + b"".join(blocks[1:]))
        raise AssertionError("another profile read")
    except ValueError:
        pass
    print("ok the head: the mark, the time moved to step 0, the zone in quarter hours, the "
          "streams, the groups and the constants")


def test_high_g():
    """The hoof's both channels: the high-g stream's blocks of 80 steps beside the data's; their
    steps on the data's grid, lost ones lost; the CSV with the high-g channel by its step, or by
    its calibration."""
    s = rec.read(make_session(steps=130, hg=True, lose=(5,)))
    assert len(s["hg"]) == 130 and s["gaps"] == [] and s["end"]["steps"] == 130
    grid = dict(rec.hg_steps(s))
    data = {g: raw for g, k, raw in rec.steps(s)}
    assert sorted(grid) == sorted(data) and grid[2000 + 7] == (7, 14, 96)
    assert grid[2000 + 5] == rec.HG_MISSING and grid[2000 + 125] == (125, 250, 96)
    out = io.StringIO()
    rec.to_csv(s, out)
    rows = out.getvalue().strip().split("\n")
    assert rows[0].split(",")[10:13] == ["hx_g", "hy_g", "hz_g"]
    hx = float(rows[1 + 7].split(",")[10])
    assert abs(hx - 7 * 10417000e-9) < 1e-6
    c = rec.read(make_session(steps=40, hg=True, cal=True))
    out = io.StringIO()
    rec.to_csv(c, out)
    hz = float(out.getvalue().strip().split("\n")[1].split(",")[12])
    assert abs(hz - (96 - 4) / 96) < 1e-6, hz             # (raw − zero) / its g, zero 4, 96 a g
    print("ok the high-g stream beside the data, on the grid, in the CSV")


def test_end_cut_off():
    data = make_session(steps=40, closed=False)
    s = rec.read(data[:-rec.BLOCK])
    assert s["end"] is None and len(s["data"]) == 40
    print("ok a file without its end")


def test_room_left_by_a_power_cut():
    """A file cut off in the room it took at its start: after its own blocks, another session's
    whole blocks with their CRCs right, its head's blocks among them, then zeros. The glue makes
    the other session's zeros before NIC-SDK's reader sees them (RECORD.md, The file)."""
    own = make_session(session=7, steps=130, closed=False)[:-2 * rec.BLOCK]   # no index, no end
    old = make_session(session=5, steps=200)
    room = own + old[4 * rec.BLOCK:] + bytes(8 * rec.BLOCK)        # an earlier file's, then none
    s = rec.read(room)
    whole = rec.read(make_session(session=7, steps=130))
    assert s["end"] is None and s["head"]["session"] == 7
    assert len(s["data"]) == len(whole["data"]) and len(s["info"]) == len(whole["info"])
    assert s["gaps"] == [] and s["foreign"] == len(old) // rec.BLOCK - 4 and s["bad"] == 0, \
        (s["foreign"], s["bad"])
    print("ok the room after a power cut: another session's blocks put aside")


if __name__ == "__main__":
    test_round_trip()
    test_lost_and_bad()
    test_raw_rate_places()
    test_calibration()
    test_head()
    test_high_g()
    test_end_cut_off()
    test_room_left_by_a_power_cut()
    print("RECORD OK")
