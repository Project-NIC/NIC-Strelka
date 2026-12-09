# The tools

Plain Python 3, run from the repository's root. Each file's head says the same at length, with
the page it follows. The record's converters to CSV and C3D and the boot log's reader want no
package, only NIC-SDK; the set's file wants Python alone; the rest, installed by pip:

- `cbor2` for the live view saved, SMP, the simulator and the firmware's tests;
- `cryptography` for SMP, the simulator and the firmware's tests;
- `zcbor` 0.9.1, the SDK's version, for its C sources in the firmware's tests, and gcc;
- `c3d` for the C3D converter's test alone, a second reader to hold the files to;
- [NIC-SDK](https://github.com/Project-NIC/NIC-SDK), 0.5.2 or later, for the record and the boot
  log: checked out beside NIC-Strelka, or where the variable `NIC_SDK` says.

## The record and the files

| file | what it does | how it is run |
|---|---|---|
| [`strelka_record.py`](strelka_record.py) | a Belka's record read, written and exported to CSV | `python3 tools/strelka_record.py session.MUFS [out.csv]` |
| [`strelka_c3d.py`](strelka_c3d.py) | records to C3D, the gait laboratories' format | `python3 tools/strelka_c3d.py out.c3d S00007B01.MUFS …` |
| [`strelka_live.py`](strelka_live.py) | the live view saved on the phone, read, and exported to CSV or C3D | `python3 tools/strelka_live.py [--csv\|--c3d] file.live [out]` |
| [`strelka_bootlog.py`](strelka_bootlog.py) | a unit's boot log from 64/26's answers printed as `BOOT.LOG`'s lines, on NIC-SDK's `tools/bootlog.py` | `python3 tools/strelka_bootlog.py records.bin` |
| [`strelka_set.py`](strelka_set.py) | `STRELKA.SET` written, the set given to a Belka by its cable | `python3 tools/strelka_set.py <address> <channel> <key> <Belka> > STRELKA.SET` |
| [`strelka_images.py`](strelka_images.py) | the firmware's signed images gathered for the application | `python3 tools/strelka_images.py <folder> belka=<signed.bin> …` |

## The protocol and the simulator

| file | what it does | how it is run |
|---|---|---|
| [`smp.py`](smp.py) | SMP over TCP as Strelka speaks it, the lock first on every connection: a client for the tests | imported |
| [`live_view.py`](live_view.py) | the live view's message, built and read byte for byte as the firmware's | imported |
| [`strelka_cal.py`](strelka_cal.py) | the calibration from six faces as a Belka computes it, the reference its code is tested against | imported |
| [`povodok_sim.py`](povodok_sim.py) | Černuška: a Povodok and its set simulated, for the application to be written against | `python3 tools/povodok_sim.py` |
| [`world.py`](world.py) | the whole set emulated, the firmware's link logic period by period with the radio's losses | `python3 tools/world.py --belkas 63 --povodoks 4 --seconds 60` |

## The tests

| file | what it checks | how it is run |
|---|---|---|
| [`test_firmware.py`](test_firmware.py) | the firmware's `common/` compiled with gcc and run with every test of `firmware/tests/` | `python3 tools/test_firmware.py` |
| [`test_record.py`](test_record.py) | the record tool on a record made here | `python3 tools/test_record.py` |
| [`test_c3d.py`](test_c3d.py) | the C3D converter, read back by the `c3d` package | `python3 tools/test_c3d.py` |
| [`test_live.py`](test_live.py) | the live view saved, against the firmware's own tables | `python3 tools/test_live.py` |
| [`test_cal.py`](test_cal.py) | the calibration on a unit made up here | `python3 tools/test_cal.py` |
| [`test_povodok_sim.py`](test_povodok_sim.py) | the simulator driven as the application will drive it | `python3 tools/test_povodok_sim.py` |
