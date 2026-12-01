# tierra-gui

A GTK 4 and libadwaita program for watching a Tierra run: live, from a
recording, or from the genebank of a finished run. It only observes.
Everything it shows comes from the simulator's observer interface
(`docs/observer.md`) or, for a finished run, from `arg` and `tierra.log`.
Phase 5 of `docs/modernization-plan.md` set its scope.

## Building

Meson builds it when GTK 4.14 or later and libadwaita 1.5 or later are
installed (`-Dgui=auto`, the default; `enabled` makes them required,
`disabled` skips it). It is `build/<dir>/gui/tierra-gui`.

## Running

```
tierra si --observe &                 # a simulator to watch
tierra-gui --connect                  # the only socket in $XDG_RUNTIME_DIR/tierra/
tierra-gui --connect /path/to.sock

tierra-gui --new R0-a [--seed N]      # start a new run and watch it

tierra-observe --record run.rec       # record a run (genomes included)
tierra-gui run.rec                    # replay it

tierra-gui path/to/run/gb             # the genebank of a finished run
```

The header bar also has buttons for each of these. For a genebank,
`tierra-gui` runs `arg` on copies of the archives in a temporary
directory, never in the run's directory. It looks for `arg` in
`$TIERRA_ARG`, next to itself, in the build tree (`../tierra/arg`), and on
the `PATH`.

## What it shows

- **Statistics** of the last report: instructions, generations, cells,
  genotypes, sizes, births and deaths, the most common genotype, and, when
  live, the speed of the simulator.
- **Soup map.** Every slot of the soup in a grid of about 3:2, coloured by
  genotype (a colour from the size and the label, the same in every run
  and view) or by genome size. Daughter memory is darker, free memory
  grey. Hovering over a slot shows its genotype and cell; clicking selects
  the genotype, and the soup map then dims every other one.
- **Population over time.** A heatmap of the population by genome size,
  time to the right, on a log scale: hosts and parasites show as bands at
  their sizes. For a genebank, it shows the archived genotypes by origin
  time and size instead, weighted by their largest population.
- **Genotypes.** A table of the genotypes in the soup, sortable by
  population, size, memory, origin and parent. Selecting one selects it
  everywhere.
- **Genome.** The selected genotype next to its parent, one instruction a
  line: `nop` templates in blue, their complement targets in orange, and
  in red the lines that have no counterpart in the other genome (a longest
  common subsequence of the two). A parasite's missing code shows red in
  the host column.
- **Controls**, for a live simulator: pause and resume, step one million
  instructions, save the soup, stop (the simulator saves and exits), and
  Parameters: the mutation, slicing, reaper and genebank variables read
  from the simulator, editable, plus any other `Name = value`; each change
  is logged in `tierra.log` and changes the run from then on. A recording
  has a timeline and a play button.
- **New run** (the + button, or `--new CASE`) starts a simulator on one of
  the reference setups (`si0` with the 80-instruction ancestor, `si1`,
  `si2`, `si3`, `si8`) with a seed of your choice, in its own directory
  under `runs/live/`, until it is stopped, and watches it. Closing the
  window stops a simulator the window started. With more than one soup
  (`--soups N`), or with Ray's network ancestor (`--new net`), it starts a
  multi-soup run with `tierra-multi`, with the chosen migration and
  topology.
- **All soups**, for a multi-soup run (`--multi DIR/soups.list` or New
  run): every soup's map side by side, the cells of all soups on one time
  axis, and the migrants from soup (row) to soup (column) in the last
  interval. Clicking a soup's map shows that soup in the other views;
  Stop ends every soup at the same epoch, Save saves them all.

A recording holds the genomes `tierra-observe --record` could get while
the run went on. A genome only on disk is not available, live or recorded.

## Testing without a display

```
gtk4-broadwayd :7 &
GDK_BACKEND=broadway BROADWAY_DISPLAY=:7 \
    tierra-gui run.rec --select 0063aac --screenshot shot.png
```

`--screenshot FILE` renders the window into a PNG once the data is in
(1.5 s for a recording, 3 s live) and quits. `--select SIZELABEL` selects
a genotype and opens the genome view. `--size WxH` sets the window size
(Broadway may cap it at its screen).

## Not yet

- A phylogeny view from the parent links in the genebank (plan, Phase 5,
  item 7).
- The soup map of a finished run, which would need the soup from its
  checkpoint.
