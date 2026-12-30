# Quadraphase

Četiri nezavisna generativna MIDI sekvencera i arpeđatora u jednom pluginu. C++20, JUCE 9, CMake.

| Sistem | Format | Arhitektura |
|---|---|---|
| macOS 11+ | VST3, AU (MIDI FX) | Apple Silicon + Intel |
| Windows | VST3 | x64 |
| Linux | VST3 | x64 |

![Glavni ekran](docs/slike/main.png)

## Preuzimanje za Windows

1. Otvori karticu **Actions**, pa posljednji uspješan **Windows** build.
2. Pod *Artifacts* preuzmi `Quadraphase-Windows-x64` i raspakuj ga.
3. Kopiraj `Quadraphase.vst3` u `C:\Program Files\Common Files\VST3` i ponovo skeniraj pluginove u DAW-u.

Windows build se pokreće sam poslije svakog slanja na `main`. macOS i Linux se pokreću ručno: **Actions → macOS and Linux (manual) → Run workflow**.

Zvučni primjer: [demo/Quadraphase-mekani-klavir.mp3](demo/Quadraphase-mekani-klavir.mp3). Note je generisao engine, a klavir je sintetizovan skriptom u istom folderu.

## Build na svom računaru

CMake sam preuzima JUCE 9.0.7. Potrebni su CMake 3.22+ i Git.

    ./scripts/build-macos.sh --install           # Xcode
    .\scripts\build-windows.ps1 -Install          # Visual Studio 2022+, kao administrator
    ./scripts/build-linux.sh --deps --install    # Debian/Ubuntu

Gotovi pluginovi su u folderu `dist`.

## Ručna instalacija

| Sistem | Folder |
|---|---|
| macOS VST3 | `~/Library/Audio/Plug-Ins/VST3` |
| macOS AU | `~/Library/Audio/Plug-Ins/Components` |
| Windows | `C:\Program Files\Common Files\VST3` |
| Linux | `~/.vst3` |

Build za macOS ima samo lokalni potpis. Ako macOS blokira preuzeti plugin:
`xattr -dr com.apple.quarantine <putanja do plugina>`. Za distribuciju drugima potrebni su Apple Developer ID i notarizacija.

## Dokumentacija

- [Uputstvo za upotrebu](docs/UPUTSTVO.md)
- [Arhitektura](docs/ARHITEKTURA.md)
- [Za programere](docs/RAZVOJ.md)
- [Status: šta je testirano, a šta nije](docs/STATUS.md)

## Licenca JUCE-a

JUCE se koristi pod AGPLv3 ili pod komercijalnom JUCE licencom. Ako plugin distribuiraš bez objavljivanja izvornog koda, provjeri uslove na juce.com.
