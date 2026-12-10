# Mateo Stereo Mastering Compressor

Stereofoniczny kompresor VCA do sumy i masteringu (VST3, Windows x64). Ma czerwony panel, drewnianą ramkę, srebrne gałki i zielone skale oraz podświetlenia.

## Budowanie przez GitHub

1. Utwórz nowe repozytorium na GitHubie, np. `MateoStereoMasteringCompressor`.
2. Wgraj do niego całą zawartość tego folderu razem z ukrytym folderem `.github`.
3. Otwórz zakładkę **Actions**. Workflow **Build Windows VST3** uruchomi się sam po każdym pushu. Możesz go też włączyć ręcznie przyciskiem *Run workflow*.
4. Po zakończeniu (ok. 10–15 min) pobierz artefakt **Mateo-Stereo-Mastering-Compressor-Windows-x64**.
5. Skopiuj folder `Mateo Stereo Mastering Compressor.vst3` do `C:\Program Files\Common Files\VST3\` i przeskanuj pluginy w DAW.

W paczce jest też wersja Standalone (`.exe`) do szybkiego testu bez DAW.

## Sekcja kompresora (górny panel)

| Kontrolka | Zakres | Działanie |
|---|---|---|
| Threshold | −1 … +22 dBu, co 1 dB | Próg kompresji. Kalibracja: 0 dBFS = +18 dBu (przy Headroom 0). |
| Ratio | 1.5:1, 2:1, 3:1, 4:1, 10:1 | Stopień kompresji (miękkie kolano 6 dB). |
| Attack | 0.3 / 1 / 3 / 10 / 20 / 30 / 50 ms | Czas ataku. |
| Release | 0.05 / 0.08 / 0.1 / 0.3 / 0.6 s | Czas powrotu. |
| Make Up | 0 … 6 dB, co 0.25 dB | Wzmocnienie po kompresji. |
| Range + gałka „dB” | 0 … 20 dB | Sufit redukcji gainu. Przycisk **Range** włącza ogranicznik. |
| 20 dB | wł./wył. | Zakres gałki Range i wskaźnika GR: 20 dB albo 4 dB (wtedy 5× dokładniej). |
| SC-EQ Mode | Off / HPF / Mateo | Filtr w torze detektora (sidechain). |
| Frequency | 60 / 80 / 120 Hz | Częstotliwość HPF w sidechainie. |
| IP-TX / OP-TX | wł./wył. | Transformator wejściowy / wyjściowy ze stopniem op-amp w stylu 2520. OP-TX daje cieplejszy, pełniejszy dół. |
| Dual Mono | wł./wył. | Osobny detektor dla L i R (szerszy obraz). Wyłączony = detektor połączony. |
| Burn | wł./wył. | Asymetryczne nasycenie stopnia VCA (parzyste harmoniczne). |
| In | wł./wył. | Włącza sekcję kompresji. Transformatory i moduł działają dalej. |
| Power | wł./wył. | Pełny bypass, wyrównany z latencją. |
| Oversampling | 1x / 2x / 4x | Oversampling modelu analogowego (domyślnie 2x, latencja ok. 1 ms). |

## Moduł Mateo (dolny panel)

| Kontrolka | Zakres | Działanie |
|---|---|---|
| Input Gain | −12 … +12 dB | Wzmocnienie na wejściu. |
| Ext Key In | wł./wył. | Detektor słucha zewnętrznego sidechainu (wejście „Sidechain” w DAW). |
| Ambience | wł./wył. | Kanał Side dostaje tylko połowę redukcji, więc pogłos i przestrzeń mniej się „zamykają”. |
| TX Drive | 0 … 36 dB | Wysterowanie transformatorów z automatyczną kompensacją poziomu. |
| Mono Maker | Off … 2 kHz | Mono poniżej wybranej częstotliwości (24 dB/okt. na kanale Side). |
| Stereo Width | 0 … 400 % | Szerokość stereo (100 % = bez zmian). |
| Headroom | −12 … +12 dB | Poziom pracy modelu analogowego. Minus = mocniejsze wysterowanie (próg i nasycenie zadziałają wcześniej). |
| Parallel Mix | 0 … 100 % | Kompresja równoległa (mix suchego i przetworzonego). |
| Auto | wł./wył. | Output Gain automatycznie kompensuje Input Gain. |
| Output Gain | −12 … +12 dB | Wzmocnienie na wyjściu. |

Wskaźniki: Gain Reduction (20 segmentów) oraz L-In-R i L-Out-R (0 … −48 dB).

## Własne rozwiązania

Pierwowzór nie ma publicznie opisanych funkcji Burn, Ambience, Headroom ani dokładnego działania swojego trybu sidechain. Te kontrolki działają więc według mojej interpretacji opisanej wyżej. Tryb sidechain nazywa się tu **Mateo**: to HPF 40 Hz i łagodna półka −4 dB poniżej ok. 1,2 kHz. Dzięki temu kompresor słabiej reaguje na środek i skrajny dół, co pomaga przy fortepianie, smyczkach i dynamicznych miksach.

## Budowanie lokalnie (opcjonalnie)

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Do lokalnej kopii JUCE wskaż `-DJUCE_SOURCE_DIR=ścieżka/do/JUCE`. Bez tego JUCE 8.0.15 pobierze się automatycznie.

## Licencje

Czcionki Michroma i Saira Semi Condensed są na licencji SIL Open Font License 1.1 (pliki w `Resources/Fonts`). Framework JUCE ma własną licencję (juce.com).
