# Huawei AppGallery listing

Same APK as GitHub and the Play test track: `android/build/baresudoku.apk` from `bun run deploy` (or `android/build.sh`), package com.baresudoku, signed with `~/.baresudoku/release.jks`. Huawei phones without Google services run it unchanged; the app uses no Google or Huawei library.

Rating: when the installer is AppGallery (`com.huawei.appmarket`), the rate row opens AppGallery's in-app comment pop-up (intent `com.huawei.appmarket.intent.action.guidecomment`, no SDK). If AppGallery refuses (not released yet 101, no Huawei ID 104, conditions not met 105, comments off 106, unsupported 107) the app page `appmarket://details?id=com.baresudoku` opens instead. The pop-up only works after the app is live on AppGallery and outside the Chinese mainland.

## Account (Alp)

- developer.huawei.com, individual developer, identity verification with ID and bank card. Account type and country cannot be changed later.
- AppGallery Connect, My apps, New app: Android, package com.baresudoku, default language English.

## App information

- Texts: `../listing.json` (en-US, tr-TR, az-AZ, kk, ky-KG). Name = `title`, brief introduction = `short`, introduction = `full`.
- Icon: `icon-216.png` (216 x 216, square, no transparency).
- Screenshots: `../1-board.png` to `../5-dark.png` (1080 x 1920).
- Category: Games, Puzzle. Website: https://baresudoku.com/ Privacy policy: https://baresudoku.com/privacy/
- Content rating: expected 3+, no violence, no ads, no purchases, no data collection, no user interaction.
- Price: free. In-app purchases: none (Huawei IAP needs Huawei's SDK and a merchant account, not added).
- Countries: all except the Chinese mainland (games there need a publishing licence).
- App signing by AppGallery: off, the APK keeps our own signature.
- Release notes: `../../../release-notes.json`.
