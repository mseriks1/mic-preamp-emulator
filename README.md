# Mic Preamp Emulator (prototype)

En lydplugin som gir et opptak karakteren til en kjent mikrofon og en kjent preamp, og som kan
«transformere» et opptak fra en kjent, rimelig mikrofon til en high-end-mikrofon.

Dette er **fase 1** i planen: en DSP-prototype for å teste om ideen holder i en lyttetest.
Tretten mikrofonprofiler bygger nå på publiserte kurver eller ekte opptak (se `basis` i tabellene).
Resten, og alle preampene, er fortsatt anslag.

## Signalkjede

```
inn -> kildemikrofon ut (begrenset invers EQ)
    -> nærhetseffekt: fjern kildens, legg på målets (avstand i cm)
    -> målmikrofon inn (EQ-profil)
    -> målmikrofonens egenstøy (valgfritt)
    -> mikrofonens rør/FET-trinn og utgangstrafo, kalibrert mot produsentdata (2x oversampling)
    -> preamp: inngangstrafo-filter, metning (4x oversampling), utgangsfilter
    -> utgangsnivå
```

| Parameter | Hva den gjør |
| --- | --- |
| Source mic | Mikrofonen opptaket ble gjort med. «None» hopper over de-emuleringen |
| Source distance | Omtrentlig avstand fra kilden ved opptak, brukes til å fjerne nærhetseffekt |
| Target mic | Mikrofonen opptaket skal låte som |
| Target distance | Avstanden målmikrofonen skal «stå» på |
| Source level | Lydtrykket ved mikrofonen (dB SPL) som 0 dBFS svarer til. Styrer hvor hardt mikrofonens rør/FET-trinn og trafo drives. Standard 110 dB |
| Self-noise | Legger til målmikrofonens egenstøy på oppgitt nivå (dB-A), relativt til Source level |
| Preamp | Off eller en av 9 preamp-modeller (se under) |
| Preamp gain | Hvor hardt preampen drives. Nivået kompenseres, så bare karakteren endres |
| Output | Utgangsnivå i dB |

All tekst i pluginen er på engelsk.

## Mikrofonbibliotek

Pluginen bruker kodenavn. Originalene nevnes bare her og i profilfilene (`inspiredBy`), for å
beskrive hvilken karakter profilen sikter mot. Produktnavn og varemerker tilhører sine eiere, og
prosjektet har ingen tilknytning til dem.

Hver profil oppgir hva kurven bygger på (`basis`):

| basis | Betyr | Kilde i profilen |
| --- | --- | --- |
| `measured` | Egen måling med `tools/measure` (sweep mot kalibrert referansemikrofon) | Målefil |
| `published` | Digitalisert fra produsentens publiserte frekvenskurve | CSV i `tools/measure/published/` med lenke til produktside og diagram |
| `derived` | Avledet fra opptak med mikrofonen mot en mikrofon med kjent kurve | CSV med opptakene, ankermikrofonen og spredningen mellom opptak |
| `estimate` | Anslag fra allment kjente trekk, ikke målt | Ingen |

Alle profiler med kilde testes automatisk: EQ-en skal følge kildekurven innen 0,5 dB RMS
(`test_published_profiles_match_their_source_curve`). Produsentkurver er nominelle kurver for
modellen, ikke for hvert eksemplar, og eldre mikrofoner varierer mer fra eksemplar til eksemplar.

### Kildemikrofoner (inn)

Kildelisten har først 21 vanlige mikrofoner, og deretter alle de 27 high-end-mikrofonene. Da kan man
også gå fra én god mikrofon til en annen, for eksempel fra LD-87 FET eller LD-103 til LD-47 Tube.
Resultatet blir aldri bedre enn den svakeste av de to profilene, så se på `basis` for begge.

| Name in plugin | Character | Inspired by | Basis |
| --- | --- | --- | --- |
| DYN-58 Vocal | Dynamic cardioid vocal mic: presence lift around 5 kHz, top-end roll-off | Shure SM58 | estimate |
| DYN-B58 Supercardioid | Dynamic supercardioid vocal mic: brighter presence than DYN-58 | Shure Beta 58A | estimate |
| DYN-835 Vocal | Dynamic cardioid vocal mic: smooth presence lift, top-end roll-off | Sennheiser e835 | estimate |
| DYN-57 Instrument | Dynamic cardioid instrument mic: midrange forward, early top-end roll-off | Shure SM57 | estimate |
| DYN-7 Broadcast | Dynamic cardioid broadcast mic: flat and smooth, gentle top-end roll-off | Shure SM7B | estimate |
| DYN-POD Podcast | Dynamic cardioid podcast mic: slightly full low mids, soft top | Rode PodMic | estimate |
| DYN-Q2 USB Dynamic | Budget dynamic USB/XLR mic: thin low end, presence lift, dull top | Samson Q2U | estimate |
| LDC-2020 | Budget cardioid condenser: bright upper mids and top | Audio-Technica AT2020 | estimate |
| LDC-2035 | Budget large-diaphragm condenser: presence and air lift | Audio-Technica AT2035 | estimate |
| LDC-NT1A | Budget large-diaphragm condenser: strong air lift around 12 kHz | Rode NT1-A | estimate |
| LDC-C1 | Budget large-diaphragm condenser: scooped mids, sharp upper treble peak | Behringer C-1 | estimate |
| LDC-990 | Budget large-diaphragm condenser: thin low end, bright 7 kHz peak | MXL 990 | estimate |
| LDC-X1 | Budget large-diaphragm condenser: presence and air lift | sE Electronics X1 A | estimate |
| LDC-102 | Compact large-diaphragm condenser: neutral mids, presence lift from 6 kHz | Neumann TLM 102 | published |
| USB-YETI | USB condenser: boxy low mids, presence lift, rolled-off top | Blue Yeti (cardioid mode) | estimate |
| USB-2020 | USB condenser: presence lift, top roll-off | Audio-Technica AT2020USB+ | estimate |
| USB-NT | USB condenser: mild presence and air | Rode NT-USB | estimate |
| PHONE Built-in | Omni MEMS phone mic: little bass, forward upper mids, dull top | Typical smartphone microphone | estimate |
| LAPTOP Built-in | Omni laptop mic: very thin, nasal, dull top | Typical laptop microphone | estimate |
| HEADSET Boom | Electret boom mic: thin low end, presence lift, limited top | Typical gaming headset boom mic | estimate |
| LAV Lavalier | Omni lavalier: slightly thin, lifted presence and air | Typical omni lavalier (electret) | estimate |

### Målmikrofoner (ut), 27 stk.

