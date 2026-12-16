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
| Preamp | Off eller en av 9 preamp-modeller (se under) |
| Preamp gain | Hvor hardt preampen drives. Nivået kompenseres, så bare karakteren endres |
| Output | Utgangsnivå i dB |

All tekst i pluginen er på engelsk.

## Mikrofonbibliotek

Pluginen bruker kodenavn. Originalene nevnes bare her og i profilfilene (`inspiredBy`), for å
beskrive hvilken karakter profilen sikter mot. Produktnavn og varemerker tilhører sine eiere, og
prosjektet har ingen tilknytning til dem.

**Alle kurvene er foreløpig anslag** (`"basis": "estimate"`). De er satt opp fra allment kjente
trekk ved mikrofonene, ikke digitalisert fra produsentenes kurver og ikke målt. Når en profil
erstattes, settes `basis` til `"published"` (digitalisert fra produsentens frekvenskurve) eller
`"measured"` (egne målinger med `tools/measure`).

### Kildemikrofoner (inn)

Kildelisten har først 20 vanlige og rimelige mikrofoner, og deretter alle de 21 high-end-
mikrofonene. Da kan man også gå fra én god mikrofon til en annen, for eksempel fra LD-87 FET
eller LD-103 til LD-47 Tube. Begge profiler er anslag, så resultatet blir like godt som det
svakeste anslaget.

| Name in plugin | Character | Inspired by |
| --- | --- | --- |
| DYN-58 Vocal | Dynamic cardioid vocal mic: presence lift around 5 kHz, top-end roll-off | Shure SM58 |
| DYN-B58 Supercardioid | Dynamic supercardioid vocal mic: brighter presence than DYN-58 | Shure Beta 58A |
| DYN-835 Vocal | Dynamic cardioid vocal mic: smooth presence lift, top-end roll-off | Sennheiser e835 |
| DYN-57 Instrument | Dynamic cardioid instrument mic: midrange forward, early top-end roll-off | Shure SM57 |
| DYN-7 Broadcast | Dynamic cardioid broadcast mic: flat and smooth, gentle top-end roll-off | Shure SM7B |
| DYN-POD Podcast | Dynamic cardioid podcast mic: slightly full low mids, soft top | Rode PodMic |
| DYN-Q2 USB Dynamic | Budget dynamic USB/XLR mic: thin low end, presence lift, dull top | Samson Q2U |
| LDC-2020 | Budget cardioid condenser: bright upper mids and top | Audio-Technica AT2020 |
| LDC-2035 | Budget large-diaphragm condenser: presence and air lift | Audio-Technica AT2035 |
| LDC-NT1A | Budget large-diaphragm condenser: strong air lift around 12 kHz | Rode NT1-A |
| LDC-C1 | Budget large-diaphragm condenser: scooped mids, sharp upper treble peak | Behringer C-1 |
| LDC-990 | Budget large-diaphragm condenser: thin low end, bright 7 kHz peak | MXL 990 |
| LDC-X1 | Budget large-diaphragm condenser: presence and air lift | sE Electronics X1 A |
| USB-YETI | USB condenser: boxy low mids, presence lift, rolled-off top | Blue Yeti (cardioid mode) |
| USB-2020 | USB condenser: presence lift, top roll-off | Audio-Technica AT2020USB+ |
| USB-NT | USB condenser: mild presence and air | Rode NT-USB |
| PHONE Built-in | Omni MEMS phone mic: little bass, forward upper mids, dull top | Typical smartphone microphone |
| LAPTOP Built-in | Omni laptop mic: very thin, nasal, dull top | Typical laptop microphone |
| HEADSET Boom | Electret boom mic: thin low end, presence lift, limited top | Typical gaming headset boom mic |
| LAV Lavalier | Omni lavalier: slightly thin, lifted presence and air | Typical omni lavalier (electret) |

### Målmikrofoner (ut), 21 stk.

