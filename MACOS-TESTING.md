# Custom PocketWalker on macOS

This is the ATEMVEGETA custom fork, based on custom v0.53.0, not the unmodified
h4lfheart v2.0.1 companion previously supplied with the Mac test kit.
The native Apple-silicon build is published as an experimental test download
in the existing [custom v0.53.0 release](https://github.com/ATEMVEGETA/PocketWalker/releases/tag/custom-v0.53.0).
Real-save progress, RTC catch-up and HGSS communication are not yet certified
on Mac. Windows and Android downloads are unchanged. An Intel Mac build is not included.

## Install and Save Files

- Transfer the original ZIP unopened to the Mac and extract it there. Do not
  unpack `.app` bundles on Windows: permissions and framework links must survive.
- Keep the surrounding app folder and launcher together in a writable location.
  Use `Start PocketWalker.command` to keep this portable profile in that folder.
- Use copies of your own ROM and saves. For `rom.bin`, put the matching
  `rom.pwsav` beside it. Keep the same basename as on Windows, then open the ROM.
- The custom `.pwsav` contains EEPROM, emulator state and RTC metadata. It is not
  a raw `.sav`; renaming one does not convert it. Do not feed a `.pwsav` through
  the raw EEPROM **Import Save** command, which overwrites the active save.
- Preserve the original `.pwsav` and test a copy. Verify the expected Pokemon,
  steps and progress before making any transfer. Back up again before testing
  RTC catch-up after closing/reopening the app or crossing midnight.
- No Qt, Homebrew or Xcode installation is needed to run a packaged app. The
  native test package targets Apple silicon and macOS 15 or newer. It is ad-hoc
  signed, not Apple Developer-ID signed/notarized. Use Apple's normal trusted-app
  approval flow if prompted; do not disable Gatekeeper globally.

## Connect to melonDS Connectivity

1. In melonDS, open **Config > IR settings** and choose **TCP**, **Server**,
   listening port **8081**, then OK. This is separate from Wii/Wi-Fi LAN settings.
2. In PocketWalker, choose TCP **Client**, host **127.0.0.1**, port **8081**.
   For different computers, use the melonDS server computer's private IPv4 instead.
3. Use HeartGold/SoulSilver's normal Pokewalker connection screen and initiate
   the operation. Start with one DS and one PocketWalker. A second pair needs
   a different listening port, such as 8082, on both ends.

Do not use melonDS's **Compatibility** mode for the external PocketWalker app:
that mode pairs adjacent DS instances inside one melonDS process. Never run two
TCP servers on the same address/port. Allow private-network app traffic when
using another computer; no router forwarding is required.

## Test Checklist

- Open a copy of the existing Windows `.pwsav`, verify progress, close, reopen.
- Confirm the copy remains a `.pwsav` with progress/RTC retained, rather than a
  fresh raw `.sav` profile. Keep the source Windows files untouched.
- Complete HGSS communication, save, disconnect and reconnect in both launch orders.
- Leave HGSS at its waiting screen before starting PocketWalker; it should remain
  responsive. Then start PocketWalker and connect.
- Test audio, LCD/buttons, walking/steps, normal shutdown and RTC catch-up.
- Report macOS version, package/commit, exact error and whether it is same-Mac or LAN.

Automated checks use only synthetic save bytes and no ROM execution. They do not
replace real-Mac `.pwsav` progress, RTC and HGSS communication testing.
