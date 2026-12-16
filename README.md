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
| Kildemikrofon | Mikrofonen opptaket ble gjort med. «Ingen» hopper over de-emuleringen |
| Kildeavstand | Omtrentlig avstand fra kilden ved opptak, brukes til å fjerne nærhetseffekt |
| Målmikrofon | Mikrofonen opptaket skal låte som |
| Målavstand | Avstanden målmikrofonen skal «stå» på |
| Mikrofon-drive | Metning i målmikrofonens forsterkertrinn. 0 = helt rent |
| Preamp | Av, klasse A trafo (1073-type) eller op-amp og trafo (312-type) |
| Preamp-gain | Hvor hardt preampen drives. Nivået kompenseres, så bare karakteren endres |
| Utgang | Utgangsnivå i dB |

## Modeller i prototypen

Kildemikrofoner: dynamisk vokal (SM58-type), dynamisk instrument (SM57-type), billig kondensator
(AT2020/NT1-type).

Målmikrofoner: LD-12 (inspirert av AKG C12), LD-251 (inspirert av Telefunken ELA M 251),
LD-87 (inspirert av Neumann U 87), LD-800 (inspirert av Sony C-800G).

Kurvene ligger i `src/dsp/Profiles.h`. De er laget fra allment kjente trekk ved mikrofontypene og
skal erstattes av egne målinger i fase 2. Merkenavn brukes bare beskrivende. Produktnavn og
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

- nøytral kjede ikke endrer lyden
- kilde-EQ og invers opphever hverandre, og at inversen aldri løfter mer enn 6 dB
- nærhetseffekten gir 12–17 dB løft ved 100 Hz på 5 cm, og avtar med avstand
- klasse A-preampen domineres av 2. harmonisk og op-amp-preampen av 3. harmonisk
- ingen kombinasjon av ekstreme innstillinger gir NaN eller uendelige verdier
- latensen er lik uansett innstillinger

## Kjente begrensninger

- Profilene er ikke målt.
- Polarmønster og off-axis-farge er ikke modellert ennå.
- Bytte av mikrofon midt i avspilling kan gi et lite klikk.
- Grensesnittet er JUCEs standard parameterpanel.

## Neste steg

1. Lyttetest med egne opptak (fase 1-porten).
2. Python-skript for sweep-måling og eksport av profiler.
3. Leie studio og måle ekte mål- og kildemikrofoner (fase 2).
