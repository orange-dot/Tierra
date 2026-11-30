# Sound

Phase 8 of `docs/modernization-plan.md`. Two paths make a Tierra run
audible:

- **V6.02's audio server** (`-Dtieaudio=true`): at every birth and death,
  `tierra` sends `size N;pop M;` to one TCP client; `tieaudcl` turns the
  events into tones through ALSA (`TIEAUDCL_DEVICE` picks the device), and
  `tie2pd` forwards them to Pure Data. The same events reach observers as
  `SIZEPOP` frames (`docs/observer.md`).
- **`tierra-midi`**, a bridge from the observer interface to an ALSA MIDI
  port, meant for tonewheel91's Mamut Analog line. It speaks MIDI only and
  links no tonewheel91 code.

## tierra-midi: a first proposal

The mapping below is a first proposal, made on 2026-11-30 at the user's
request, to be judged by ear and changed. It reads the simulator once per
poll (every 100,000 instructions, at most ten times a second) and uses
only what the observer sends: the population of every size class
(`SIZEPOP`, which needs the genebank on) and the report statistics
(`STATS`).

| Source | MIDI | Notes |
| --- | --- | --- |
| Host size H: the size class with the most cells | one held note | 12 semitones per doubling of H, C3 (48) at H = 80: hosts of 80 sound at C3, parasites of about 45 near D2. When the note changes, the new one starts before the old one stops |
| The rest of that semitone | pitch bend | within the ±2 semitone range |
| Fullness: cells × mean size / soup size | note velocity, M3 | |
| Activity: births and deaths since the last poll, per cell | channel pressure, M4 | |
| Parasite share: cells smaller than ¾ H | mod wheel, M1 | |
| Diversity: size classes alive, 60 = full | M2 | |
| Takeover: the most common genotype changes | M5 | jumps to 127, then decays by 15 % a poll |

M1-M5 are the five Mamut macros: CC16-20 for `patchlab` (default),
CC109-113 for the MA3 hosted renderer (`--profile ma3`). Values are sent
only when they change. On exit, the held note is released and CC123 (all
notes off) is sent.

### Running

```
tierra si --observe &                        # a soup with the genebank on
patchlab -d hw:CARD=... -m <port> --patch Tepih   # in tonewheel91
tierra-midi -o <client:port>                 # or connect with aconnect
tierra-midi --dry-run                        # print the events instead
```

`tierra-midi` creates the sequencer port `tierra-midi`; `-o` connects it,
`-c N` sets the MIDI channel (default 1), `-s`/`-p` choose the simulator
as for `tierra-observe`.

### Checked

- `--dry-run` on R0-long: the held note moves between C3 (hosts at 80)
  and D2 (parasites at about 45) as dominance shifts; the macros follow.
- Through the ALSA sequencer to the `Midi Through` port, read back with
  `aseqdump`: notes, controllers, bend and pressure arrive.
- `SIGTERM` with the simulator paused: the bridge releases its note and
  sends CC123 at once.

It has not been listened to: that is the user's verdict.

## Not yet

- The deterministic twin: a recorded event log rendered through
  `render_midi -I mamutanalog`, when evidence is needed (plan, Order).
- Mapping other observer data (genotype counts over time, the soup map).
