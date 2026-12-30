# Za programere

    cmake -S . -B build -DQP_BUILD_PLUGIN=OFF && cmake --build build && ctest --test-dir build   # samo engine
    cmake -S . -B build -DQP_JUCE_PATH=/putanja/do/JUCE                                           # lokalni JUCE

**Novi parametar:** dodaj red u `QP_SEQ_PARAMS` (`Core/Params.h`). Time dobija host automatizaciju, čuvanje, modulaciju (oznaka `M`) i zaključavanje u patern (oznaka `L`). Pročitaj ga u engine-u i dodaj u odgovarajuću sekciju u `UI/Pages.cpp`. Ne mijenjaj postojeće `id` vrijednosti: na njima počivaju sačuvani projekti.

**Novi generator:** modul u `Generative/`, poziv u `GenerativeEngine::apply`. Ako ima stanje, koristi `Replay` da skokovi ostanu tačni.

**Promjena formata stanja:** povećaj `kVersion` u `Serializer.cpp` i zadrži čitanje starih verzija.

**Testovi:** `qp_core_tests [dio naziva]` i `qp_plugin_tests <Quadraphase.vst3> [folder za slike stranica]`. Drugi učitava izgrađeni VST3 u pravi JUCE host.
