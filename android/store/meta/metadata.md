# Meta Horizon Store listing (Quest, 2D panel app)

Build: `bun run quest` writes `android/build/quest/baresudoku.apk` (same package com.baresudoku and upload key as Play). Texts in `listing.json` (en-US, tr-TR; name max 40, short max 500, long max 1500). No other platform (phone, Play, App Store, other headsets) is named in texts or images.

## Images (this folder)

- Hero 3000x900, cover landscape 2560x1440, cover square 1440x1440, cover portrait 1008x1440, mini landscape 1080x360: title "Bare Sudoku" exactly as the app name, sources are the `.svg` files next to them (render: `rsvg-convert x.svg -o x.rgba.png`, then `ffmpeg -i x.rgba.png -pix_fmt rgb24 x.png`, 24-bit, no alpha).
- Icon `icon-512.png`: solid, square corners, no transparency.
- Screenshots `screenshot-1..5-*.png`: 2560x1440, captured in Meta Spatial Simulator (16:9 crop of the headset view around the 1024x576dp panel, scaled with lanczos), no added text.
- No trailer, no transparent logo, no spatialized icon (all optional).

## Dashboard answers

- Price: paid, Alp decides the MSRP (minimum 0.99 USD).
- Category: Games, Puzzle. Game modes: single user. Player modes: sitting, standing. Comfort: comfortable. Input: Quest Touch controllers and hand tracking (system 2D panel input).
- Age group: TEENS_AND_ADULTS (Play target audience is 13 and over).
- Content rating (IARC): every question No.
- Data Use Checkup: the app collects and shares no data. Privacy policy: https://baresudoku.com/privacy/ Website: https://baresudoku.com/
- Ads: none. In-app purchases: none.
