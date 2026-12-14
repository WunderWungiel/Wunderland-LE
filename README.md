# Wunderland LE

A native Symbian client for [Wunderland Store](https://ovi.wunderwungiel.pl), written in Symbian C++
for S60 phones. The store itself lives in
[Wunderland-Store](https://github.com/WunderWungiel/Wunderland-Store).

## Features

- Browse the latest additions and categories, search, and sort the lists
- Item pages with screenshots, descriptions, related items, ratings and reviews
- Download and install on the phone, to phone memory or a memory card
- "My stuff": your installed store apps and their updates
- Account: register, sign in, manage your ratings and devices
- Portrait, landscape and touch layouts

## Supported phones

From Symbian 9.1 (S60 3rd Edition, before FP1) up to Belle FP2.

## Install

The app is an **unsigned** SIS, so the phone needs a patched installer that accepts it.

## Build

You need Windows, the S60 3rd Edition (9.1) SDK, GCCE (CSL Arm Toolchain) and Perl. Keep the project
on the same drive as the SDK, then run this from an SDK command prompt:

```bat
build.bat
```

The result is `sis\WunderlandLE.sis`. `build.bat clean` removes the build output.

`build.bat sbs` builds with the Symbian^3 (Qt) SDK. It is only a compile check: that binary won't
load on S60 3rd or 5th Edition phones.

[`AGENTS.md`](AGENTS.md) describes how the app works. The Symbian C++ notes are a submodule:
`git submodule update --init`.

## License

Copyright (C) 2026 Wunder Wungiel

This program is free software: you can redistribute it and/or modify it under the terms of the GNU
General Public License as published by the Free Software Foundation, either version 3 of the License,
or (at your option) any later version. It is distributed without any warranty. See [LICENSE](LICENSE).

Not covered by that license:

- `lib/swinstcliu.def` comes from the Symbian Foundation sources (Eclipse Public License), and
  `lib/swinstcli.dso` is generated from it.
- `lib/sisregistryclient.dso` is an import library from Nokia's Symbian^3 SDK.
- `docs/symbian-cpp-docs` is a separate repository.
