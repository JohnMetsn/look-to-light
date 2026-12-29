# Look to Light

Turns a Pebble's backlight on when you **look** at the watch, not when you shake it. Two small C headers for watchfaces on Pebble Time 2 (`emery`) and Pebble Round 2 (`gabbro`).

The system's own "Wake on motion" reacts to a sharp movement, so a calm look in poor light can leave you with a dark screen. These headers recognise the pose in which people actually read the watch and then ask the system for its normal short light.

## Use it

1. Install the [package](https://www.npmjs.com/package/pebble-look-to-light) in your project:

```sh
pebble package install pebble-look-to-light
```

2. Feed the detector and react to its events:

```c
#include <pebble.h>
#include <pebble-look-to-light/look_watch.h>

static void accel_handler(AccelData *d, uint32_t n) {
  for (uint32_t i = 0; i < n; i++) {
    if (look_shaken(&d[i])) continue;       // vibration says nothing about the arm
    LookEvent e = look_feed(d[i].x, d[i].y, d[i].z);
    if (e == LOOK_STARTED) look_light();   // and start your animation
    if (e == LOOK_ENDED) { }               // the arm went down: stop it, save battery
  }
  look_pace();                             // reads faster only while the arm is rising
}

// at start:  look_subscribe(accel_handler);
// at exit:   accel_data_service_unsubscribe();
```

3. Add `"health"` to `capabilities` in `package.json` if you want it to stay dark while the wearer sleeps.
4. Please give your users a switch. Light costs battery.

Include the header in one C file only, it keeps its state there. The package supports `emery` and `gabbro`, so your `targetPlatforms` may only contain these two.

**If you use 1.0.0, please update.** It can crash the app when the wrist goes up on firmware older than 4.41. That includes the watches from before Time 2, if you copied the headers there and they still run the old Pebble firmware.

**1.0.2** fixes looks that stop being noticed. On firmware before 4.44, leaving an app in the middle of a vibration can make the watch mark all later motion as vibrating until it restarts. If you copied the headers, change the first line of the loop to `look_shaken()` too.

You can also do without the package: copy `look.h` and `look_watch.h` into `src/c/` and include `"look_watch.h"`. `example/` is a complete minimal watchface made that way.

The copied headers also run on the older Pebbles. I could try that only on a real Pebble 2 Duo, the other older models just in the emulator.

An app has one accelerometer data subscription. If yours already uses it, feed the same samples to `look_feed()` at 10 Hz.

## What it respects

`look_light()` calls `light_enable_interaction()`, so by the firmware source the wearer's settings still decide: no light when the ambient sensor says it is bright, the usual timeout, and nothing if the backlight is off. It does nothing in Quiet Time or, with Health, during sleep.

## How it works

The obvious rule is "the display turned to face up". It fails at a desk, where the display faces up all the time, and lying down, where you read it facing down. What the recorded looks share is that the lower edge tilts towards you:

- **away:** `y > 170` or `|x| > 700` milli-g (typing, arm hanging)
- **reading:** `y < 150` and `|x| < 550`, reached within 2 s of being away, and held calm for a moment
- **ended:** away again for half a second

The sensor runs at 10 Hz. At rest it delivers four samples at a time. Once the arm leaves its resting pose it delivers every sample, for 2 s at most.

Firmware before 4.41 ends an app that changes the number of samples from inside its accelerometer handler, and that's what `look_pace()` does. Since 1.0.1 it checks the firmware version and stays with fixed batches of three there. For the same reason don't subscribe or unsubscribe the accelerometer inside the handler, use a short `app_timer_register()` instead.

## How it was measured

`look-lab/` is a watchapp that buzzes when you should look, and you tap the display once you see it well. It records four poses (standing, at a desk, walking, leaning back) plus typing and walking without looking.

| Pose | Display-turned-up rule | This one |
|---|---|---|
| Standing | 7 of 8 | 8 of 8 |
| At a desk | 3 of 8, all after the tap | 8 of 8 |
| Walking | 6 of 6 | 6 of 6 |
| Leaning back | 1 of 6 | 6 of 6 |

It fired about 0.85 s before the tap on average. In a minute of typing and walking without looking it fired once, while walking. In the same replay it woke the watch 2.6 times a second, against 3.3 for fixed batches of three.

**Limits.** This is one person, one wrist and one recording, and the thresholds were chosen on the same recording. Driving, cycling, sleep and wearing it on the right wrist weren't measured. Neither was battery life in days. Round 2 was tested in the emulator only. Recordings from other people are very welcome.

## Measure your own wrist

```sh
cd look-lab
pebble build && pebble install --cloudpebble
pebble logs --cloudpebble > my-recording.txt   # then press SELECT on the end screen to send
python3 check.py my-recording.txt
```

Each line is `D <index> x,y,z,mark ...` in milli-g at 10 Hz. The mark is pose * 8 + state (1 rest, 2 look, 3 do not look), + 64 while vibrating, + 128 at the tap.

## Support

This is a free hobby project. If it helps your watchface, tell me in an issue, I'd love to see it. And if you feel like it, you can [buy me a coffee](https://ko-fi.com/U1O02AUNZB). Thanks!

MIT. Made for [One Turn a Day](https://github.com/JohnMetsn/one-turn-a-day) by John Metsn.
