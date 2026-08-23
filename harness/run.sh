#!/bin/bash
# Headless smoke test: boots the app under Xvfb with software GL,
# asserts the editor window renders non-black pixels, takes a screenshot.
set -u

export DISPLAY=:99
Xvfb :99 -screen 0 1280x720x24 -nolisten tcp &
XVFB_PID=$!
sleep 2

export LIBGL_ALWAYS_SOFTWARE=1
/src/build/spout-effects &
APP_PID=$!
sleep 8   # let it boot, build shaders, render a few frames

FAIL=0
WID=$(xdotool search --name "Spout Effects" 2>/dev/null | head -1)
if [ -z "$WID" ]; then
    echo "HARNESS: FAIL - window not found"
    FAIL=1
else
    import -window "$WID" /out/screenshot.png 2>/dev/null || \
        xwd -root -silent | convert xwd:- /out/screenshot.png
    MEAN=$(convert /out/screenshot.png -colorspace Gray -format "%[fx:mean]" info: 2>/dev/null || echo 0)
    echo "HARNESS: window $WID, mean brightness=$MEAN"
    awk -v m="$MEAN" 'BEGIN { if (m+0 > 0.01) exit 0; print "HARNESS: FAIL - black screen"; exit 1 }' || FAIL=1
fi

kill "$APP_PID" 2>/dev/null
kill "$XVFB_PID" 2>/dev/null
wait "$APP_PID" 2>/dev/null

if [ "$FAIL" -eq 0 ]; then
    echo "HARNESS: PASS"
else
    echo "HARNESS: FAIL"
fi
exit $FAIL
