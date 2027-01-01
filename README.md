<p align="right">
  <a href="#english">🇬🇧 English</a> · <a href="#polski">🇵🇱 Polski</a> · <a href="#deutsch">🇩🇪 Deutsch</a> · <a href="#russian">🇷🇺 Русский</a>
</p>

<a id="english"></a>
# ePS1mu

An experimental PlayStation (PS1) emulator written from scratch in C++20 with SDL3. It is a hobby project and far from complete, but it boots a real BIOS and runs homebrew.

## Highlights

- Boots the BIOS (tested with PAL SCPH-1002) to its menu, with sound
- Passes 1150/1150 GTE tests from [ps1-tests](https://github.com/JaCzekanski/ps1-tests)
- Runs the VoXide homebrew game from a `.cue`/`.bin` disc image

## Features

- **CPU:** MIPS R3000A interpreter with branch and load delay slots, exceptions and interrupts
- **GTE:** 3D geometry math
- **GPU:** flat, shaded and textured polygons and rectangles, semi-transparency, display output and a VRAM viewer
- **SPU:** 24 ADPCM voices, envelopes, Gaussian interpolation and reverb
- **CD-ROM:** data reading from `.cue`/`.bin` images
- **Other:** DMA (GPU, CD-ROM, SPU, ordering table), timers, one digital or analog controller, PS-X EXE loading with text output

## Requirements

- A C++20 compiler, CMake 3.20 or newer and SDL3
- Your own PlayStation BIOS dump (512 KiB)

## Build

```sh
sudo pacman -S --needed base-devel cmake sdl3   # Arch Linux
cmake -S . -B build
cmake --build build
```

## Run

```sh
./build/ePS1mu bios.bin              # BIOS menu
./build/ePS1mu bios.bin program.exe  # PS-X EXE
./build/ePS1mu bios.bin game.cue     # disc image
```

The BIOS is not included. Please do not add BIOS files or game images to this repository.

## Controls

| Controller | Keyboard |
|---|---|
| D-pad | Arrow keys |
| Cross / Circle | `X` / `C` |
| Square / Triangle | `Z` / `V` |
| Start / Select | Enter / Right Shift |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` / `3` |
| L-stick | `W` `A` `S` `D` |
| R-stick | `T` `F` `G` `H` |
| Analog / Digital | `F1` |

The **Show VRAM** button opens a second window with the video memory.

## Not implemented yet

- Memory cards, second controller
- CD audio, XA streaming, video decoding (MDEC)
- Line drawing, VRAM copies, 24-bit color, dithering
- SPU noise, pitch modulation and volume sweeps
- Accurate timing; many games will not work

## License and credits

Apache License 2.0, see `LICENSE`. Hardware documentation: [psx-spx](https://psx-spx.consoledev.net/). PlayStation is a trademark of Sony Interactive Entertainment; this project is not affiliated with Sony.

---

<a id="polski"></a>
# Polski

Eksperymentalny emulator PlayStation (PS1) pisany od zera w C++20 z użyciem SDL3. To projekt hobbystyczny, daleki od ukończenia, ale uruchamia prawdziwy BIOS i gry homebrew.

## Najważniejsze

- Uruchamia BIOS (testowany z europejskim SCPH-1002) aż do menu, z dźwiękiem
- Przechodzi 1150/1150 testów GTE z [ps1-tests](https://github.com/JaCzekanski/ps1-tests)
- Uruchamia grę homebrew VoXide z obrazu płyty `.cue`/`.bin`

## Funkcje

- **CPU:** interpreter MIPS R3000A z opóźnieniami skoków i ładowania, wyjątkami i przerwaniami
- **GTE:** obliczenia geometrii 3D
- **GPU:** płaskie, cieniowane i teksturowane wielokąty oraz prostokąty, półprzezroczystość, wyświetlanie obrazu i podgląd VRAM
- **SPU:** 24 głosy ADPCM, obwiednie, interpolacja Gaussa i pogłos
- **CD-ROM:** odczyt danych z obrazów `.cue`/`.bin`
- **Inne:** DMA (GPU, CD-ROM, SPU, tablica kolejności), timery, jeden kontroler cyfrowy lub analogowy, wczytywanie PS-X EXE z wypisywaniem tekstu

## Wymagania

- Kompilator C++20, CMake 3.20 lub nowszy i SDL3
- Własny zrzut BIOS-u PlayStation (512 KiB)

## Kompilacja

```sh
sudo pacman -S --needed base-devel cmake sdl3   # Arch Linux
cmake -S . -B build
cmake --build build
```

## Uruchamianie

```sh
./build/ePS1mu bios.bin              # menu BIOS-u
./build/ePS1mu bios.bin program.exe  # plik PS-X EXE
./build/ePS1mu bios.bin game.cue     # obraz płyty
```

BIOS nie jest dołączony. Nie dodawaj do tego repozytorium plików BIOS-u ani obrazów gier.

## Sterowanie

| Kontroler | Klawiatura |
|---|---|
| D-pad | Strzałki |
| Cross / Circle | `X` / `C` |
| Square / Triangle | `Z` / `V` |
| Start / Select | Enter / Prawy Shift |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` / `3` |
| L-stick | `W` `A` `S` `D` |
| R-stick | `T` `F` `G` `H` |
| Analog / Digital | `F1` |

Przycisk **Show VRAM** otwiera drugie okno z pamięcią obrazu.

## Jeszcze niezaimplementowane

- Karty pamięci, drugi kontroler
- Dźwięk CD, strumieniowanie XA, dekodowanie wideo (MDEC)
- Rysowanie linii, kopiowanie w VRAM, kolor 24-bitowy, dithering
- Szum SPU, modulacja wysokości dźwięku i płynne zmiany głośności (sweep)
- Dokładne taktowanie; wiele gier nie będzie działać

## Licencja i źródła

Apache License 2.0, zobacz `LICENSE`. Dokumentacja sprzętu: [psx-spx](https://psx-spx.consoledev.net/). PlayStation jest znakiem towarowym Sony Interactive Entertainment; projekt nie jest powiązany z Sony.

---

<a id="deutsch"></a>
# Deutsch

Ein experimenteller PlayStation-(PS1-)Emulator, von Grund auf in C++20 mit SDL3 geschrieben. Er ist ein Hobbyprojekt und bei Weitem nicht fertig, startet aber ein echtes BIOS und Homebrew.

## Highlights

- Startet das BIOS (getestet mit der europäischen SCPH-1002) bis ins Menü, mit Ton
- Besteht 1150/1150 GTE-Tests aus [ps1-tests](https://github.com/JaCzekanski/ps1-tests)
- Führt das Homebrew-Spiel VoXide von einem `.cue`/`.bin`-Image aus

## Funktionen

- **CPU:** MIPS-R3000A-Interpreter mit Branch- und Load-Delay-Slots, Exceptions und Interrupts
- **GTE:** 3D-Geometrieberechnungen
- **GPU:** flache, schattierte und texturierte Polygone und Rechtecke, Halbtransparenz, Bildausgabe und VRAM-Ansicht
- **SPU:** 24 ADPCM-Stimmen, Hüllkurven, Gauß-Interpolation und Hall
- **CD-ROM:** Daten lesen aus `.cue`/`.bin`-Images
- **Sonstiges:** DMA (GPU, CD-ROM, SPU, Ordering Table), Timer, ein digitaler oder analoger Controller, Laden von PS-X-EXE mit Textausgabe

## Voraussetzungen

- C++20-Compiler, CMake 3.20 oder neuer und SDL3
- Ein eigener PlayStation-BIOS-Dump (512 KiB)

## Kompilieren

```sh
sudo pacman -S --needed base-devel cmake sdl3   # Arch Linux
cmake -S . -B build
cmake --build build
```

## Starten

```sh
./build/ePS1mu bios.bin              # BIOS-Menü
./build/ePS1mu bios.bin program.exe  # PS-X EXE
./build/ePS1mu bios.bin game.cue     # Disc-Image
```

Das BIOS ist nicht enthalten. Bitte keine BIOS-Dateien oder Spiel-Images in dieses Repository legen.

## Steuerung

| Controller | Tastatur |
|---|---|
| D-pad | Pfeiltasten |
| Cross / Circle | `X` / `C` |
| Square / Triangle | `Z` / `V` |
| Start / Select | Enter / Rechte Umschalttaste |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` / `3` |
| L-stick | `W` `A` `S` `D` |
| R-stick | `T` `F` `G` `H` |
| Analog / Digital | `F1` |

Die Schaltfläche **Show VRAM** öffnet ein zweites Fenster mit dem Videospeicher.

## Noch nicht implementiert

- Speicherkarten, zweiter Controller
- CD-Audio, XA-Streaming, Videodekodierung (MDEC)
- Linien, VRAM-Kopien, 24-Bit-Farbe, Dithering
- SPU-Rauschen, Pitch-Modulation und Lautstärke-Sweeps
- Genaues Timing; viele Spiele werden nicht funktionieren

## Lizenz und Quellen

Apache License 2.0, siehe `LICENSE`. Hardware-Dokumentation: [psx-spx](https://psx-spx.consoledev.net/). PlayStation ist eine Marke von Sony Interactive Entertainment; dieses Projekt steht in keiner Verbindung zu Sony.

---

<a id="russian"></a>
# Русский

Экспериментальный эмулятор PlayStation (PS1), написанный с нуля на C++20 с использованием SDL3. Это любительский проект, далёкий от завершения, но он запускает настоящий BIOS и homebrew.

## Главное

- Загружает BIOS (проверено на европейской SCPH-1002) до меню, со звуком
- Проходит 1150/1150 тестов GTE из [ps1-tests](https://github.com/JaCzekanski/ps1-tests)
- Запускает homebrew-игру VoXide с образа диска `.cue`/`.bin`

## Возможности

- **CPU:** интерпретатор MIPS R3000A с задержками переходов и загрузки, исключениями и прерываниями
- **GTE:** вычисления 3D-геометрии
- **GPU:** плоские, затенённые и текстурированные полигоны и прямоугольники, полупрозрачность, вывод изображения и просмотр VRAM
- **SPU:** 24 ADPCM-голоса, огибающие, интерполяция Гаусса и реверберация
- **CD-ROM:** чтение данных из образов `.cue`/`.bin`
- **Прочее:** DMA (GPU, CD-ROM, SPU, таблица порядка), таймеры, один цифровой или аналоговый контроллер, загрузка PS-X EXE с выводом текста

## Требования

- Компилятор C++20, CMake 3.20 или новее и SDL3
- Собственный дамп BIOS PlayStation (512 КиБ)

## Сборка

```sh
sudo pacman -S --needed base-devel cmake sdl3   # Arch Linux
cmake -S . -B build
cmake --build build
```

## Запуск

```sh
./build/ePS1mu bios.bin              # меню BIOS
./build/ePS1mu bios.bin program.exe  # файл PS-X EXE
./build/ePS1mu bios.bin game.cue     # образ диска
```

BIOS не входит в проект. Пожалуйста, не добавляйте в репозиторий файлы BIOS и образы игр.

## Управление

| Контроллер | Клавиатура |
|---|---|
| D-pad | Стрелки |
| Cross / Circle | `X` / `C` |
| Square / Triangle | `Z` / `V` |
| Start / Select | Enter / Правый Shift |
| L1 / R1 | `Q` / `E` |
| L2 / R2 | `1` / `3` |
| L-stick | `W` `A` `S` `D` |
| R-stick | `T` `F` `G` `H` |
| Analog / Digital | `F1` |

Кнопка **Show VRAM** открывает второе окно с видеопамятью.

## Пока не реализовано

- Карты памяти, второй контроллер
- CD-аудио, потоковое XA, декодирование видео (MDEC)
- Линии, копирование в VRAM, 24-битный цвет, дизеринг
- Шум SPU, модуляция высоты тона и плавное изменение громкости (sweep)
- Точные тайминги; многие игры не заработают

## Лицензия и источники

Apache License 2.0, см. `LICENSE`. Документация по железу: [psx-spx](https://psx-spx.consoledev.net/). PlayStation является товарным знаком Sony Interactive Entertainment; проект не связан с Sony.