| Name in plugin | Character | Inspired by |
| --- | --- | --- |
| LD-47 Tube | Tube condenser: thick low mids, smooth and slightly dark top | Neumann U 47 |
| LD-47 FET | FET condenser: solid low end, forward presence, tight top | Neumann U 47 fet |
| LD-49 Tube | Tube condenser: full and rich with a soft, open top | Neumann M 49 |
| LD-67 Tube | Tube condenser: tamed lows, open presence, sweet air | Neumann U 67 |
| LD-87 FET | FET condenser: balanced with mild presence and air | Neumann U 87 Ai |
| LD-103 | Transformerless condenser: clean, strong air lift around 10 kHz | Neumann TLM 103 |
| LD-12 Tube | Tube condenser: airy top, lean midrange | AKG C12 |
| LD-414 XL2 | FET condenser: bright presence and air, vocal-forward | AKG C414 XLII |
| LD-414 XLS | FET condenser: neutral with gentle air | AKG C414 XLS |
| LD-251 Tube | Tube condenser: warm low end, open upper mids | Telefunken ELA M 251 |
| LD-800 Tube | Tube condenser: very bright and forward, modern pop vocal | Sony C-800G |
| LD-RC Tube | Tube condenser: full low end, lifted presence and top | Manley Reference Cardioid |
| SD-451 | Small-diaphragm condenser: crisp and bright, lean lows | AKG C451 B |
| SD-84 | Small-diaphragm FET condenser: natural, slight top lift | Neumann KM 84 |
| SD-184 | Small-diaphragm condenser: clean with a bright treble lift | Neumann KM 184 |
| RB-121 Ribbon | Ribbon, figure-8: smooth, dark top, natural low end | Royer R-121 |
| RB-44 Ribbon | Vintage ribbon, figure-8: big low end, very dark top | RCA 44-BX |
| RB-4038 Ribbon | Ribbon, figure-8: smooth mids, rolled-off top | Coles 4038 |
| DN-421 | Dynamic: punchy presence, tight low end | Sennheiser MD 421 |
| DN-20 | Dynamic broadcast mic: very low proximity effect, smooth top | Electro-Voice RE20 |
| DN-7 | Dynamic broadcast and vocal mic: flat, smooth and full | Shure SM7B |

### Preamper, 9 stk.

| Name in plugin | Character | Inspired by |
| --- | --- | --- |
| PRE-73 Class A | Discrete class A with input and output transformers: thick low end, rich 2nd harmonic | Neve 1073 |
| PRE-312 Op-amp | Discrete op-amp with transformer: fast, punchy midrange, odd harmonics | API 312 |
| PRE-TG Class A | EMI-style discrete class A: dark, thick and saturated, early top roll-off | Chandler Limited TG2 |
| PRE-ISA Transformer | Transformer-coupled class A: clean and open, extended top, gentle colour | Focusrite ISA One / ISA 428 |
| PRE-GR Clean | Transformerless, ultra-clean: no colour until pushed very hard | Grace Design m101 / m801 |
| PRE-737 Tube | Tube and class A discrete: hi-fi, airy top, smooth even harmonics | Avalon VT-737sp |
| PRE-4K Console | Console op-amp channel: tight, slightly bright, gritty when pushed | SSL 4000 E/G channel |
| PRE-610 Tube | Vintage tube console channel: warm low mids, soft top, rich 2nd harmonic | Universal Audio 610 |
| PRE-V76 Tube | Vintage broadcast tube amp: big low end, dark top, heavy saturation | Telefunken V76 |

Preampene har fire metningstyper: `classA` (asymmetrisk, mest 2. harmonisk), `tube` (mykere og
mer asymmetrisk), `opAmp` (hardere kne, mer 3. harmonisk) og `clean` (nesten lineær). `headroomDb`
sier hvor mye gain som skal til før trinnet metter tydelig.

Profilene ligger som JSON-filer i `profiles/source/`, `profiles/target/` og `profiles/preamp/`, og bygges inn i
pluginen. Rekkefølgen i menyen følger filnavnet. `gradientFactor` styrer nærhetseffekten
(0 = kule, 0,5 = nyre, 1 = åtte).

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
- alle 9 preamper holder nivået innen 3 dB, og rørtypene gir langt mer 2. harmonisk enn den rene
- samme high-end-mikrofon inn og ut er transparent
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
python -m mpe_measure fit --curve curve.csv --kind target --name "LD-12 Tube" \
    --inspired-by "AKG C12" --tube --asymmetry 0.12 --out ../../profiles/target/10-ld-12.json -v
```

`--gate-ms` styrer hvor mye av rommet som fjernes. 5 ms gir pålitelig kurve fra ca. 200 Hz og opp.
Bassen under det bør måles nærfelt eller i et større rom. Profilnavn skal være kodenavn på engelsk.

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
