# pebble-look-to-light

Turns a Pebble's backlight on when you **look** at the watch, not when you shake it. For C watchfaces and watchapps on Pebble Time 2 (`emery`) and Pebble Round 2 (`gabbro`).

```sh
pebble package install pebble-look-to-light
```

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

- Your `targetPlatforms` may only contain `emery` and `gabbro`. The package isn't built for older watches.
- Include the header in one C file only, it keeps its state there.
- Add `"health"` to `capabilities` in `package.json` if you want it to stay dark while the wearer sleeps.
- An app has one accelerometer data subscription. If yours already uses it, feed the same samples to `look_feed()` at 10 Hz.
- 1.0.1 fixes a crash on firmware older than 4.41. If you use 1.0.0, please update.
- Don't subscribe or unsubscribe the accelerometer inside its handler, older firmware ends the app then.
- Please give your users a switch. Light costs battery.

`look_light()` asks the system for its normal short light, so the wearer's backlight settings still decide. It does nothing in Quiet Time.

It was measured on one person's wrist, 28 looks in four poses, and battery life in days wasn't measured. How it works, the numbers and a tool to record your own wrist are on [GitHub](https://github.com/JohnMetsn/look-to-light).

MIT, John Metsn.
