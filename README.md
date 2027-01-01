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
- **GPU:** flat, shaded and textured polygons and rectangles, semi-transparency, lines, VRAM copies, mask bit, dithering, 15 and 24 bit display output and a VRAM viewer
- **SPU:** 24 ADPCM voices, envelopes, Gaussian interpolation and reverb
- **CD-ROM:** data reading, CD audio and XA streaming from `.cue`/`.bin` images
- **Corruptor:** flips random bits in VRAM, sound RAM or main RAM while the console runs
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
| Corruptor on/off, target | `F2`, `F3` |
| weaker/stronger | `F4` / `F5` |
| blast, restart | `F6`, `F8` |

The **Show VRAM** button opens a second window with the video memory.

## Not implemented yet

- Memory cards, second controller
- Video decoding (MDEC), CD controller volume settings
- Full 24-bit color output (currently shown at 15-bit quality)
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
- **GPU:** płaskie, cieniowane i teksturowane wielokąty oraz prostokąty, półprzezroczystość, linie, kopiowanie w VRAM, bit maski, dithering, obraz 15- i 24-bitowy oraz podgląd VRAM
- **SPU:** 24 głosy ADPCM, obwiednie, interpolacja Gaussa i pogłos
- **CD-ROM:** odczyt danych, dźwięk CD i strumieniowanie XA z obrazów `.cue`/`.bin`
- **Korupcja pamięci:** w trakcie działania konsoli odwraca losowe bity w VRAM, pamięci dźwięku lub RAM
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
| Korupcja wł./wył., cel | `F2`, `F3` |
| słabiej/mocniej | `F4` / `F5` |
| uderzenie, restart | `F6`, `F8` |

Przycisk **Show VRAM** otwiera drugie okno z pamięcią obrazu.

## Jeszcze niezaimplementowane

- Karty pamięci, drugi kontroler
- Dekodowanie wideo (MDEC), ustawienia głośności kontrolera CD
- Pełny kolor 24-bitowy (na razie wyświetlany w jakości 15-bitowej)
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
- **GPU:** flache, schattierte und texturierte Polygone und Rechtecke, Halbtransparenz, Linien, VRAM-Kopien, Maskenbit, Dithering, Bildausgabe in 15 und 24 Bit und VRAM-Ansicht
- **SPU:** 24 ADPCM-Stimmen, Hüllkurven, Gauß-Interpolation und Hall
- **CD-ROM:** Daten, CD-Audio und XA-Streaming aus `.cue`/`.bin`-Images
- **Corruptor:** kippt während des Betriebs zufällige Bits in VRAM, Sound-RAM oder Arbeitsspeicher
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
| Corruptor an/aus, Ziel | `F2`, `F3` |
| schwächer/stärker | `F4` / `F5` |
| Schlag, Neustart | `F6`, `F8` |

Die Schaltfläche **Show VRAM** öffnet ein zweites Fenster mit dem Videospeicher.

## Noch nicht implementiert

- Speicherkarten, zweiter Controller
- Videodekodierung (MDEC), Lautstärkeeinstellungen des CD-Controllers
- Volle 24-Bit-Farbe (derzeit in 15-Bit-Qualität angezeigt)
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
- **GPU:** плоские, затенённые и текстурированные полигоны и прямоугольники, полупрозрачность, линии, копирование в VRAM, бит маски, дизеринг, вывод 15- и 24-битного изображения и просмотр VRAM
- **SPU:** 24 ADPCM-голоса, огибающие, интерполяция Гаусса и реверберация
- **CD-ROM:** чтение данных, CD-аудио и потоковое XA из образов `.cue`/`.bin`
- **Корраптор:** во время работы консоли инвертирует случайные биты в VRAM, звуковой памяти или ОЗУ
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
| Корраптор вкл./выкл., цель | `F2`, `F3` |
| слабее/сильнее | `F4` / `F5` |
| удар, перезапуск | `F6`, `F8` |

Кнопка **Show VRAM** открывает второе окно с видеопамятью.

## Пока не реализовано

- Карты памяти, второй контроллер
- Декодирование видео (MDEC), настройки громкости CD-контроллера
- Полноценный 24-битный цвет (пока отображается с качеством 15 бит)
- Шум SPU, модуляция высоты тона и плавное изменение громкости (sweep)
- Точные тайминги; многие игры не заработают

## Лицензия и источники

Apache License 2.0, см. `LICENSE`. Документация по железу: [psx-spx](https://psx-spx.consoledev.net/). PlayStation является товарным знаком Sony Interactive Entertainment; проект не связан с Sony.