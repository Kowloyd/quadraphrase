# Arhitektura

`qp_core` je čist C++20 bez JUCE-a. Plugin sloj (procesor, GUI, MIDI fajl) koristi JUCE.

    host -> PluginProcessor -> Engine -> OutBlock -> NoteLedger -> MidiBuffer
                 ^                ^
        editor / preseti -> SnapshotPool (nepromjenjive kopije stanja)

| Folder | Odgovornost |
|---|---|
| Core | parametri (jedna tabela), model podataka, snapshot pool, serijalizacija |
| SequencerEngine | događajna petlja, transport, scene, lanci |
| Clock, PlaybackDirection, PatternManager | podjele i groove, redosljed koraka, uređivanje paterna |
| VoiceManager, MIDI | mono/poly/unison, MPE, red događaja, vlasništvo nad notama |
| Arpeggiator, Generative, Modulation, Morph, Microtonal | istoimeni sistemi |
| Freeze | offline kopija engine-a, koristi je i Export |
| Export, Presets, UI, PluginProcessor, PluginEditor | JUCE sloj |

## Odluke

- **Jedna događajna petlja.** Sva četiri sekvencera napreduju zajedno, od događaja do događaja. Zato rezultat ne zavisi od veličine bafera, a unakrsna modulacija je deterministička.
- **Slučajnost bez stanja.** Svaka odluka je heš od (seed, indeks, namjena). Skok transporta daje isto što i linearna reprodukcija.
- **Pola koraka unaprijed.** Korak se obrađuje pola koraka ranije, pa note mogu svirati i prije mreže. Izmjena koraka koji slijedi za manje od pola koraka čuje se u sljedećem krugu.
- **Vlasništvo nad notama.** NoteLedger pamti jednog vlasnika po kanalu i noti. Note Off prolazi samo od vlasnika, a ponovljena nota prvo dobija Note Off. Mjesto za Note Off je unaprijed rezervisano.
- **Modulacija.** Kontrolni takt je oko 0,7 ms. Izvori se čitaju iz prethodnog takta, veze se primjenjuju po redu, rezultat se ograničava na opseg parametra. Povratna sprega zato ima kašnjenje i ne može pobjeći.
- **Niti.** Audio nit ne alocira, ne zaključava i ne čita fajlove. Izmjene stižu kao gotove kopije preko atomskih pokazivača. Epoha sprečava da stara izmjena pregazi novu scenu. JUCE MidiBuffer hosta može jednom da poraste.
- **Freeze.** Offline kopija svira od početka tekuće petlje i upisuje note u klip koji se čuva u projektu.