| Name in plugin | Character | Inspired by | Basis |
| --- | --- | --- | --- |
| LD-47 Tube | Tube condenser: lean lows, smooth presence and air | Neumann U 47 | derived |
| LD-47 FET | FET condenser: K47 capsule like the U 47, forward presence around 3-7 kHz, very clean until it runs out of headroom, then clips abruptly | Neumann U 47 fet | derived |
| LD-49 Tube | Tube condenser: forward upper mids, soft and dark top | Neumann M 49 | derived |
| LD-67 Tube | Tube condenser: tamed lows, open presence, sweet air | Neumann U 67 | published |
| LD-87 FET | FET condenser: balanced with mild presence and air, output transformer that thickens loud low end | Neumann U 87 Ai | published |
| LD-103 | Transformerless condenser: flat mids, about +4 dB presence and air from 6 kHz, very low noise and very clean | Neumann TLM 103 | published |
| LD-67 FET | FET condenser voiced after the U 67: soft presence, gently rolled-off top | Neumann TLM 67 | published |
| LD-147 Tube | Tube condenser: upper-mid and air lift, slightly lean low end | Neumann M 147 Tube | published |
| LD-107 | Modern multi-pattern FET condenser: neutral with an air lift around 11 kHz | Neumann TLM 107 | published |
| LD-49 FET | Transformerless condenser: smooth mids, gentle presence and air | Neumann TLM 49 | derived |
| LD-149 Tube | Modern tube condenser: full low end, open and detailed top | Neumann M 149 Tube | derived |
| LD-67 Vintage Tube | Vintage tube condenser: slightly lean lows, open top | Neumann U 67 (vintage) | derived |
| LD-12 Tube | Tube condenser: airy top, lean midrange | AKG C12 | estimate |
| LD-414 XL2 | FET condenser: bright presence and air, vocal-forward | AKG C414 XLII | estimate |
| LD-414 XLS | FET condenser: neutral with gentle air | AKG C414 XLS | estimate |
| LD-251 Tube | Tube condenser: warm low end, open upper mids | Telefunken ELA M 251 | estimate |
| LD-800 Tube | Tube condenser: bright, glossy and forward with strong presence and air, very clean and quiet (cooled pentode), modern pop and hip-hop vocal | Sony C-800G | estimate |
| LD-RC Tube | Tube condenser: open, extended top and full low end, very low distortion from a feedback 12AX7 stage, nickel output transformer | Manley Reference Cardioid | estimate |
| SD-451 | Small-diaphragm condenser: crisp and bright, lean lows | AKG C451 B | estimate |
| SD-84 | Small-diaphragm FET condenser: natural, slight top lift | Neumann KM 84 | estimate |
| SD-184 | Small-diaphragm condenser: clean with a bright treble lift | Neumann KM 184 | estimate |
| RB-121 Ribbon | Ribbon, figure-8: smooth, slight presence bulge, rolled-off top octave, natural low end; bass distorts first at very high levels | Royer R-121 | estimate |
| RB-44 Ribbon | Vintage ribbon, figure-8: big low end, very dark top | RCA 44-BX | estimate |
| RB-4038 Ribbon | Ribbon, figure-8: smooth mids, rolled-off top | Coles 4038 | estimate |
| DN-421 | Dynamic: punchy presence, tight low end | Sennheiser MD 421 | estimate |
| DN-20 | Dynamic broadcast mic: very low proximity effect, smooth top | Electro-Voice RE20 | estimate |
| DN-7 | Dynamic broadcast and vocal mic: flat, smooth and full | Shure SM7B | estimate |

### Preamper, 9 stk.

| Name in plugin | Character | Inspired by |
| --- | --- | --- |
| PRE-73 Class A | Discrete class A with input and output transformers: thick low end, rich 2nd harmonic, clean until it is pushed, then thickens quickly | Neve 1073 |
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
- mikrofonen gir 0,5 % THD ved oppgitt maks lydtrykk, og lavt nivå er rent
- utgangstrafoen gir mer forvrengning i bassen enn i mellomtonen
- egenstøyen havner på oppgitt dB-A-nivå
- ingen kombinasjon av ekstreme innstillinger gir NaN eller uendelige verdier
- latensen er lik uansett innstillinger

## Mer enn frekvensrespons

En mikrofon er mer enn en EQ-kurve. Dette er med i modellen nå:

| Egenskap | Hvordan | Grunnlag |
| --- | --- | --- |
| Frekvensrespons | EQ-ledd tilpasset kurven (minimumfase, så fasen og ringingen ved resonanser følger med) | `basis` i profilen |
| Nærhetseffekt | Bassløft som avhenger av avstand og polarmønster | Fysikk (gradientandel), anslått per mikrofon |
| Forvrengning og nivåavhengighet | Rør (myk, mest 2. harmonisk) eller FET (hardere kne, mest 3. harmonisk). Kalibrert slik at mikrofonen gir 0,5 % THD ved produsentens oppgitte maks lydtrykk | `electronics.maxSplDb`, publisert for 13 mikrofoner |
| Utgangstrafo | Bassen under ca. 120 Hz går gjennom en kjernekurve, så kraftige basstoner får 3. harmonisk og litt komprimering | `electronics.transformer` (om mikrofonen har trafo er dokumentert, metningsnivået er anslag) |
| Egenstøy | Valgfri støy på oppgitt dB-A-nivå | `electronics.selfNoiseDbA`, publisert for 13 mikrofoner |

Det gir tydelige forskjeller som ikke synes i frekvenskurven. TLM 67 er bevisst laget med lav maks
lydtrykk (105 dB for 0,5 % THD), og TLM 49 likeså (110 dB), for å få et «vintage» preg, mens TLM 103
tåler 138 dB. U 67 (114 dB) og M 147 (114 dB) metter mye tidligere enn U 87 Ai (117 dB).

THD ved 1 kHz når en tone ved 0 dBFS svarer til gitt lydtrykk (fra `DspTests`):

| Mikrofon | 110 dB | 120 dB | 130 dB SPL |
| --- | --- | --- | --- |
| LD-47 Tube | 0,20 | 0,63 | 2,01 |
| LD-47 FET | 0,00 | 0,00 | 0,00 |
| LD-49 Tube | 0,09 | 0,28 | 0,89 |
| LD-67 Tube | 0,32 | 1,01 | 3,51 |
| LD-87 FET | 0,10 | 1,24 | 11,40 |
| LD-103 | 0,00 | 0,00 | 0,01 |
| LD-67 FET | 0,91 | 3,15 | 13,08 |
| LD-147 Tube | 0,32 | 1,00 | 3,29 |
| LD-107 | 0,00 | 0,00 | 0,00 |
| LD-49 FET | 0,50 | 1,67 | 6,36 |
| LD-149 Tube | 0,16 | 0,50 | 1,63 |
| LD-67 Vintage Tube | 0,32 | 1,00 | 3,23 |
| LD-12 Tube | 0,09 | 0,28 | 0,90 |
| LD-414 XL2 | 0,00 | 0,00 | 0,00 |
| LD-414 XLS | 0,00 | 0,00 | 0,00 |
| LD-251 Tube | 0,16 | 0,50 | 1,58 |
| LD-800 Tube | 0,04 | 0,11 | 0,49 |
| LD-RC Tube | 0,00 | 0,00 | 0,02 |
| SD-451 | 0,00 | 0,00 | 0,04 |
| SD-84 | 0,01 | 0,06 | 0,54 |
| SD-184 | 0,00 | 0,00 | 0,01 |

Ikke med ennå:

- **Off-axis-farge og polarmønster.** Neumann publiserer polardiagrammer som kan digitaliseres på
  samme måte som frekvenskurvene. Det gir romlyd og lekkasje riktig farge.
- **Målt transientrespons.** Sweep-pipelinen gir impulsrespons; neste steg er å bruke den direkte
  (inkludert fase som ikke er minimumfase) i stedet for bare EQ-ledd.
- **Rør-mikrofonenes metning i detalj** (andel 2./3. harmonisk, «sag» ved transienter). Kurveformen er
  typisk for rør og FET, men bare nivået (0,5 % ved maks SPL) er kalibrert. Sweep med økende nivå i
  et studio måler resten.
- **Preampene** er fortsatt anslag. De har nivåavhengig metning og trafo-bass, men er ikke målt.

### Mikrofon for mikrofon: kretsmodeller

Hver mikrofon modelleres etter hvert som en kjede av egne trinn (`model` i profilen), én om gangen.

