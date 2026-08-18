#!/bin/sh

APP_DIR=${IMX6ULL_CAMERA_APP_DIR:-/opt/imx6ull-industrial-camera}
APP_BIN="$APP_DIR/bin/imx6ull-industrial-camera"
CONFIG_FILE=${IMX6ULL_CAMERA_CONFIG:-/etc/imx6ull-industrial-camera/camera.conf}

export CAMERA_CONFIG="$CONFIG_FILE"
cd "$APP_DIR" || exit 1
exec "$APP_BIN"
