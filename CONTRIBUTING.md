<div align="center">

# Contributing

**How a change comes into NIC-Strelka.**

↑ [NIC-Strelka](README.md)

</div>

---

NIC-Strelka is a concept, and its pages are the design. This repository holds the latest version,
one commit; the work between versions goes on in a private repository, and each version replaces the
commit here. A change is welcome all the same: open an issue or a discussion with what you found, or
a pull request against `main` — it is read, taken into the work, and comes out with the next
version, credited in that version's commit.

## What helps most

What is open is listed in [`STATUS.md`](STATUS.md); what the firmware still lacks in
[`firmware/README.md`](firmware/README.md); what the application lacks in
[`app/README.md`](app/README.md). A board on a desk — Nordic's nRF54LM20 DK — is what the design
waits for most.

## The pages

- **One page owns each fact.** A change goes into the page that owns it; another page may repeat
  it, never contradict it.
- **A page states the design alone:** what is, not what was or what else was weighed. What was set
  aside and why goes into [`WHY.md`](WHY.md); what is not yet decided into
  [`STATUS.md`](STATUS.md), *What is open*.
- **Every fact cites its source:** the datasheet with its revision, the standard, the paper, a
  measurement, or a script in [`calc/`](calc/), whose output the page carries between its markers;
  and gives the figure as the source gives it.
- **The form:** English; the decimal point, a space between thousands and before the unit (3.2 V,
  12 000 mAh); lines of 100 characters at most outside tables and links; names as
  [`NAMES.md`](NAMES.md) has them.
- **Prices are rough,** only an idea of what a thing costs: a part's price beside the part, with
  where it comes from, and what a whole unit costs in the README once it is known; a price that
  decides a choice stays in the `WHY.md` that tells it. No stock: it changes faster than the pages.
- **The three READMEs go together:** a change to `README.md` is made in `README.cs.md` and
  `README.ru.md` too, in the same place.
- **Links hold:** relative links and `#anchors` keep working; a moved section takes its links with
  it.
- `python3 calc/check.py` holds the pages to this — the computed tables against the scripts, the
  widths, the links, the words the pages do not use — and runs in CI on every push.

## The code

- **The firmware's common code**, `firmware/common/`, is plain C and runs on the host:
  `python3 tools/test_firmware.py` builds it and holds it to the Python tools, byte for byte.
- **The Zephyr code** builds against nRF Connect SDK v3.4.0 and has run on no hardware;
  [`firmware/README.md`](firmware/README.md) says how it is built. A file that has not run says
  so in its head, and a change to it is built before it is sent. A change that has run on a board
  is the best news there is: say which board, and what you saw.
- **The tools**, `tools/`, have their tests beside them; **the application**, `app/`, its own,
  listed in [`app/README.md`](app/README.md).
- A change to the design and a change to the code go together: the page first, the code to it.

## Licence

By contributing you agree that your contribution is licensed as the repository is: the software
under the MIT licence ([`LICENSE`](LICENSE)); the hardware design, the pages and the pictures under
the CERN-OHL-P v2 ([`LICENSE-HW`](LICENSE-HW)).
