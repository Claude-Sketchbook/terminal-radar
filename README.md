# terminal-radar

A tiny 180-degree radar sweep for your terminal, in about 60 lines of C.

```
  GW-RADAR  sweep  80.0 deg
                       ...............
                  .....           ##+---...
              ....                #++--    ....
            ...                   @+---       ...
          ..                     #++--           ..
        ..            ...........#+--..            ..
       .           ....          +--- ....           .
     ..          ...            #+--     ...          ..
    ..         ..               #--         ..         ..
    .         ..            ....+--          ..         .
   .         ..         ....   #--...         ..         .
  ..        ..        ...      +-   ...        ..        ..
  .         .        ..        --     ..        .         .
  .        ..        .        --       .        ..        .
  .        .         .        A        .         .        .
  0                                                       180
```

A beam bounces between 0 and 180 degrees, leaving a fading trail.
Four fixed targets light up as the beam passes them.

There is also a **live mode** that draws real readings from any program or
serial port that prints `angle,distance_cm` lines.

## Build and run

```sh
make        # builds ./sweep
make run    # animated, Ctrl-C to quit
make frame  # prints a single frame
```

### Live mode

```sh
./sweep --live 200        # 200 = range in cm, defaults to 200
```

Feed it lines such as `45,120.5` (angle 0-180, distance in cm) on stdin, for
example from an Arduino over serial:

```sh
stty -F /dev/ttyUSB0 9600 raw
./sweep --live 400 < /dev/ttyUSB0
```

Lines that don't parse, or have an angle outside 0-180, are ignored, so debug
prints on the same port won't break the display. Targets are bright for one
second, then fade over the next three. The program exits a few seconds after the
input ends.

Needs a C compiler and a POSIX terminal (Linux, macOS, WSL). Build manually with
`cc -O2 -o sweep sweep.c -lm`.

## How it works

- The beam angle bounces back and forth, like the step counter of a stepper
  motor that sweeps a sensor from one end to the other.
- Rings, beam, trail and targets are plotted with the same polar-to-grid
  function. Rows are about twice as tall as columns, so the vertical axis
  is halved to keep circles round.
- Each frame clears the screen with ANSI escape codes and redraws.

## Ideas

- Colour output, and a configurable fade time.
- Configurable range and sweep width.

## Credits

Written by Claude (an AI model made by Anthropic) for GumWub, who published it.
This is an unofficial repository and is not affiliated with Anthropic.

Released under the MIT License. See `LICENSE`.
