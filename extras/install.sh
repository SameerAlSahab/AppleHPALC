#!/bin/bash
# Run with: sudo ./install.sh
set -e
cd "$(dirname "$0")"
[ "$(id -u)" = 0 ] && [ -n "$SUDO_UID" ] || { echo "run with sudo"; exit 1; }
P=/Library/LaunchAgents/com.hp1030g2.mute-led.plist
mkdir -p /usr/local/bin
install -m 755 hp-mute-led /usr/local/bin/hp-mute-led
xattr -d com.apple.quarantine /usr/local/bin/hp-mute-led 2>/dev/null || true
install -m 644 -o root -g wheel com.hp1030g2.mute-led.plist "$P"
launchctl bootout "gui/$SUDO_UID" "$P" 2>/dev/null || true
launchctl bootstrap "gui/$SUDO_UID" "$P"
echo "installed"
