"""A unit's boot log read (FIRMWARE.md, The boot log): NIC-SDK's records of 64 B, from 64/26's
answers in any order, printed as the lines a Belka's BOOT.LOG holds — a start a line, the oldest
first. The record and its line are NIC-SDK's tools/bootlog.py; here are Strelka's names, the
same as firmware/common/bootnames.c's. Plain Python.

    python3 tools/strelka_bootlog.py records.bin            # a Belka's or Kryska's
    python3 tools/strelka_bootlog.py --povodok records.bin  # Povodok's steps and state named

    import strelka_bootlog as bl
    print(bl.text(open("records.bin", "rb").read()), end="")
"""

import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# NIC-SDK checked out beside NIC-Strelka, or where NIC_SDK says
sys.path.insert(0, os.path.join(os.environ.get("NIC_SDK", os.path.join(os.path.dirname(ROOT),
                                                                      "NIC-SDK")), "tools"))
import bootlog  # noqa: E402

BYTES = bootlog.BYTES

# RESET.RESETREAS, bits 0-14 (nRF54LM20A datasheet v1.0, 5.8.11.1)
RESET = ["pin", "watchdog0", "watchdog1", "ctrlap_soft", "ctrlap_hard", "ctrlap_pin", "soft",
         "lockup", "system_off", "lpcomp", "debug", "grtc", "nfc", "tamper", "vbus", ""]
# the nPM1300's RSTCAUSE, bits 0-6, its fields' own names (nPM1300 PS v1.1, 7.8.1.4)
PMIC = ["shipmodeexit", "bootmonitortimeout", "watchdogtimeout", "longpresstimeout",
        "thermalshutdown", "vsyslow", "swreset", ""]
FATAL = ["cpu_exception", "spurious_irq", "stack_chk_fail", "kernel_oops", "kernel_panic"]
STEPS_BELKA = ["pmic", "settings", "gauge", "power", "link", "clock", "sensor", "card", "fs",
               "set_file", "usb_smp", "watchdog"]
STEPS_POVODOK = ["pmic", "settings", "gauge", "power", "link", "clock", "usb", "net", "ble", "smp",
                 "live", "watchdog"]
STATE_BELKA = ["recording", "recording_alone", "recording_searching", "paused", "waiting",
               "calibrating", "giving", "taking_firmware", "erasing"]
FAULT_BELKA = ["none", "no_card", "card_full", "write_failed", "fs_unreadable", "dropped",
               "sensor_silent", "clock_fallback", "cell_low", "charger", "pmic_silent",
               "no_calibration", "settings_refused"]
STATE_POVODOK = ["idle", "recording", "service", "recording+service"]

NAMES_BELKA = dict(reset=RESET, pmic=PMIC, step=STEPS_BELKA, fatal=FATAL, own=["state", "fault"],
                   own_word=[STATE_BELKA, FAULT_BELKA])
NAMES_POVODOK = dict(reset=RESET, pmic=PMIC, step=STEPS_POVODOK, fatal=FATAL, own=["state", ""],
                     own_word=[STATE_POVODOK, []])


def names(povodok=False):
    return NAMES_POVODOK if povodok else NAMES_BELKA


def line(record, povodok=False, running=False):
    """One record of 64 B as its line; None when its CRC fails."""
    b = bootlog.unpack(record)
    return None if b is None else bootlog.line(b, names(povodok), running)


def text(data, povodok=False):
    """Records one after another, in any order, as BOOT.LOG's text: the oldest first, a record
    whose CRC fails left out, the newest one's run not over."""
    return bootlog.text([data[i:i + BYTES] for i in range(0, len(data) - BYTES + 1, BYTES)],
                        names(povodok))


def main(argv):
    povodok = "--povodok" in argv
    for path in (a for a in argv[1:] if not a.startswith("--")):
        with open(path, "rb") as f:
            sys.stdout.write(text(f.read(), povodok))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
