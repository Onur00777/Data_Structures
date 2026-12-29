#!/bin/sh
# Called by make check after the unit and schedule tests have passed.
video='https://www.youtube.com/watch?v=mNXKPwv3BYo'
echo 'All checks passed! Taking the stage: Manifest, live at Ülker Arena.'
case "$(uname -s)" in
    Darwin) open "$video" && exit 0 ;;
    Linux)
        if [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] && command -v xdg-open >/dev/null; then
            xdg-open "$video" && exit 0
        fi ;;
    MINGW*|MSYS*|CYGWIN*) cmd.exe /c start "" "$video" && exit 0 ;;
esac
printf 'Watch the concert at %s\n' "$video"
