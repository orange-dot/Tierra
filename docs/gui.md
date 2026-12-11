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

Live, the frames of a round arrive one by one; the GUI gathers the
changes and shows them every 200 ms, and rebuilds the genotype table at
most once a second, so that it keeps up with several soups of 1,000,000
at full speed (step E7).

## What it shows

- **Statistics**, a row of tiles: instructions (with the generation and,
  live, the speed), cells (with births and deaths), genotypes, mean size
  and the most common genotype. Cells, genotypes and mean size have a
  sparkline of their history up to the instant shown. In a world W run a
  sixth tile, World, shows the rewarded set (A or B), the phase (or
  "static") and the rewarded tasks (with task pools, its tooltip shows
  the full bonuses left in each pool); with ecology E a seventh, CPUs per
  cell, shows their mean and the cells with 2, 3 and 4 or more CPUs, an
  eighth, with colonies, the colonies of two or more cells and their mean
  size, and, live, a ninth, Trials with a task (step E6); the tiles go in
  two rows.
- **Soup map.** Every slot of the soup in a grid of the shape of its space,
  so that it fills a wide window as well as a narrow one; coloured by
  genotype (a colour from the size and the label, the same in every run
  and view), by genome size, or, in a world W run, by tasks: each cell
  in the colour of the hardest task credited to it (NOT red through EQU
  violet, brighter with more tasks; with colonies, the colony's union),
  grey for none; or, with ecology E colonies, by colony: every colony of
  two or more cells in its own colour, other cells grey. Daughter memory
  is darker, free memory light. Hovering over a slot shows its genotype
  and cell, and in a world W run the tasks done and those that count,
  marking the ones not rewarded now, and the cell's colony (its serial,
  size and founder); clicking
  selects the genotype, and the soup map then dims every other one. The
  mouse wheel zooms about the pointer, until a slot is 32 px; dragging
  pans; a double click shows the whole soup again. When a slot is 8 px or
  more, each instruction is drawn inside its slot in its opcode's colour
  (`nop0` dark, `nop1` light), and hovering shows its mnemonic: live, the
  GUI asks for the slots in view (`REQ_SOUP`); a recording has them if it
  was made with `-w ... soup`. From 4 px, in a world W run, each CPU's
  instruction pointer is a white dot. Coloured by colony and zoomed 4x or
  more, the colony under the pointer is outlined in white, with a line
  from each member to its founder; from 4 px every colony cell is
  outlined. With ecology E artifacts, which belong to no cell (the soup
  map shows their memory as free), each artifact is filled in its layer's
  genotype colour, more opaque the more recently it was used (from the
  artifact whose last use is oldest to now), and hatched and outlined
  from 4 px. Hovering over one shows its serial, layer, address, size,
  uses, age and the time since its last use; clicking it, live, shows
  its code in the genome view. In a multi-soup run with an agora
  (`docs/agora-sketch.md`) the entries of its block, at the end of the
  soup, are filled in the colour of their origin soup and hatched the
  other way at any zoom; hovering shows the entry and its origin, and a
  click shows its code. With RAM (`docs/ram-sketch.md`, step A7; the
  simulator gives its place in `HELLO`) a dashed frame marks the block,
  on the soup map and on the All soups maps; hovering says "in RAM" for
  an artifact there and "RAM, free" for a free slot. Live, each `take` draws an arc from its
  source to its destination, blue from a living cell, orange from an
  artifact, grey from dead code, dashed for the sham, with a dot at the
  destination; it fades in two seconds (the GUI subscribes to the
  observer's events, `SUB_EVENTS`, once the simulator sends `EMAP`).
  Each `try` flashes a ring at the trying cell for a second, green when
  the code offered a task, white otherwise, dashed for the sham; a tile
  "Trials with a task" gives the share of the last ten seconds' trials
  that offered one.
- **Population over time.** A heatmap of the population by genome size,
  time to the right, on a log scale: hosts and parasites show as bands at
  their sizes. For a genebank, it shows the archived genotypes by origin
  time and size instead, weighted by their largest population. The divider
  between the soup map and the heatmap can be dragged. In a world W run a
  strip under the heatmap shows the share of live cells credited with
  each task over time; rows not rewarded at the time are dimmed, so the
  phase changes show.
- **Genotypes.** A table of the genotypes in the soup, sortable by
  population, size, memory, origin and parent. Selecting one selects it
  everywhere. The table keeps its scroll position as it refreshes.
- **Layout.** In a window 1,800 px wide or more (a 21:9 screen) the table
  and the genome view stand side by side, next to the soup; in a narrower
  window a toggle switches between them.
- **Genome.** The selected genotype next to its parent, one instruction a
  line: `nop` templates in blue, their complement targets in orange, and
  in red the lines that have no counterpart in the other genome (a longest
  common subsequence of the two). A parasite's missing code shows red in
  the host column. Live, a genome the simulator no longer holds says so
  instead of waiting. An artifact clicked in the soup map shows its code
  (`REQ_ARTIFACT`) next to the genome of its layer, with whether the
  layer lives and the tasks and shields it gained from the artifact, the
  parts of either
  without a counterpart in the other in red; a recording holds no
  artifact code, so a click there does nothing.
- **Controls**, for a live simulator: pause and resume, step one million
  instructions, save the soup, stop (the simulator saves and exits), and
  Parameters: the mutation, slicing, reaper and genebank variables read
  from the simulator, editable, plus any other `Name = value`; each change
  is logged in `tierra.log` and changes the run from then on. The soup
  map menu sets how often the map is fetched (10, 3 or 1 a second, 3 by
  default): the map costs the simulator most, the rest comes 10 times a
  second. A recording has a timeline and a play button.
- **New run** (the + button, or `--new CASE`) starts a simulator on one of
  the reference setups (`si0` with the 80-instruction ancestor, `si1`,
  `si2`, `si3`, `si8`) with a seed of your choice, in its own directory
  under `runs/live/`, until it is stopped, and watches it. Closing the
  window stops a simulator the window started: it asks it to save and
  stop, waits up to 10 s, then terminates it. With more than one soup
  (`--soups N`), or with Ray's network ancestor (`--new net`), it starts a
  multi-soup run with `tierra-multi`, with the chosen migration and
  topology.
- **All soups**, for a multi-soup run (`--multi DIR/soups.list` or New
  run): every soup's map in a grid that fills the page, each with its
  colour, cells, genotypes, mean size, epoch and speed; the cells of all
  soups on one time axis; and the migrants from soup (row) to soup
  (column) in the last interval. The GUI asks every soup at the same time
  and starts the next round when all have answered (or after 3 s), so the
  page shows one moment of the run. Clicking a soup's map shows that soup
  in the other views; Stop ends every soup at the same epoch, Save saves
  them all. With an agora a strip under the maps shows its block: each
  entry at its place, in its origin soup's colour, more opaque the more
  the other soups have used it (the decayed uses that earn the shares),
  with a white tick while it is used in the current epoch; under it each
  soup's share of the block, filled as far as its entries fill it; and
  above it the entries, the promotions, duplicates and evictions so far
  and the uses of the agora by all soups this epoch and in the run.
  Hovering shows an entry or a soup's share. The Soup page shows the same
  strip with one soup's uses, also in a recording made with `-w ...
  agora`.

A recording holds the genomes `tierra-observe --record` could get while
the run went on. A genome only on disk is not available, live or recorded.

## Testing without a display

```
gtk4-broadwayd :7 &
GDK_BACKEND=broadway BROADWAY_DISPLAY=:7 \
    tierra-gui run.rec --select 0063aac --screenshot shot.png
```

`--screenshot FILE` renders the window into a PNG once the data is in
(1.5 s for a recording, 4 s live) and quits. `--color tasks` (or
`colony`, or `size`)
sets the soup map's colouring and `--zoom Z[,FX,FY]` zooms it Z times
about the point FX, FY (fractions of the map, 0.5 by default). A world W
recording for these needs the world frames:

```
tierra-observe -s SOCKET --record run.rec -n 30 -i 1000 \
    -w 'soupmap cells genotypes stats world emap soup'
# a soup of a multi-soup run with an agora: add agora
tierra-gui run.rec --color tasks --zoom 40 --screenshot zoom.png
```
 `--select SIZELABEL` selects
a genotype and opens the genome view. `--size WxH` sets the window size.
Broadway caps it at about 1,024 px; for a wide window, a virtual KWin
session works:

```
kwin_wayland --virtual --no-lockscreen --width 2560 --height 1080 \
    --socket wayland-test &
WAYLAND_DISPLAY=wayland-test GDK_BACKEND=wayland \
    tierra-gui run.rec --size 2560x1040 --screenshot wide.png
```

Without `--no-lockscreen` the session may lock, and nothing is drawn.

## Not yet

- A phylogeny view from the parent links in the genebank (plan, Phase 5,
  item 7).
- The soup map of a finished run, which would need the soup from its
  checkpoint.
