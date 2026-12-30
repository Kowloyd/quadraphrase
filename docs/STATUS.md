# Status

## Implementirano

Sekvenceri, koraci, paterni, smjerovi, arpeđatori, generatori, clock, modulacija, morph, humanize/ratchet, mikrotonalnost, MIDI, freeze, scene i preseti, MIDI export, GUI, automatizacija i čuvanje stanja.

## Provjereno (Linux x64)

- 54 testa engine-a i 11 testova plugina. Engine testovi prolaze i pod ThreadSanitizer-om; 53 od njih (bez testa niti) i pod AddressSanitizer/UBSan.
- Fuzz test sa 250 nasumičnih projekata: nijedna zaglavljena nota i nijedan dupli Note Off.
- Tačnost do 1 sampla na 44,1-192 kHz, blokovi 32-1024.
- Izgrađeni VST3 se učitava u JUCE hostu, svira, čuva i vraća stanje.
- Kod plugina prolazi i GCC i Clang, uključujući varijantu za MIDI effect (samo provjera koda).

## Provjereno (Windows x64)

- GitHub Actions build (windows-2022, MSVC) i oba test programa, uključujući učitavanje izgrađenog VST3 u JUCE hostu.

## Nije provjereno

- Build za macOS (VST3 i AU). Skripta i GitHub workflow su napisani, ali nisu pokretani.
- `auval` i rad u Logic Pro, Ableton Live, Cubase i Reaper.
- Rad sa stvarnim MPE instrumentom.

## Poznata ograničenja

- VST3 je prijavljen kao instrument sa tihim izlazom, jer većina hostova nema MIDI FX slot za VST3. AU je MIDI FX.
- Skale rade nad 12 polutonova. U drugim štimovima važi samo opseg nota.
- *Freeze* i *Export* sa jakom povratnom modulacijom mogu se malo razlikovati od onoga što je upravo sviralo, jer modulacija zavisi od istorije.
- Koraci i matrica nemaju Undo u pluginu.
