#!/bin/sh
set -e
here=$(cd "$(dirname "$0")" && pwd)
ios=${IOS_DIR:-$here/../ios}
out=${1:-$here/build/linux_texts.h}
mkdir -p "$(dirname "$out")"
{
  awk '/^enum \{ THEMES/,/S_LEADERBOARD \};/' "$ios/BoardView.h"
  awk '/^static const uint32_t PALETTE_LIGHT/,/^static const float ENTERED_SHADE/' "$ios/Theme.m"
  grep '^static const int VARIANT_ORDER' "$ios/Menu.m"
  awk '/^static NSString \*const EN\[\]/,/^enum \{ TEXT_TOTAL/' "$ios/Language.m" | sed -e 's/static NSString \*const/static const char *const/' -e 's/@"/"/g'
  awk '/^static const unsigned char TEXT_SLOTS/,/\};$/' "$ios/Language.m"
  cat "$ios/Texts.h"
} > "$out.tmp"
mv "$out.tmp" "$out"
