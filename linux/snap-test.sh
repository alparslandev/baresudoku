#!/bin/sh
set -u
snap=bare-sudoku
out=${1:-$PWD/snap-test}
mkdir -p "$out"
common=$HOME/snap/$snap/common
mkdir -p "$common"
uid=$(id -u)
sudo loginctl enable-linger "$(id -un)"
export XDG_RUNTIME_DIR=/run/user/$uid
for i in $(seq 30); do test -S "$XDG_RUNTIME_DIR/bus" && break; sleep 1; done
export DBUS_SESSION_BUS_ADDRESS=unix:path=$XDG_RUNTIME_DIR/bus
Xvfb :99 -screen 0 1280x1024x24 -ac -nolisten tcp >"$out/xvfb.log" 2>&1 &
xvfb=$!
export DISPLAY=:99
export XDG_CURRENT_DESKTOP=GNOME
systemctl --user import-environment DISPLAY XDG_CURRENT_DESKTOP
sleep 2
failed=0

fail() {
  echo "FAIL $1: $2"
  failed=1
}

expect_line() {
  grep -q "$2" "$out/$1.log" || fail "$1" "log has no '$2'"
}

expect_shots() {
  name=$1
  shift
  for shot in "$@"; do
    test -s "$common/shots/$name/$shot.png" || fail "$name" "no $shot.png"
  done
}

run_mode() {
  mode=$1
  lang=$2
  name=$mode-$lang
  mkdir -p "$common/shots/$name"
  rm -f "$common/prefs-$name.txt"
  echo "== $name"
  BARESUDOKU_SELFTEST=$mode BARESUDOKU_LANG=$lang BARESUDOKU_SHOTS="$common/shots/$name" BARESUDOKU_PREFS="$common/prefs-$name.txt" timeout 180 $snap >"$out/$name.log" 2>&1
  status=$?
  tail -n 4 "$out/$name.log"
  test $status -eq 0 || fail "$name" "exit status $status"
  if grep -E -q "CRITICAL|png failed|Failed to register" "$out/$name.log"; then fail "$name" "error in log"; fi
}

for lang in en tr; do
  run_mode selftest $lang
  expect_line selftest-$lang "^selftest 11:"
  expect_shots selftest-$lang menu menu-keyboard stats daily archive-purple
  run_mode demo $lang
  expect_line demo-$lang "^demo 18:"
  expect_shots demo-$lang 1-board 2-lock 3-hint 4-menu 5-dark
  run_mode solve $lang
  expect_line solve-$lang "solved=1"
  expect_line solve-$lang "^solved menu rows="
  expect_shots solve-$lang solved
  run_mode daily $lang
  expect_line daily-$lang "^dailytest saved: .* same=1 solved=1"
done

echo "== default data dir"
rm -rf "$common/baresudoku"
BARESUDOKU_SELFTEST=solve BARESUDOKU_LANG=en timeout 180 $snap >"$out/datadir.log" 2>&1 || fail datadir "exit status $?"
test -s "$common/baresudoku/prefs.txt" || fail datadir "no $common/baresudoku/prefs.txt"
ls -la "$common/baresudoku" 2>&1

echo "== plain launch"
timeout 10 $snap >"$out/launch.log" 2>&1
status=$?
cat "$out/launch.log"
test $status -eq 124 || fail launch "exited early with status $status"

echo "== open url through the portal"
apps=$HOME/.local/share/applications
mkdir -p "$apps"
rm -f /tmp/snap-opened-url
printf '[Desktop Entry]\nType=Application\nName=Fake browser\nExec=sh -c "echo %%u > /tmp/snap-opened-url"\nMimeType=x-scheme-handler/https;\nNoDisplay=true\n' >"$apps/fake-browser.desktop"
xdg-mime default fake-browser.desktop x-scheme-handler/https
snap run --shell $snap -c 'gdbus call --session --dest org.freedesktop.portal.Desktop --object-path /org/freedesktop/portal/desktop --method org.freedesktop.portal.OpenURI.OpenURI "" "https://github.com/sponsors/alparslandev" "{}"' >"$out/portal.log" 2>&1
echo "portal call status $?"
cat "$out/portal.log"
for i in $(seq 15); do test -s /tmp/snap-opened-url && break; sleep 1; done
if test -s /tmp/snap-opened-url; then echo "opened: $(cat /tmp/snap-opened-url)"; else echo "WARN url not opened on the host"; fi

cp -r "$common/shots" "$out/shots"
sudo journalctl --no-pager -k 2>/dev/null | grep -i "apparmor=\"DENIED\"" | grep "profile=\"snap.$snap" >"$out/denials.log" || true
echo "== apparmor denials"
cat "$out/denials.log"
kill $xvfb 2>/dev/null
test $failed -eq 0 && echo "ALL PASSED"
exit $failed
