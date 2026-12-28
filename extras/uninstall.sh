#!/bin/bash
# Run with: sudo ./uninstall.sh
P=/Library/LaunchAgents/com.hp1030g2.mute-led.plist
[ -n "$SUDO_UID" ] && launchctl bootout "gui/$SUDO_UID" "$P" 2>/dev/null
rm -f "$P" /usr/local/bin/hp-mute-led
echo "removed"
