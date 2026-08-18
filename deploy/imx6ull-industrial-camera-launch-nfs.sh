#!/bin/sh

APP_DIR=${IMX6ULL_CAMERA_NFS_DIR:-/mnt/imx6ull-industrial-camera}
APP_BIN="$APP_DIR/build/bin/imx6ull-industrial-camera"
CONFIG_FILE=${IMX6ULL_CAMERA_CONFIG:-$APP_DIR/camera.conf}

export CAMERA_CONFIG="$CONFIG_FILE"
cd "$APP_DIR" || exit 1
exec "$APP_BIN"
