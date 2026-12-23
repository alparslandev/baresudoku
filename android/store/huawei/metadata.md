# Huawei AppGallery listing

Own APK, not the GitHub/Play one: `android/build/huawei/baresudoku.apk` from `bun run huawei` (`android/huawei.sh`), package com.baresudoku, signed with `~/.baresudoku/release.jks`. It adds Huawei In-App Purchases (HMS IAP SDK, versions and SHA-256 pinned in `../../huawei/hms.lock`), so it also asks for INTERNET and ACCESS_NETWORK_STATE and is about 520 KB. The GitHub, Play and Quest builds stay library free and permission free; the Huawei code lives only in `android/huawei/src` and reaches the app through `Flavor`.

`huawei.sh` reads `~/.baresudoku/huawei.env`:

```
HMS_APP_ID=<AppGallery Connect app id>
HMS_IAP_KEY=<IAP public key>
```

Without HMS_APP_ID it still builds but warns and purchases cannot work; with HMS_APP_ID but no HMS_IAP_KEY it stops, because every purchase is checked against that key.

Support rows: on the main menu, same order as iOS: for non-supporters the short line "For supporters: Killer, Diagonal, Mini, themes, archive", then Become a supporter (`com.baresudoku.supporter`, non-consumable, 9.99 USD); then three tips (`com.baresudoku.tip.small` 0.99, `.medium` 4.99, `.large` 7.99 USD, consumable) and the store status line; Restore purchases sits on the Settings page. Prices come from AppGallery in the buyer's currency. Supporter unlocks the same things as on iOS: the Variants menu (Killer, Diagonal, Mini 6x6, three levels each), all eight themes (without it only Blue and Beige; a saved paid theme shows Blue until supporter returns), and the daily archive (previous and next day buttons on the daily page, back to 2025-01-01). Supporter is stored as `sp`, restored from owned purchases at start and with Restore purchases. After a solved puzzle the menu opens by itself unless the rate row is offered. Without HMS Core, or when the store cannot be reached, it shows "The store is not available"; HMS Core's own install or update prompt appears at most once per session.

Rating: when the installer is AppGallery (`com.huawei.appmarket`), the rate row opens AppGallery's in-app comment pop-up (intent `com.huawei.appmarket.intent.action.guidecomment`, no SDK). If AppGallery refuses (not released yet 101, no Huawei ID 104, conditions not met 105, comments off 106, unsupported 107) the app page `appmarket://details?id=com.baresudoku` opens instead. The pop-up only works after the app is live on AppGallery and outside the Chinese mainland.

## Account (Alp)

- developer.huawei.com, individual developer, identity verification with ID and bank card. Account type and country cannot be changed later.
- AppGallery Connect, My apps, New app: Android, package com.baresudoku, default language English. Copy the App ID into `huawei.env` as HMS_APP_ID.
- Project settings, General information: add the SHA-256 certificate fingerprint of the release key (`keytool -list -v -keystore ~/.baresudoku/release.jks`).
- Merchant Service (Account, Merchant Service): bank account, tax and contact details; needed before paid products can go live.
- Project settings, Manage APIs: In-App Purchases on.
- Earn, In-App Purchases, Settings: accept the IAP agreement, copy the public key into `huawei.env` as HMS_IAP_KEY.
- Earn, In-App Purchases, Products: create the four products above with the same ids, types and USD prices, use Convert prices for other countries, then activate each.
- Sandbox testing: add the tester Huawei IDs under Users and permissions, Sandbox testing, and buy on a device with HMS Core before release.

## App information

- Texts: `../listing.json` (en-US, tr-TR, az-AZ, kk, ky-KG). Name = `title`, brief introduction = `short`, introduction = `full`.
- The `full` text describes the library free build. Before pasting it into AppGallery, delete the internet permission item from the first paragraph (en-US ", no internet permission", tr-TR ", internet izni yok", az-AZ ", internet icazəsi yoxdur", kk ", интернет рұқсаты жоқ", ky-KG ", интернет уруксаты жок") and replace its size sentence with the Huawei one:
  - en-US: "about 234 KB, smaller than a single photo. No permissions at all." becomes "about 520 KB. It asks only for network access, for purchases."
  - tr-TR: "yaklaşık 234 KB, tek bir fotoğraftan küçük. Hiçbir izin istemez." becomes "yaklaşık 520 KB. Yalnızca satın almalar için ağ erişimi ister."
  - az-AZ: "təxminən 234 KB-dır, bir fotodan da kiçikdir. Heç bir icazə istəmir." becomes "təxminən 520 KB-dır. Yalnız alışlar üçün şəbəkə icazəsi istəyir."
  - kk: "шамамен 234 КБ, бір суреттен де кіші. Ешқандай рұқсат сұрамайды." becomes "шамамен 520 КБ. Тек сатып алу үшін желі рұқсатын сұрайды."
  - ky-KG: "болжол менен 234 КБ, бир сүрөттөн да кичине. Эч кандай уруксат сурабайт." becomes "болжол менен 520 КБ. Сатып алуулар үчүн гана тармак уруксатын сурайт."
- Icon: `icon-216.png` (216 x 216, square, no transparency).
- Screenshots: `../1-board.png` to `../5-dark.png` (1080 x 1920).
- Category: Games, Puzzle. Website: https://baresudoku.com/ Privacy policy: https://baresudoku.com/privacy/
- Content rating: expected 3+, no violence, no ads, in-app purchases yes (optional tips and Supporter), no user interaction.
- Price: free. In-app purchases: yes, the four products above.
- Privacy: the HMS SDK talks to Huawei for purchases; the privacy policy and the AppGallery privacy and permission forms must mention Huawei In-App Purchases and the two network permissions.
- Countries: all except the Chinese mainland (games there need a publishing licence).
- App signing by AppGallery: off, the APK keeps our own signature.
- Release notes: `../../../release-notes.json`.
