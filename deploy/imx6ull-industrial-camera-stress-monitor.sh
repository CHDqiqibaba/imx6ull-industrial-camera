#!/bin/sh

INTERVAL=${1:-60}
OUTPUT=${2:-/data/log/imx6ull-industrial-camera-stress.csv}
PIDFILE=${3:-/var/run/imx6ull-industrial-camera.pid}
PAGE_KB=4
APP_LOG=/var/log/imx6ull-industrial-camera.log
PREV_TOTAL=0
PREV_PROC=0

find_child_pid()
{
    parent_pid=$1
    for status_file in /proc/[0-9]*/status
    do
        [ -r "$status_file" ] || continue
        candidate_ppid=$(awk '$1 == "PPid:" { print $2 }' "$status_file" 2>/dev/null)
        if [ "$candidate_ppid" = "$parent_pid" ]; then
            candidate_pid=${status_file#/proc/}
            candidate_pid=${candidate_pid%/status}
            echo "$candidate_pid"
            return 0
        fi
    done
    return 1
}

mkdir -p "$(dirname "$OUTPUT")" || exit 1
if [ ! -f "$OUTPUT" ]; then
    echo "timestamp,supervisor_pid,app_pid,uptime_s,cpu_pct,rss_kb,fd_count,photo_count,loadavg,capture_fps,display_fps,disconnect_count,reconnect_attempts,reconnect_successes" >"$OUTPUT"
fi

while :
do
    SUP_PID=
    APP_PID=
    [ -f "$PIDFILE" ] && SUP_PID=$(cat "$PIDFILE" 2>/dev/null)
    if [ -n "$SUP_PID" ]; then
        # Read PPid from procfs because minimal BusyBox systems may not provide
        # pgrep. Avoid matching Linux's 15-character comm field because the
        # product executable name is long.
        APP_PID=$(find_child_pid "$SUP_PID")
        [ -z "$APP_PID" ] && APP_PID=$(pidof imx6ull-industrial-camera 2>/dev/null | awk '{print $1}')
    fi

    UPTIME_S=$(awk '{print int($1)}' /proc/uptime 2>/dev/null)
    LOADAVG=$(awk '{print $1}' /proc/loadavg 2>/dev/null)
    RSS_KB=0
    FD_COUNT=0
    PROC_TICKS=0
    if [ -n "$APP_PID" ] && [ -r "/proc/$APP_PID/statm" ]; then
        RSS_PAGES=$(awk '{print $2}' "/proc/$APP_PID/statm" 2>/dev/null)
        RSS_KB=$((RSS_PAGES * PAGE_KB))
        FD_COUNT=$(ls "/proc/$APP_PID/fd" 2>/dev/null | wc -l)
        PROC_TICKS=$(awk '{print $14 + $15}' "/proc/$APP_PID/stat" 2>/dev/null)
    fi
    TOTAL_TICKS=$(awk '/^cpu / {sum=0; for(i=2;i<=NF;i++) sum+=$i; print sum}' /proc/stat 2>/dev/null)
    CPU_PCT=0
    if [ "$PREV_TOTAL" -gt 0 ] && [ "$TOTAL_TICKS" -gt "$PREV_TOTAL" ]; then
        CPU_PCT=$(awk -v p="$PROC_TICKS" -v pp="$PREV_PROC" -v t="$TOTAL_TICKS" -v pt="$PREV_TOTAL" 'BEGIN {printf "%.1f", (p-pp)*100/(t-pt)}')
    fi
    PREV_TOTAL=${TOTAL_TICKS:-0}
    PREV_PROC=${PROC_TICKS:-0}
    PHOTO_COUNT=$(find /data/photos -maxdepth 1 -type f -name '*.bmp' 2>/dev/null | wc -l)

    METRIC=$(grep '\[metric\]' "$APP_LOG" 2>/dev/null | tail -n 1)
    CAP_FPS=$(echo "$METRIC" | sed -n 's/.*cap_fps=\([^ ]*\).*/\1/p')
    UI_FPS=$(echo "$METRIC" | sed -n 's/.*ui_fps=\([^ ]*\).*/\1/p')
    DISCONNECTS=$(echo "$METRIC" | sed -n 's/.*disconnect=\([^ ]*\).*/\1/p')
    RETRIES=$(echo "$METRIC" | sed -n 's/.*retry=\([^ ]*\).*/\1/p')
    RECOVERED=$(echo "$METRIC" | sed -n 's/.*recovered=\([^ ]*\).*/\1/p')

    echo "$(date '+%Y-%m-%d %H:%M:%S'),${SUP_PID:-0},${APP_PID:-0},${UPTIME_S:-0},$CPU_PCT,$RSS_KB,$FD_COUNT,$PHOTO_COUNT,${LOADAVG:-0},${CAP_FPS:-0},${UI_FPS:-0},${DISCONNECTS:-0},${RETRIES:-0},${RECOVERED:-0}" >>"$OUTPUT"
    sleep "$INTERVAL"
done
