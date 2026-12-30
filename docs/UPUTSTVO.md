# Uputstvo

## Povezivanje sa DAW-om

Quadraphase ne pravi zvuk. Šalje MIDI drugom instrumentu. Sekvenceri 1-4 na početku šalju na MIDI kanale 1-4.

- **Logic Pro:** ubaci AU verziju u slot *MIDI FX* iznad instrumenta.
- **Ableton Live, Cubase, Reaper:** učitaj VST3 kao instrument na posebnu traku. Na traci sa sintisajzerom izaberi Quadraphase kao MIDI ulaz i uključi monitoring.

Pokreni transport u DAW-u. Dugme **Play** pokreće plugin i kad DAW stoji.

## Main

Svaki red je jedan sekvencer: Run, patern, broj koraka, tempo, takt, podjela, smjer, glasovi, arpeđator i kanal. Klik na korak ga uključuje ili isključuje. **Edit** otvara detalje, a **Freeze** zamrzava petlju od 4 takta.

## Sequencer Editor

- **Steps:** klik upisuje notu, ponovni klik na istu je briše, desni klik gasi korak, točkić pomjera oktave. Za akorde izaberi *Click adds: Chord notes*. U polju *Edit* biraš šta mijenjaš: visinu, velocity, trajanje, vjerovatnoću, ratchet i ostalo. Ispod su Active, Accent, Tie, Skip i Condition.
- **Lock current settings:** patern pamti sva svoja podešavanja, uključujući arpeđator i generator. Dok je zaključan, kontrole za ta podešavanja na njega ne utiču.
- **Chain:** redosljed paterna. *Sequential* ostaje na posljednjem, *Loop* ponavlja, *One Shot* staje, *Manual* čeka **Next entry**.
- **Clock:** *DAW* prati host, *Independent* ima svoj BPM, *Ratio* je odnos prema tempu hosta (npr. 5:4). *Reset Bars* ponovo poravnava polimetriju.
- **Voice & MIDI:** Mono, Poly, Unison, kanali, MPE i kontroleri. Vrijednost -1 znači da se kontroler ne šalje.
- **Tuning:** 12/19/24/31/53-TET ili svoja tabela u centima ili razlomcima.
- **Feel & Morph:** humanizacija i prelaz između dva paterna.

## Arpeggiator

- *Sequencer Only:* arpeđator je isključen.
- *Arp Only:* svira akorde koje ti držiš.
- *Hybrid:* note sekvencera postaju akord za arpeđator. *External In* dodaje i tvoje note.

*Hold* zadržava akord do izabranog događaja. *Latch* svakom notom pali ili gasi taj ton.

## Generative

Uključi *Generative engine*, pa željene algoritme. *Trigger Combine* određuje kako se generisani ritam spaja sa upisanim. Isti *Seed* uvijek daje isti rezultat. *Evolve Seed* mijenja rezultat pri svakom startu i svakoj petlji hosta. *Constraints* (skala, opseg, velocity) važe i kad je generator ugašen.

## Modulation, Scenes, Export

- **Modulation:** 32 veze. Izvor je bilo koji sekvencer ili arpeđator, a cilj parametar bilo kog sekvencera.
- **Scenes:** 32 scene sa kompletnim stanjem. *Morph over N bars* postepeno prelazi u novu scenu. *Clear* odmah briše scenu.
- **MIDI Export:** pravi .mid fajl od sekvencera, paterna, lanca, scene ili arpeđatora.

**Panic** odmah gasi sve note.

## Ograničenja MIDI-ja i hostova

- Mikrotonalni akordi i unison detune traže *Channel Mode: MPE Zone* i MPE instrument, jer pitch bend u MIDI 1.0 važi za cijeli kanal. MPE zona ima najviše 15 kanala, pa toliko i glasova. Podesi više sekvencera na odvojene zone.
- VST3 ne prenosi MIDI Clock i Start/Stop poruke, pa *Clock out* tamo može biti bez efekta. AU host odlučuje sam.
- *Thru* propušta tvoje note neizmijenjene. Ako ista nota stiže i iz sekvencera na istom kanalu, mogu se međusobno prekinuti.
