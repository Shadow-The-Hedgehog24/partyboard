#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
APP_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
ICON_PATH="$APP_DIR/assets/bowser_icon.png"
LAUNCH_PATH="$APP_DIR/linux/launch-linux.sh"

chmod +x "$LAUNCH_PATH" "$APP_DIR/bowser_app.py"

APPS_DIR="$HOME/.local/share/applications"
DESKTOP_DIR="$HOME/Desktop"
mkdir -p "$APPS_DIR"

write_desktop() {
    local dest="$1"
    local name="$2"
    local comment="$3"
    local extra="$4"
    cat > "$dest" <<EOF
[Desktop Entry]
Type=Application
Name=$name
Comment=$comment
Exec=$LAUNCH_PATH $extra
Icon=$ICON_PATH
Path=$APP_DIR
Terminal=false
Categories=Game;Utility;
StartupNotify=true
EOF
    chmod +x "$dest"
}

write_desktop "$APPS_DIR/Bowser-GamePad-v3.desktop" \
    "Bowser GamePad v3 (Live 3D View)" \
    "Ultimate Mario Party 4 - Bowser GamePad v3 Live 3D Board & Secret-Safe Host Panel" \
    ""

write_desktop "$APPS_DIR/Bowser-Remote-v3.desktop" \
    "Bowser Remote v3 (GamePad)" \
    "Ultimate Mario Party 4 - Remote Bowser Controller Streamer (60Hz)" \
    "--remote-gui"

if [[ -d "$DESKTOP_DIR" ]]; then
    cp "$APPS_DIR/Bowser-GamePad-v3.desktop" "$DESKTOP_DIR/"
    cp "$APPS_DIR/Bowser-Remote-v3.desktop" "$DESKTOP_DIR/"
    chmod +x "$DESKTOP_DIR/Bowser-GamePad-v3.desktop" "$DESKTOP_DIR/Bowser-Remote-v3.desktop"
fi

echo "Installed Bowser GamePad v3 (Live 3D View) & Bowser Remote v3 desktop launchers."
echo "Note: Your existing bowser-companion-v2/ and ~/bowser-companion/ installations were NOT modified."