**U 67 (LD-67 Tube og LD-67 Vintage Tube), ferdig først:**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Kapsel K 67 | Frekvensrespons fra publisert kurve (reissue) eller avledet fra opptak (vintage), nærhetseffekt som nyre | Neumann-kurve, VK-opptak |
| Kapselens diskant inn i røret | Kapselens diskantløft treffer EF 86-røret *før* forsterkerens de-emphasis (+10 dB høyhylle ved 6 kHz inn, like mye ut). S-lyder og diskant driver derfor røret hardere enn mellomtonen | Forsterkeren er kalibrert til ca. -10 dB ved 15 kHz mot 1 kHz ([byggeguide](https://microphonediy-build.vercel.app/d67)); mengden er anslag |
| EF 86-trinnet | Rørkurve med 2. harmonisk, kalibrert til 0,5 % THD ved 114 dB SPL | [Neumann-manual](https://www.fullcompass.com/common/files/40190-U67UserManual.pdf): maks SPL 114 dB, maks utgang -10 dBu |
| Arbeidspunkt | Etter kraftige topper forskyves rørets arbeidspunkt (gitterstrøm), med mer 2. harmonisk i ca. 80 ms | Anslag |
| Strømforsyning NU 67 | 210 V, under 1 mA, zenerregulert: bare litt «sag» (0,3 dB, vintage 0,4 dB) på store utsving | Manualen; mengden er anslag |
| Utgangstrafo BV 12 | Bassmetning ved høye nivåer; motkobling via tertiærvikling | [recordinghacks](https://recordinghacks.com/microphones/Neumann/U-67) |
| Egenstøy | 17 dB-A (vintage anslått til 19) | Manualen |

Testen `LD-67 Tube: s-lyder driver røret hardere` sjekker at 8 kHz gir minst 6 dB mer 2. harmonisk
enn 1 kHz ved samme utgangsnivå.

Lytteeksempler (i prosjektmappen `lytteeksempler-u67/`): ekte U 87 Ai (utgangspunkt), ekte U 67
vintage, og U 87-opptaket gjennom LD-67 Vintage Tube med Character 100 %, 200 % og hardt drevet
(Source level 124 dB). Lag dine egne med `MpeRender` (bygges sammen med testene):

```bash
./build/MpeRender_artefacts/Release/MpeRender --in u87.wav --out u67.wav --source "LD-87 FET" \
    --target "LD-67 Vintage Tube" --source-distance 20 --target-distance 20 --level 110 --character 100
```

**U 47 (LD-47 Tube), ferdig som nummer to:**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Kapsel M 7/K 47 | Frekvensrespons avledet fra VK-opptakene (U 47 vintage mot U 87 Ai) | VK-opptak |
| VF 14 som triode | Svært lav anodespenning (ca. 35 V, 0,5 mA, fast forspenning -1,1 V fra glødestrømmen). Nesten bare 2. harmonisk. 0,5 % THD ved ca. 109,5 dB SPL, slik at 110 dB gir 0,7–0,8 % | [Phaedrus](https://www.phaedrus-audio.com/VF14M_story.htm) (Neumanns datablad: under 0,8 % ved 110 phon), [driftspunkt](https://medias.audiofanzine.com/files/journey-into-the-legend-of-the-u47-477708.pdf) |
| Ingen motkobling, ingen de-emphasis | I motsetning til U 67 metter U 47 likt over hele frekvensområdet | Kretsbeskrivelsene over |
| Gitterstrøm | Den lave anodespenningen gir gitterstrøm tidlig (fra ca. 25 % av maks-nivået): arbeidspunktet flytter seg i ca. 150 ms, og kapselen belastes slik at bassen synker opptil 1,5 dB på kraftige partier | Phaedrus beskriver at gitterstrøm «suger ladning» fra kapselen og gir bassltap; mengden er anslag |
| Strømforsyning NG/NN 47 | Uregulert 105 V, avhenger av nettspenningen: mer sag (0,6 dB) og tregere (250 ms) enn U 67 | Audiofanzine-artikkelen; mengden er anslag |
| Utgangstrafo BV 8 | Bassmetning ved høye nivåer | Wikipedia (GN 8/BV 8) |

Tester: 2. harmonisk ligger 40 dB over 3., LD-47 Tube forvrenger 9 dB mer enn LD-67 Tube ved 112 dB
SPL, og kraftig bass mister ca. 0,6 dB i forhold til mellomtonen.

Mot de ekte opptakene (tonal balanse, U 87-opptaket gjennom LD-47 Tube): kvinnevokal 1,18 dB RMS
fra ekte U 47 (U 87 uendret: 1,25), mannsvokal 2,96 dB (U 87 uendret: 3,70). Lytteeksempler ligger
i `lytteeksempler-u47/`.

**M 49 (LD-49 Tube), ferdig som nummer tre:**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Kapsel M 7, senere K 47/K 49 | Frekvensrespons avledet fra VK-opptakene (M 49 vintage mot U 87 Ai) | VK-opptak |
| AC 701 k-triode | Indirekte oppvarmet subminiatyr-triode, 120 V anode, under 1 mA. 0,5 % THD ved 125 dB SPL | [Neumann M 49 V-datablad](https://www.bhphotovideo.com/lit_files/869697.pdf) |
| Motkobling | Global motkobling med fast lavkutt (5 MΩ) og en shuntkondensator som kutter toppen. Kapselens diskant treffer røret før kuttet (+4 dB høyhylle ved 10 kHz inn, like mye ut) | [German Masterworks](https://articles.germanmasterworks.com/galleryofgreats/neumann-m49); mengden er anslag |
| Arbeidspunkt | Høyere anodespenning enn U 47, så gitterstrøm kommer først ved halvt maks-nivå og er mildere | Anslag |
| Strømforsyning NN 48 med fjernstyrt mønster | Polarisasjonen kommer fra forsyningen via en strømbegrenset 120 V-linje: kraftige partier trekker den ned, så forsterkning og headroom synker mer (0,8 dB, 200 ms) enn i U 67 | Databladet (strømbegrenset); mengden er anslag |
| Utgangstrafo BV 11 | Humbucking-trafo med 4 dB mer utgang enn forgjengeren; bassmetning ved høye nivåer | German Masterworks |
| Egenstøy | 20 dB-A (nyutgaven) | Databladet |

Test: ved fullt nivå synker forsterkningen ca. 0,3 dB mer enn i LD-67 Tube.

Mot de ekte opptakene: kvinnevokal 2,43 dB RMS fra ekte M 49 (U 87 uendret: 3,30), mannsvokal
2,81 dB (U 87 uendret: 3,15). Lytteeksempler ligger i `lytteeksempler-m49/`.

**ELA M 251 (LD-251 Tube), ferdig som nummer fire.** Her finnes ingen ekte opptak å sammenligne
med, så profilen bygger på dokumentasjon alene og er merket som anslag.

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Kapsel CK12 | Kantterminert, 6 µm Mylar. Kurven følger originalbrosjyren: bred stigning fra 3 til 15 kHz med topper rundt 5 og 12 kHz (ca. +3 og +5 dB her, dB-tallene er anslag), litt fylde i nedre mellomtone | [Sound On Sound](https://www.soundonsound.com/reviews/golden-age-premier-ela-m251e) om brosjyren |
| 6072 / AC 701 k-triode | Katodeforspenning (selvforspent), som holder arbeidspunktet stabilt: lite «pust» etter topper. 0,5 % THD anslått til 125 dB SPL, som andre 120 V-trioder fra perioden | [Vintage King](https://vintageking.com/pages/telefunken-ela-m-250-251-microphone), [recordinghacks](https://recordinghacks.com/microphones/Telefunken-USA/Ela-M-251) |
| Ingen dokumentert de-emphasis | Forvrengningen er lik over hele frekvensområdet | Kretsbeskrivelsene over |
| Utgangstrafo Haufe T 14/1 | Ca. 14:1, bassmetning ved høye nivåer | recordinghacks |
| Strømforsyning | Uregulert forsyning fra perioden er antatt: moderat sag (0,5 dB, 200 ms) | Anslag |

Test: kurven har topp rundt 5 kHz og en større rundt 12 kHz. Lytteeksempler ligger i
`lytteeksempler-ela251/`, med emulert U 47 til sammenligning.

**C12 (LD-12 Tube), ferdig som nummer fem.** Ingen ekte opptak å sammenligne med; alt er merket som anslag.

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Kapsel CK12 | Samme kapsel som ELA M 251, men mindre hode og annen grill: luftig topp rundt 11–12 kHz, slankere mellomtone enn 251, og avrulling over 15 kHz (katalogen oppgir 30 Hz–15 kHz) | [recordinghacks](https://recordinghacks.com/microphones/akg-acoustics/c-12) |
| 6072 med fast forspenning | Originalen har fast forspenning (251 og nyutgaven har katodeforspenning), så arbeidspunktet flytter seg mer etter topper: mer 2. harmonisk over maks-nivået | [Telefunken Elektroakustik](https://www.telefunken-elektroakustik.com/products/c12) |
| Strømforsyning N12 med S12-boks | Ni mønstre stilles med polarisasjonsspenningene fra forsyningen, så polarisasjonen synker litt på kraftige partier (0,7 dB) | recordinghacks; mengden er anslag |
| Utgangstrafo V2148, senere T 14 | Bassmetning ved høye nivåer | recordinghacks |

Test: like over hvert sitt maks-nivå gir LD-12 Tube ca. 3 dB mer 2. harmonisk enn LD-251 Tube.
Lytteeksempler ligger i `lytteeksempler-c12/`, med emulert ELA M 251 til sammenligning.

**Sony C-800G (LD-800 Tube), ferdig som nummer seks.** Ingen ekte opptak å sammenligne med.
Elektronikktallene er regnet fra Sonys spesifikasjoner, resten er anslag.

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Dobbel stormembran | Lys og fremoverlent: nærvær rundt 3,5 kHz, mer ved 7 kHz og en tydelig topp rundt 11 kHz (dB-tallene er anslag); avrulling over 17 kHz fordi spesifikasjonen stopper på 18 kHz | [Sony](https://pro.sony/en_CA/products/studio-microphones/c-800g), [Sound On Sound](https://www.soundonsound.com/reviews/golden-age-premier-ga-800g) |
| 6AU6A-pentode | Pentode i stedet for triode: mer symmetrisk kurve, så 3. harmonisk ligger mye nærmere 2. enn i triodemikrofonene. 0,5 % THD ved 131 dB SPL og egenstøy 18 dB-A, regnet fra 76 dB S/N og 113 dB dynamikk | Sony |
| Peltier-kjøling | Røret holdes på fast temperatur: forspenningen flytter seg nesten ikke på topper (lite «pust») | Sony |
| Rørdrevet strømforsyning | Litt sag (0,4 dB, 180 ms) | Sound On Sound; mengden er anslag |
| Ingen utgangstrafo dokumentert | Ingen trafometning | Sony |

Test: LD-800 Tube har ca. 19 dB mer 3. harmonisk i forhold til 2. enn LD-67 Tube, og 2. harmonisk
vokser mindre over maks-nivået enn i LD-12 Tube. Lytteeksempler ligger i `lytteeksempler-c800g/`,
med emulert C12 til sammenligning.

**Manley Reference Cardioid (LD-RC Tube), ferdig som nummer sju.** Ingen ekte opptak å sammenligne
med. Egenstøyen er regnet fra brukermanualen, resten er anslag.

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Senterfestet 1"-kapsel, 6 µm, enkeltsidig aktiv | Åpen og utstrakt topp (nærvær 5 kHz, luft over 10 kHz), fyldig bunn; 10 Hz–30 kHz | [Manual](https://c3.zzounds.com/media/Manley_Reference_Tube_Microphones_Manual-541d9ab93da1ff5b1e50e481ab856799.pdf) |
| 12AX7 med negativ tilbakekobling | Begge triodene som ett forsterkertrinn med tilbakekobling (paden endrer tilbakekoblingen), modellert med tilbakekoblingskurven (14 dB, anslag): svært lav og nesten symmetrisk forvrengning ved vanlige nivåer. Maks-nivå anslått til 135 dB SPL (manualen oppgir 150 dB for kapselen) | Manual (THD <0,05 % ved -40 dBV) |
| Manley 7227-utgangstrafo | Nikkelkjerne, bifilar, mu-metall: mild bassmetning fra ca. 128 dB SPL | Manual; nivået er anslag |
| Lineær PSU1 | Godt regulert, lite sag (0,2 dB) | Manual |
| Egenstøy | -101 dBV A-veid ved 17 mV/Pa gir 28 dB-A | Manual |

Test: ved 110 dB SPL har LD-RC Tube ca. 22 dB mindre 2. harmonisk enn LD-67 Tube, og trafoen gir
mye mer forvrengning ved 50 Hz enn ved 1 kHz når den drives hardt. Lytteeksempler ligger i
`lytteeksempler-manley-rc/`, med emulert C-800G til sammenligning.

**FET-mikrofonene U 47 fet, U 87 Ai og TLM 103, ferdig som nummer åtte til ti.** Nytt i modellen:
negativ tilbakekobling (`model.feedbackDb`). Et tilbakekoblet trinn er nesten helt rett til det går tomt,
og knekker så brått; tilbakekoblingen tar også ned asymmetrien, så 2. harmonisk kommer først nær taket.
Kalibreringen til 0,5 % THD ved oppgitt maks-nivå gjelder fortsatt. Brukt på U 47 fet, TLM 103 og Manley RC.

| Mikrofon | I modellen | Grunnlag |
| --- | --- | --- |
| U 47 fet (LD-47 FET) | K 47/49-kapsel (samme som U 47). 2N3819-FET inn i en diskret op-amp av fem transistorer med tilbakekobling (padden virker ved å øke tilbakekoblingen), 20 dB anslått. Regulert 43 V-skinne fra phantom (0,5 mA), så ingen sag. Utgangstrafo. 137 dB / 18 dB-A | [Sound On Sound](https://www.soundonsound.com/reviews/neumann-u47-fet), Neumann |
| U 87 Ai (LD-87 FET) | K 870-kapsel. FET-impedansomformer og utgangstrafo; trafoen metter i bassen fra ca. 124 dB SPL (anslag). Går på 48 V phantom med bare 0,8 mA gjennom 6,8 kΩ, så kraftige partier trekker forsyningen litt ned (0,3 dB, anslag). 0,5 % THD ved 117 dB, 12 dB-A | [Neumann-datablad](https://cf3.zzounds.com/media/cata0144-d69be45ec5d2a7589799aa37b50af4bb.PDF), [Wikipedia](https://en.wikipedia.org/wiki/Neumann_U_87) |
| TLM 103 (LD-103) | K 103-kapsel: fremre halvdel av K 87/K 870, fast nyre. Trafoløs utgang, så ingen trafometning; svært ren til trinnet klipper (tilbakekobling 12 dB, anslag). 138 dB / 7 dB-A | [Sound On Sound](https://www.soundonsound.com/reviews/neumann-tlm103), Neumann |

Tester: LD-47 FET har et mye brattere knekk enn LD-87 FET (3. harmonisk stiger 41 dB mer fra 6 dB
under til 6 dB over maks), og ved 50 Hz og 125 dB SPL gir LD-87 FET tydelig trafoforvrengning som
den trafoløse LD-103 ikke har.

Sjekk mot VK-opptakene (tonal forskjell til ekte mikrofon, uendret U 87 Ai → emulert):

| Mål | Kvinne | Mann |
| --- | --- | --- |
| TLM 103 | 1,80 → 1,57 dB | 2,69 → 2,59 dB |
| U 47 fet | 2,01 → 1,85 dB | 1,45 → 1,16 dB |

Begge går riktig vei, men forbedringen er liten. Det meste av restavviket er forskjell mellom
opptakene (ulike tagninger), og U 47 fet-kurven er avledet fra de samme opptakene, så den sjekken er
ikke uavhengig. Lytteeksempler i `lytteeksempler-fet/`, med ekte og emulert side om side.

**Resten av FET-mikrofonene.** Nytt i modellen: `fet-soft`, FET-elektronikk med bevisst rørlik
lydkrets. Neumann oppgir for TLM 67 0,5 % THD ved 105 dB og 5 % ved 125 dB SPL, og for TLM 49
0,5 % ved 110 og 5 % ved 129 dB: THD stiger omtrent proporsjonalt med nivået, som i et rør, ikke
med kvadratet som i en vanlig FET. Modellen treffer 5 % innenfor testens grenser (3–8 %).

| Mikrofon | I modellen | Grunnlag |
| --- | --- | --- |
| TLM 67 (LD-67 FET) | K 67-kapsel som U 67/U 87 Ai, trafoløs FET med rørlik metning (fet-soft), mest 2. harmonisk | [Neumann](https://www.neumann.com/en-gb/products/microphones/tlm-67/) |
| TLM 49 (LD-49 FET) | K 47-kapsel som U 47/M 49, trafoløs FET med bevisst myk metning (fet-soft) | [Neumann](https://www.neumann.com/en-us/products/microphones/tlm-49-set) |
| TLM 107 (LD-107) | Moderne dobbelmembran, fem mønstre, trafoløs, 141 dB; ren til klipp (tilbakekobling 16 dB, anslag) | [Neumann](https://www.neumann.com/en-gb/products/microphones/tlm-107/) |
| C414 XLII / XLS (LD-414 XL2/XLS) | Dobbelmembran i CK12-tradisjonen, ni mønstre, trafoløs, 140 dB / 6 dB-A; XLII med nærværsløft | AKG-spesifikasjoner |
| C451 B (SD-451) | Samme akustikk som CK 1 fra C 451 E (1969), trafoløs; 0,5 % THD ved 135 dB, 18 dB-A. Headroom avhenger av phantom-spenningen, så litt sag | [AKG-datablad](https://cf3.zzounds.com/media/c451b-2df92a135114fd72357fc3647e86a8ee.pdf) |
| KM 84 (SD-84) | KK 84-kapsel (20 mm, krysset slisse), fet 80-elektronikk med utgangstrafo (1966–1992), 130 dB / 17 dB-A; trafometning fra ca. 126 dB (anslag) | [recordinghacks](https://recordinghacks.com/microphones/Neumann/KM-84) |
| KM 184 (SD-184) | Trafoløs etterfølger, 138 dB / 13 dB-A, ren til klipp | [Neumann](https://www.neumann.com/en-us/products/microphones/km-184-series-180) |

Tester: TLM 67 gir ca. 6 % THD ved 125 dB og TLM 49 ca. 5 % ved 129 dB; KM 84 har trafoforvrengning
i bassen som KM 184 ikke har.

Sjekk mot VK-opptakene:

| Mål | Kvinne | Mann |
| --- | --- | --- |
| TLM 49 | 1,81 → 1,64 dB | 2,27 → 1,99 dB |
| TLM 67 | 2,89 → 2,95 dB | 1,26 → 1,50 dB |

TLM 49 går riktig vei. TLM 67 blir litt verre enn uendret U 87; TLM 67 og U 87 Ai har samme kapsel,
så forskjellen er liten i utgangspunktet, og tagningene skiller mer enn mikrofonene. Lytteeksempler i
`lytteeksempler-tlm67-tlm49/`.

**Feilretting**: EQ-kaskaden hadde plass til 16 ledd, og når kilde-inversen og målkurven til sammen
hadde flere, ble de siste leddene kuttet uten varsel. Det rammet blant annet LD-87 FET som kilde mot
LD-47 Tube, LD-49 Tube, LD-67 Vintage Tube, LD-149 Tube, LD-47 FET og LD-49 FET. Kaskaden har nå
32 ledd, og en test sjekker at alle kombinasjoner får plass. Tallene og lytteeksemplene over er laget
på nytt etter rettingen.

**Båndmikrofonene R-121, RCA 44 og Coles 4038.** Nytt i modellen: båndets utsving
(`model.ribbonExcursionDb`, `model.ribbonResonanceHz`). Over grunnresonansen går utsvinget som 1/f,
så bassen forvrenger lenge før diskanten. AEA oppgir for R44 (gjenskaping av RCA 44) 165 dB SPL for
1 % 3. harmonisk over 1 kHz; med 1/f blir det ca. 137 dB ved 40 Hz, som er tallet modellen bruker.
Utgangstrafoen ligger i tillegg, som før.

| Mikrofon | I modellen | Grunnlag |
| --- | --- | --- |
| Royer R-121 (RB-121 Ribbon) | 2,5 µm aluminiumsbånd, passiv, liten opptrappingstrafo (300 Ω, 2 mV/Pa). Flat 80 Hz–1 kHz, ca. 1 dB nærværsbule 1,5–7 kHz, myk avrulling i øverste oktav. Utsving 1 % ved ca. 137 dB / 40 Hz (Royer: 135 dB over 30 Hz) | [Sound On Sound](https://www.soundonsound.com/reviews/royer-r121) |
| RCA 44-BX (RB-44 Ribbon) | Stort korrugert bånd med lavest resonans (anslått 18 Hz), utgangstrafo. Utsving 1 % ved 137 dB / 40 Hz, avledet fra AEA R44 | [AEA R44-datablad](https://cf3.zzounds.com/media/Spec_Sheet-b76ce3661fa994ca7a8e7b0cd268a956.pdf) |
| Coles 4038 (RB-4038 Ribbon) | BBC-konstruksjon fra 1953, 300 Ω, -65 dBV/Pa, flat ca. 30 Hz–15 kHz med dempet diskant. Utsving og resonans er anslag | [Wikipedia](https://en.wikipedia.org/wiki/Coles_4038) |

Test: ved 137 dB SPL gir RB-44 tydelig 3. harmonisk ved 40 Hz (bånd og trafo til sammen), mens 1 kHz
er nesten ren. Ingen ekte båndopptak å sammenligne med. Lytteeksempler i `lytteeksempler-baand/`.

Ikke med ennå: at bånd- og dynamiske mikrofoner taper bass og diskant mot preamper med lav
inngangsimpedans. Det kommer med preampene, siden det avhenger av begge.

## Preamp for preamp: kretsmodeller

Preampene får samme behandling som mikrofonene: en kretsmodell kalibrert mot produsentens tall
(`circuit` i profilen). Nivåreferanse: et signal på -18 dBFS gir 0 dBu ut ved Preamp gain 10 dB, og
hver dB gain gir 1 dB mer ut. Forsterkertrinnet kalibreres så det gir oppgitt THD ved oppgitt
utgangsnivå og når taket ved maks utgangsnivå. THD deles i 2. harmonisk (et kvadratisk ledd som
stiger med nivået, typisk for klasse A og rør) og odde harmoniske fra taket. Utgangstrafoen metter i
bassen. Mikrofonens utgangsimpedans mot preampens inngangsimpedans former klangen: bånd og
dynamiske mikrofoner har høy impedans ved resonansen og i diskanten og taper der mot lav
inngangsimpedans, mens aktive kondensatorer nesten ikke påvirkes. Impedanskurvenes form er anslag.

**Neve 1073 (PRE-73 Class A), ferdig som nummer én.**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Inngang | Inngangstrafo, 1200 Ω (Hi-stillingen; Lo er 300 Ω). En R-121 taper ca. 4 dB ved båndresonansen mot 1200 Ω | [Manual](https://vintageking.com/cdn/shop/files/neve-1073n-manual.pdf) |
| Klasse A-forsterker | 0,07 % THD ved +20 dBu ut, tak over +26 dBu; 90 % av THD som 2. harmonisk (anslag, typisk enkeltendet klasse A) | Manual |
| Utgangstrafo | Metter i bassen; satt til +33 dBu for 1 % ved 50 Hz, slik at 50 Hz holder seg innenfor 0,07 % ved +20 dBu som manualen krever | Manual (grensen), nivået er avledet |
| Båndbredde | ±0,5 dB 20 Hz–20 kHz, -3 dB ved 40 kHz | Manual |

Tester: 0,06 % THD ved +20 dBu (1 kHz), 0,08 % ved 40 Hz, mest 2. harmonisk, nær 6 % ved +27 dBu.
Lytteeksempler i `lytteeksempler-neve1073/`: emulert U 67 Vintage uten preamp og gjennom 1073 ved gain
10, 22 og 30, og R-121 uten og med 1073.

**API 312 (PRE-312 Op-amp), ferdig som nummer to.**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Inngangstrafo | Ca. 1:7, gir mye av forsterkningen (nyere: API 2516). Inngangsimpedans 1500 Ω (anslag) | [Sound On Sound](https://www.soundonsound.com/reviews/api-312) |
| 2520 diskret op-amp | Tak ved +31 dBu (publisert). Kneet er satt skarpt (anslag), siden referansepunktet ligger 27 dB under taket. Lav forvrengning er 2. harmonisk; 0,02 % ved +4 dBu (anslag under publisert 0,03 % THD+N ved 60 dB gain, der støyen utgjør mye) | Sound On Sound |
| Utgangstrafo API 2503 | Kvadrifilar, 1:3; bassmetning fra ca. +33 dBu (anslag) | Sound On Sound |

Tester: mest 2. harmonisk ved +4 dBu, og forholdet H3/H2 øker kraftig ved +28 dBu (som anmelderen
målte: fra 2. mot 3. harmonisk når nivået stiger); ved +20 dBu er den renere enn 1073 (0,12 % mot
1073s metning nærmere taket). Lytteeksempler i `lytteeksempler-api312/`, med 1073 til sammenligning.

**Chandler TG2 (PRE-TG Class A), ferdig som nummer tre.** Navnet i pluginen er beholdt, men
utgangen er push-pull, så karakteren er mest odde harmoniske.

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Inngang | Carnhill-inngangstrafo. Stillingen «1200 Ω» belaster i praksis med ca. 2200 Ω (målt; «300 Ω» gir 640 Ω), modellen bruker 2200 Ω | [Sound On Sound](https://www.soundonsound.com/reviews/chandler-limited-tg2-500), [Chandler](https://www.bhphotovideo.com/lit_files/790219.pdf) |
| Forsterker | Diskret silisium etter EMI TG12428: BC214/BC184-par inn, push-pull utgang. Klipper ved ca. +27 dBu (målt). Forvrengningen stiger gradvis og er mest odde («transistor fizz»); 0,15 % ved +20 dBu og 30 % 2. harmonisk er anslag | Sound On Sound |
| Utgangstrafo Altran 4339 | Luftgap i kjernen, metter sent (anslag +34 dBu) | Sound On Sound |
| Frekvensgang | ±1 dB 50 Hz–12 kHz, -3 dB ved 20 Hz; en topp på 2,5 dB ved 25 kHz er tilnærmet med en liten hylle i toppen | Sound On Sound |

Den gamle profilen hadde -2,5 dB ved 11 kHz, som ikke stemmer med målingen, og er rettet. Tester:
mest 3. harmonisk ved +20 dBu, og ca. 15 ganger mer forvrengning enn API 312 ved +26 dBu (lavere tak).
Lytteeksempler i `lytteeksempler-tg2/`, med API 312 til sammenligning.

**Focusrite ISA One / 428 (PRE-ISA Transformer), ferdig som nummer fire.**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Inngang | Lundahl LL1538-inngangstrafo med Zobel-nettverk. Impedansbryter 600 Ω / 1,4 kΩ (ISA, brukt her) / 2,4 kΩ / 6,8 kΩ | [Sound On Sound](https://www.soundonsound.com/reviews/focusrite-isa-one), [Focusrite](https://us.focusrite.com/mic-pres/isa-one/specifications) |
| Forsterker | ISA 110-konstruksjonen (Rupert Neve-arv), bedre enn 0,001 % THD ved 1 kHz og 30 dB gain. Maks utgangsnivå er ikke publisert (+26 dBu anslått), kneet er satt skarpt (tilbakekoblet) | Sound On Sound |
| Utgang | Elektronisk, ingen utgangstrafo dokumentert | |
| Frekvensgang | -3 dB ved 16 Hz og 118 kHz; den gamle profilens små EQ-løft er fjernet | Sound On Sound |

**Grace Design m101 (PRE-GR Clean), ferdig som nummer fem.**

| Trinn | I modellen | Grunnlag |
| --- | --- | --- |
| Inngang | Trafoløs, fullt balansert, 8,1 kΩ (båndmodus 20 kΩ). En R-121 taper under 1 dB | [Manual](https://www.mcgill.ca/library/files/library/m101_manual_reva.pdf) |
| Forsterker | Transimpedans, ingen elektrolytter i signalveien. Maks +25 dBu ved 0,1 % THD (det setter kneet), under 0,00085 % THD+N ved +20 dBu | Manual |
| Frekvensgang | -3 dB ved 4,5 Hz og 390 kHz (EQ-motoren går ned til 10 Hz) | Manual |

Tester: ISA ca. 0,001 % ved +4 dBu; Grace 0,001 % ved +20 dBu og 0,1 % ved +25 dBu. Lytteeksempler i
`lytteeksempler-isa-grace/`: U 67 Vintage gjennom ISA, Grace og 1073 ved samme gain, og R-121 gjennom
Grace (8,1 kΩ) og TG2 (2,2 kΩ).

**Avalon VT-737sp (PRE-737 Tube), nummer seks.** Trafobalansert inngang (850 Ω), to kaskadekoblede
dobbeltrioder med lite tilbakekobling, så en diskret klasse A-utgang, DC-koblet uten utgangstrafo.
Maks +30 dBu, THD 0,5 % (uten oppgitte betingelser; lagt 2 dB under maks, anslag), ±0,5 dB 10 Hz–120 kHz.
Den gamle profilens diskantløft hører til EQ-delen, ikke preampen, og er fjernet. Test: 2. harmonisk
stiger ca. 1 dB per dB nivå, som i et rør. [Manual](https://www.barryrudolph.com/recall/manuals/avalonvt737.pdf)

**SSL 4000 E/G (PRE-4K Console), nummer sju.** Jensen JT-115K-E-inngangstrafo (samme del i Revival
4000) inn i op-amp-trinn, elektronisk balansert utgang. Trafoen er dokumentert; inngangsimpedans
(1,5 kΩ), maks nivå (+26 dBu), THD og det skarpe kneet er anslag. [Sound On Sound](https://www.soundonsound.com/reviews/ssl-revival-4000)

**UA 610 (PRE-610 Tube), nummer åtte.** Etter Bill Putnams 610-konsoll (1960): trafokoblet inn og ut,
to enkeltendede klasse A-trioder (12AX7, 12AT7) med variabel tilbakekobling. Inngang 1,6 kΩ (Hi) eller
450 Ω; maks mic-inngang -12 dBu ved 1 % THD+N. Maks utgang er ikke publisert: tak +22 dBu og 1 % ved
+16 dBu er anslag. Test: tydelig, mest 2. harmonisk ved +16 dBu. [Manual](https://www.mcgill.ca/library/files/library/solo-610-manual.pdf)

**Telefunken V76 (PRE-V76 Tube), nummer ni.** To V72 i serie: én E83F-pentode og tre EF804, 76 dB gain,
trafo inn og ut, innebygde 40 Hz- og 15 kHz-filtre (brukt som standard). V72 er oppgitt til +16 dBu og
V72A +22 dBu; +20 dBu brukes for V76. 200 Ω inngang følger tysk kringkastingsstandard og er anslag.
Test: en R-121 taper ca. 9 dB ved resonansen mot 200 Ω. [Vintage King](https://vintageking.com/pages/tab-telefunken-v72-v76-mic-pre)

Lytteeksempler i `lytteeksempler-737-ssl-610-v76/`: U 67 Vintage gjennom alle fire ved samme gain, og
R-121 gjennom V76.

Alle ni preampene har nå kretsmodell. Der produsenten ikke oppgir tallene, står det i profilen og her
at verdiene er anslag.

### Hva opptakene kunne vise, og ikke

Jeg analyserte også opptakene for ikke-lineære forskjeller. Det de kan vise: diskanten over 14 kHz
er konsistent mellom kvinne- og mannsvokal (U 67 vintage og U 47 vintage ca. +3 dB over U 87 Ai),
og profilene treffer det innen ca. 1 dB. Det de ikke kan vise: forvrengning, transienter og støy.
Opptakene er separate tagninger, toppnormalisert og redigert (flere har digital stillhet mellom
fraser), og smale topper i spekteret under 3 kHz er tonehøyden i melodien, ikke mikrofonen. Derfor
bygger elektronikkmodellen på produsentdata, ikke på disse opptakene.

## Hvor nær originalene er profilene?

Testet mot profesjonelle opptak av 11 Neumann-mikrofoner (kvinne- og mannsvokal, VK Neumann Mic
Comparison), sammenlignet med U 87 Ai i 1/3 oktav fra 150 Hz til 14 kHz. Opptakene er separate
tagninger per mikrofon, så forskjell mellom tagninger (ca. 0,8–1 dB RMS) er den nedre grensen for
hvor nøyaktig noe kan verifiseres med dem.

Publiserte kurver mot opptakene (feil i dB RMS, lavere er bedre; «uten endring» er feilen hvis
pluginen ikke gjorde noe):

| Mikrofon | Profil | Uten endring | Støy mellom tagninger |
| --- | --- | --- | --- |
| TLM 103 (LD-103) | 0,81 | 1,28 | 0,86 |
| TLM 67 (LD-67 FET) | 0,67 | 0,69 | 0,89 |
| U 67 reissue (LD-67 Tube) | 1,43 | 1,50 | 1,13 |
| TLM 102 (LDC-102) | 1,57 | 1,67 | 0,95 |

Avledede profiler, testet på tagningen som *ikke* ble brukt til å lage dem (avledet fra kvinne,
testet på mann, og omvendt):

| Mikrofon | Profil | Uten endring |
| --- | --- | --- |
| U 47 vintage (LD-47 Tube) | 0,82 | 0,99 |
| U 47 fet (LD-47 FET) | 1,15 | 1,40 |
| M 49 vintage (LD-49 Tube) | 1,11 | 1,94 |
| TLM 49 (LD-49 FET) | 1,12 | 1,30 |
| M 149 (LD-149 Tube) | 1,14 | 0,96 |
| U 67 vintage (LD-67 Vintage Tube) | 1,33 | 1,13 |

Konklusjon så langt:

- LD-103 treffer opptakene innenfor støyen mellom tagninger.
- Fire av seks avledede profiler er klart bedre enn ingenting. M 149 og U 67 vintage er så nær
  U 87 Ai på vokal at forskjellen drukner i tagningsstøyen; de profilene er usikre til vi har
  samtidige opptak eller sweep-målinger.
- Forskjellene mellom disse mikrofonene i tonal balanse er bare 1–2 dB. Frekvensrespons er altså
  bare en del av lyden; transienter, forvrengning og off-axis-farge betyr også mye.

## Kalibrert mot åpne måledata (University of Surrey)

Åtte profiler er nå kalibrert mot et åpent datasett med impulsresponser av 36 mikrofoner, målt i
samme rom med samme høyttaler: J. C. Franco, T. Brookes, E. De Sena, University of Surrey,
lisens CC BY 4.0, https://doi.org/10.5281/zenodo.4633508. Selve WAV-filene ligger ikke i repoet,
bare de avledede kurvene i `tools/measure/published/surrey-*.csv`.

Metode: IR på 0° delt på referansemikrofonen (NTi M2211) på samme avstand, 1/6-oktav glatting,
nærhetseffekt trukket fra. Surreys U 87 Ai avviker 1,4 dB RMS fra Neumanns egen kurve (mangler
+2 dB ved 8–10 kHz, og vinduet kutter bassen), så hver mikrofon er målt som *forskjell fra U 87 Ai*
og lagt på Neumanns publiserte U 87-kurve. Snitt av 50 cm og 125 cm. Kurven brukes 150 Hz–16 kHz;
under 150 Hz beholdes den gamle profilen.

| Profil | Gammel profil mot Surrey-data (dB RMS) |
| --- | --- |
| LD-800 Tube (C-800G) | 2,23 |
| LD-414 XLS | 0,83 |
| LD-47 FET (U 47 fet) | 1,05 |
| SD-451 | 0,90 |
| RB-4038 | 1,37 |
| RB-121 | 1,69 |
| DYN-57 (kilde) | 2,38 |
| DYN-58 (kilde) | 1,80 |

Funn:

- C-800G er mindre lys enn anslaget: ca. -1,5 dB ved 4 kHz (anslag +2,7) og +2,4 dB ved 10 kHz
  (anslag +4,9). Profilen er rettet.
- Kryssjekk: U 47 fet avledet fra Surrey og fra VK-opptakene avviker 1,05 dB RMS; VK er ca. 1,5 dB
  lysere ved 3–10 kHz. LD-47 FET bruker nå snittet av begge (`combined-u47-fet.csv`). Den treffer
  VK-opptakene litt dårligere enn før (1,38 mot 1,16 dB), men hviler på to uavhengige kilder.
- EV RE20 er utelatt: kurven lå +5–9 dB over 1 kHz overalt, trolig en målefeil ved 1 kHz.
- Begrensninger: én høyttaler, ett rom, IR-vindu som begrenser bassen, og ingen data for
  rørmikrofonene fra Neumann, Telefunken eller AKG C12. Datasettet har også off-axis-vinkler som
  ikke er brukt ennå. Ingen åpne THD-målinger av preampene ble funnet.

## Lydfiks: hvorfor pluginen lød fattigere enn bypass

Feilsøkt etter at pluginen lød fattigere enn bypass. Målt med VK U 87-opptaket gjennom standardinnstillingene:

- **Dobbel nærhetseffekt.** Med kilde «None» ble målmikrofonens nærhetseffekt lagt oppå et opptak
  som allerede hadde sin: +7 dB ved 30–60 Hz, altså grumset bass. Nå brukes den andre sidens
  polarmønster for begge avstandene, så bare avstandsforskjellen endres. Standardavstand er 15 cm
  på begge sider.
- **Diskanttap med mål «None».** «None» ble behandlet som en passiv mikrofon og belastet preampen:
  -2 til -3 dB ved 12–16 kHz (PRE-V76: -10 dB). Rettet; nå -0,6 dB, som er preampens egen kurve.
- **Bassdipp i seks avledede profiler.** VK-kurvene ble stolt på ned til 150 Hz, men under ca.
  300 Hz domineres sammenligningen av stemmens grunntone i hvert opptak, ikke mikrofonen. Det ga
  blant annet -4,7 dB ved 120 Hz på LD-47 Tube. Kurvene er avledet på nytt med pålitelig bånd fra
  300 Hz (U 87-kurven under), og profilene er tilpasset på nytt. Fra 300 Hz og opp er de som før.
- **Lavere nivå.** Kjeden var 1–2,5 dB svakere enn inngangen, og i en bypass-sammenligning høres
  det svakere som fattigere. Ny «Auto gain» (på som standard) holder utnivået likt med innivået
  (treg, ca. 3 s, maks ±12 dB). Output-knappen virker etter den.

## Lage profiler: målepipeline

Tre veier til en profil, fra best til svakest. Alle ender i en kurve (CSV med kildehenvisning i
kommentarlinjer), som `fit` gjør om til EQ-ledd i en profil.

```bash
pip install -r tools/measure/requirements.txt
export PYTHONPATH=tools/measure        # kjør fra rot-mappen i repoet
```

### A. Sweep mot kalibrert referansemikrofon (`measured`)

Dette er metoden for kommersielle profiler. Trenger høyttaler, kalibrert målemikrofon (f.eks.
Earthworks M23 eller Beyerdynamic MM1 med kalibreringsfil) og et rom med god avstand til vegger.

```bash
# 1. Lag sweep og spill den av gjennom høyttaleren
python3 -m mpe_measure sweep --out sweep.wav --inverse sweep_inverse.wav

# 2. Ta opp sweepen med mikrofonen som skal måles, og med referansemikrofonen i nøyaktig samme
#    posisjon (membranens senter), ca. 1 m fra høyttaleren, på aksen.

# 3. Kurve + profil i ett steg (høyttaler og rom trekkes fra via referansen)
python3 -m mpe_measure profile --inverse sweep_inverse.wav --test test.wav --reference ref.wav \
    --calibration ref_cal.txt --kind target --name "LD-12 Tube" --inspired-by "AKG C12" \
    --tube --asymmetry 0.12 --out profiles/target/20-ld-12-tube.json
```

`--gate-ms` styrer hvor mye av rommet som fjernes. 5 ms gir pålitelig kurve fra ca. 200 Hz og opp;
bassen under det bør måles nærfelt eller i et større rom. Mål gjerne 2–3 eksemplarer av samme
modell og bruk snittet.

### B. Samtidig opptak mot en ankermikrofon (`derived`)

Når du ikke har målemikrofon: ta opp samme kilde **samtidig** med mikrofonen som skal profileres og
en mikrofon med kjent kurve (anker), side om side med membranene så nær hverandre som mulig. Bruk
gjerne flere opptak (vokal, akustisk gitar, rosa støy fra høyttaler).

```bash
python3 -m mpe_measure derive --anchor-curve tools/measure/published/neumann-u87ai-cardioid.csv \
    --recordings ny-vokal.wav ny-gitar.wav --anchor-recordings anker-vokal.wav anker-gitar.wav \
    --title "Mic X (derived)" --note "hvor og hvordan opptakene ble gjort" \
    --out tools/measure/published/mic-x.csv
python3 -m mpe_measure fit --kind target --basis derived --curve tools/measure/published/mic-x.csv \
    --name "LD-X" --inspired-by "Mic X" --peaks 6 --f-lo 25 --f-hi 18000 \
    --source "samtidige opptak mot U 87 Ai" --out profiles/target/90-ld-x.json
```

Kurven stoles på fra 150 Hz til 14 kHz (endres med `--f-lo/--f-hi`); utenfor det brukes ankerets
kurve. Verktøyet skriver ut spredningen mellom opptakene, som er usikkerheten i kurven.

### C. Publisert produsentkurve (`published`)

Digitaliser kurven til en CSV med `freq_hz,db` og kommentarlinjer som lenker til produktsiden og
diagrammet (se filene i `tools/measure/published/`). Deretter:

```bash
python3 -m mpe_measure fit --curve tools/measure/published/x.csv --basis published \
    --update profiles/target/15-ld-103.json --source "https://..." --peaks 6 --f-lo 25 --f-hi 18000
```

`--update` bytter bare kurven og beholder navn, beskrivelse og rør/forvrengning.

### Verifisere

```bash
# Følger profilen kurven sin? (OK under 0,5 dB RMS)
python3 -m mpe_measure compare --profile profiles/target/15-ld-103.json \
    --curve tools/measure/published/neumann-tlm103.csv

# Låter emuleringen som originalen? Sammenlign tonal balanse i to opptak.
python3 -m mpe_measure compare-recordings --emulated emulert.wav --real ekte.wav
```

Under 1 dB RMS er svært nært, 1–2 dB er nært, over 3 dB er tydelig forskjellig.

## Oppskrift: test LD-103 med en ekte TLM 103

Første test av pipelinen, med en TLM 103 og en annen mikrofon (gjerne en rimelig en, f.eks. SM58
eller AT2020).

1. Sett TLM 103 og den andre mikrofonen side om side, kapslene så tett som mulig, begge på aksen
   mot kilden. Samme preamp-type og gain-struktur hvis mulig, ingen EQ eller kompressor.
2. Ta opp **samtidig** 30–60 s vokal på ca. 20 cm, og gjerne 30 s akustisk gitar. Eksporter hvert
   spor som mono WAV, 48 eller 96 kHz.
3. Legg pluginen på sporet fra den andre mikrofonen: Source mic = den mikrofonen (f.eks. DYN-58
   Vocal), Source distance = Target distance = 20 cm, Target mic = LD-103, Source level 90 dB, Preamp
   Off. Bounce til `emulert.wav`.
4. Kjør `compare-recordings --emulated emulert.wav --real tlm103.wav`. Kjør også med det
   ubehandlede sporet som `--emulated` for å se hvor mye pluginen flyttet det.
5. Send gjerne opptakene tilbake; med samtidige opptak kan vi også lage en `derived`-profil for
   den andre mikrofonen (vei B, med TLM 103 som anker) og verifisere SM58-/AT2020-profilen.

Merk at kildeprofilene (inn) fortsatt er anslag, så et avvik kan komme fra kilden og ikke fra LD-103.

## Måleplan for ekte kalibrering

Det som må måles for at modellene skal bli mer enn anslag, per mikrofon (helst 2–3 eksemplarer):

1. **Frekvensrespons på aksen og off-axis:** sweep i dødt rom eller med gating, 1 m, hver 15° rundt
   mikrofonen, mot kalibrert målemikrofon (`mpe_measure sweep/analyze/profile`).
2. **Nærhetseffekt:** samme sweep på 5, 10, 20 og 50 cm fra en liten høyttaler.
3. **Forvrengning mot nivå:** sinus ved 100 Hz, 1 kHz og 8 kHz med økende lydtrykk (90–130 dB SPL)
   fra en høyttaler med lav forvrengning, eller elektrisk inn i forsterkeren med kapselen erstattet
   av en kondensator (som Neumann gjør). Gir harmoniske per frekvens og nivå, og viser
   pre-emphasis-effekten og trafoens bassmetning.
4. **Transienter og strømforsyning:** tone-burst (f.eks. 1 kHz, 10 ms på / 200 ms av) og
   to-tone-signaler ved høyt nivå. Måler arbeidspunktforskyvning, «sag» og hvor raskt det henter seg inn.
5. **Egenstøy:** opptak i lydtett boks, A-veid og spektrum.
6. **Preamper:** samme som 3 og 4 elektrisk, ved flere gain-innstillinger, pluss frekvensrespons
   ved ulike inngangsimpedanser (mikrofonens utgang belaster preampens trafo ulikt).

Utstyr: kalibrert målemikrofon, liten koaksial høyttaler med lav forvrengning, lydkort med kjent
nivå (dBu-kalibrert), og 1–2 dager per mikrofon i et studio som har originalene.

## Kjente begrensninger

- Ingen profiler er målt med sweep ennå; preampene og kildemikrofonene er anslag.
- Polarmønster og off-axis-farge er ikke modellert ennå (se «Mer enn frekvensrespons»).
- Bytte av mikrofon midt i avspilling kan gi et lite klikk.
- EQ-filtrene følger den analoge kurven (amplitudetilpasset design), og profilene tilpasses mot
  44,1, 48 og 96 kHz samtidig. Responsen er da innen 1 dB mellom 48 og 96 kHz opp til 16 kHz, og
  innen 1,5 dB ved 44,1 kHz opp til 12 kHz (testet). Den eldre bilineære RBJ-varianten bommet med
  2–3 dB i diskanten ved 96 kHz.
- Grensesnittet er JUCEs standard parameterpanel.

## Neste steg

1. Lyttetest med egne opptak (fase 1-porten), og TLM 103-oppskriften over.
2. Samtidige opptak eller sweep-målinger av de vanligste kildemikrofonene (SM58, SM57, SM7B, AT2020).
3. Leie studio og måle ekte mål- og kildemikrofoner (fase 2).
