// Runs the watch's own detector (tools/look.h) over samples from stdin: x y z vibrating. Prints the events.
#include <stdio.h>
#include "../look.h"
int main(void) { int x, y, z, v; for (int i = 0; scanf("%d %d %d %d", &x, &y, &z, &v) == 4; i++) { LookEvent e = v ? LOOK_NONE : look_feed(x, y, z); if (e) printf("%d %d\n", i, e); } }
