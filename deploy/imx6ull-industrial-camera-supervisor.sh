#!/bin/sh

LAUNCHER=${1:-/opt/imx6ull-industrial-camera/imx6ull-industrial-camera-launch-local.sh}
LOGFILE=${CAMERA_LOG_FILE:-/var/log/imx6ull-industrial-camera.log}
RESTART_DELAY=${CAMERA_RESTART_DELAY:-3}
CHILD_PID=

mkdir -p "$(dirname "$LOGFILE")"

# BusyBox start-stop-daemon -b redirects its own stdout/stderr to /dev/null.
# Reopen the service log here so both supervisor messages and the child
# application's stdout/stderr are retained after daemonization.
exec >>"$LOGFILE" 2>&1

echo
echo "[supervisor] supervisor started pid=$$ at $(date '+%Y-%m-%d %H:%M:%S')"

stop_child()
{
    if [ -n "$CHILD_PID" ] && kill -0 "$CHILD_PID" 2>/dev/null; then
        echo "[supervisor] stopping child pid=$CHILD_PID"
        kill -TERM "$CHILD_PID" 2>/dev/null
        wait "$CHILD_PID" 2>/dev/null
    fi
    CHILD_PID=
}

on_stop()
{
    echo "[supervisor] stop requested"
    stop_child
    exit 0
}

trap on_stop INT TERM HUP

while :
do
    START_TIME=$(date +%s)
    echo "[supervisor] starting $LAUNCHER at $(date '+%Y-%m-%d %H:%M:%S')"
    "$LAUNCHER" &
    CHILD_PID=$!
    echo "[supervisor] child pid=$CHILD_PID"
    wait "$CHILD_PID"
    EXIT_CODE=$?
    CHILD_PID=
    END_TIME=$(date +%s)
    RUN_SECONDS=$((END_TIME - START_TIME))
    echo "[supervisor] child exit=$EXIT_CODE runtime=${RUN_SECONDS}s; restart in ${RESTART_DELAY}s"
    sleep "$RESTART_DELAY"
done
