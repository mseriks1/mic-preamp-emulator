# Mic Preamp Emulator (prototype)

En lydplugin som gir et opptak karakteren til en kjent mikrofon og en kjent preamp, og som kan
«transformere» et opptak fra en kjent, rimelig mikrofon til en high-end-mikrofon.

Dette er **fase 1** i planen: en DSP-prototype for å teste om ideen holder i en lyttetest.
Profilene er foreløpig **plassholdere**, ikke målinger.

## Signalkjede

```
inn -> kildemikrofon ut (begrenset invers EQ)
    -> nærhetseffekt: fjern kildens, legg på målets (avstand i cm)
    -> målmikrofon inn (EQ-profil)
    -> mikrofonens rør/FET-trinn (2x oversampling)
    -> preamp: inngangstrafo-filter, metning (4x oversampling), utgangsfilter
    -> utgangsnivå
```

| Parameter | Hva den gjør |
| --- | --- |
| Source mic | Mikrofonen opptaket ble gjort med. «None» hopper over de-emuleringen |
| Source distance | Omtrentlig avstand fra kilden ved opptak, brukes til å fjerne nærhetseffekt |
| Target mic | Mikrofonen opptaket skal låte som |
| Target distance | Avstanden målmikrofonen skal «stå» på |
| Mic drive | Metning i målmikrofonens forsterkertrinn. 0 = helt rent |
| Preamp | Off, Class A transformer (1073 type) eller Op-amp + transformer (312 type) |
| Preamp gain | Hvor hardt preampen drives. Nivået kompenseres, så bare karakteren endres |
| Output | Utgangsnivå i dB |

All tekst i pluginen er på engelsk.

## Modeller i prototypen

Kildemikrofoner: dynamisk vokal (SM58-type), dynamisk instrument (SM57-type), billig kondensator
(AT2020/NT1-type).

Målmikrofoner: LD-12 (inspirert av AKG C12), LD-251 (inspirert av Telefunken ELA M 251),
LD-87 (inspirert av Neumann U 87), LD-800 (inspirert av Sony C-800G).

Mikrofonprofilene ligger som JSON-filer i `profiles/source/` og `profiles/target/`, og bygges inn
i pluginen. Rekkefølgen i menyen følger filnavnet. De nåværende kurvene er laget fra allment kjente
trekk ved mikrofontypene (`"measured": false`) og skal erstattes av egne målinger i fase 2.
Preamp-modellene ligger i `src/dsp/Profiles.h`. Merkenavn brukes bare beskrivende. Produktnavn og
varemerker tilhører sine eiere, og prosjektet har ingen tilknytning til dem.

## Bygge

Krever CMake 3.22+ og en C++20-kompilator. JUCE 9.0.7 hentes automatisk.

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Pluginene havner i `build/MicPreampEmulator_artefacts/Release/` (VST3, AU på Mac, og en
standalone-app). Med en lokal JUCE-kopi: legg til `-DJUCE_SOURCE_DIR=/sti/til/JUCE`.

På Mac: kopier `Mic Preamp Emulator.vst3` til `~/Library/Audio/Plug-Ins/VST3/` og
`Mic Preamp Emulator.component` til `~/Library/Audio/Plug-Ins/Components/`.

GitHub Actions bygger og tester på macOS, Windows og Linux ved hver push, og legger pluginene ved
som nedlastbare filer under kjøringen.

## Tester

`tests/DspTests.cpp` sjekker blant annet at:

- profilene lastes fra JSON, og at ugyldige filer avvises
- nøytral kjede ikke endrer lyden
- kilde-EQ og invers opphever hverandre, og at inversen aldri løfter mer enn 6 dB
- nærhetseffekten gir 12–17 dB løft ved 100 Hz på 5 cm, og avtar med avstand
- klasse A-preampen domineres av 2. harmonisk og op-amp-preampen av 3. harmonisk
- ingen kombinasjon av ekstreme innstillinger gir NaN eller uendelige verdier
- latensen er lik uansett innstillinger

## Måle en mikrofon

`tools/measure` er et Python-verktøy som lager profiler fra målinger. Det trenger en høyttaler,
en kalibrert referansemikrofon (f.eks. Earthworks M23 eller Beyerdynamic MM1) og helst et dødt rom.

```bash
cd tools/measure
pip install -r requirements.txt

# 1. Lag sweep (spill av sweep.wav gjennom høyttaleren)
python -m mpe_measure sweep --out sweep.wav

# 2. Ta opp sweepen med testmikrofonen, så med referansemikrofonen i nøyaktig samme posisjon.
#    Bruk ca. 1 m avstand (profilene beskriver mikrofonen uten nærhetseffekt).

# 3. Regn ut responsen (høyttaleren trekkes fra via referansemikrofonen)
python -m mpe_measure analyze --test test.wav --reference ref.wav --calibration ref_cal.txt --out curve.csv

# 4. Tilpass EQ-ledd og skriv profil
python -m mpe_measure fit --curve curve.csv --kind target --name "LD-12 (inspired by AKG C12)" \
    --tube --asymmetry 0.12 --out ../../profiles/target/10-ld-12.json -v
```

`--gate-ms` styrer hvor mye av rommet som fjernes. 5 ms gir pålitelig kurve fra ca. 200 Hz og opp.
Bassen under det bør måles nærfelt eller i et større rom. Profilnavn skal være på engelsk.

Verktøyet har egne tester (`python -m pytest tools/measure/tests`) som blant annet sjekker at en
kjent mikrofonkurve gjenfinnes innen 1 dB gjennom en simulert høyttaler og romrefleksjon.

## Kjente begrensninger

- Profilene er ikke målt ennå.
- Polarmønster og off-axis-farge er ikke modellert ennå.
- Bytte av mikrofon midt i avspilling kan gi et lite klikk.
- Grensesnittet er JUCEs standard parameterpanel.

## Neste steg

1. Lyttetest med egne opptak (fase 1-porten).
2. Måle mikrofonene du har selv med `tools/measure`.
3. Leie studio og måle ekte mål- og kildemikrofoner (fase 2).
