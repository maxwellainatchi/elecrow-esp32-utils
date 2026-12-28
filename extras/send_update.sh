#!/bin/bash
# Sends a build to a display over Wi-Fi, while its update screen is open:
#   bash send_update.sh path/to/project.ino.bin
# Asks for the address and code on that screen. This computer has to be on the same network.
FILE=$1
[ -f "$FILE" ] || { echo "FAIL: no firmware file at $FILE"; exit 1; }
echo
echo "On the display, press MENU and choose \"Update firmware\". If it shows no address and code, turn the dial down."
echo "Then type what it shows."
read -r -p "Address: " ADDR
read -r -p "Code: " CODE
ADDR=$(printf %s "$ADDR" | tr -cd '0-9.')
CODE=$(printf %s "$CODE" | tr '[:upper:]' '[:lower:]' | tr -cd 'a-z')
# "Expect:" stops curl from waiting for a go-ahead the display doesn't send. The cd is for curl on Windows, which
# doesn't know Git Bash's paths.
ANSWER=$(cd "$(dirname "$FILE")" && curl -sS --noproxy '*' --connect-timeout 10 --max-time 300 -w '\n%{http_code}' \
  -H "Expect:" -H "X-Update-Code: $CODE" -T "$(basename "$FILE")" "http://$ADDR/update") \
  || { echo "FAIL: couldn't send the update. Is this computer on the same Wi-Fi as the display?"; exit 1; }
echo "Display: ${ANSWER%$'\n'*}"
[ "${ANSWER##*$'\n'}" = 200 ] || { echo "FAIL: not installed"; exit 1; }
echo "SUCCESS: updated over Wi-Fi"
