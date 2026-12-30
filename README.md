<p align="right">
  <a href="#english">🇬🇧 English</a> · <a href="#polski">🇵🇱 Polski</a> · <a href="#deutsch">🇩🇪 Deutsch</a> · <a href="#russian">🇷🇺 Русский</a>
</p>

<a id="english"></a>
# ePS1mu

A small, experimental PlayStation (PS1) emulator written in C++20. The project implements a partial set of console subsystems and provides an SDL3-based desktop frontend for video, audio, keyboard input, and VRAM inspection.

> **Project status:** This is an incomplete emulator, not a compatibility-focused release. Several hardware features are simplified or not implemented. Game compatibility is therefore limited and has not been established by the source package.

## Features currently implemented

- **CPU:** MIPS R3000A-style instruction execution, including a subset of COP0 and load-delay/branch-delay handling.
- **GTE:** Geometry Transformation Engine operations including projection, matrix/vector operations, clipping, depth cueing, and color operations.
- **GPU:** 1024 × 512 16-bit VRAM, GP0/GP1 command handling, basic polygon/rectangle drawing, texturing, display-window configuration, and a separate VRAM viewer.
- **SPU:** 24 ADPCM voices, ADSR envelopes, 512 KiB sound RAM, DMA access, and 44.1 kHz interleaved stereo output. Reverb/noise/pitch modulation and other features are not fully implemented.
- **System bus:** 2 MiB RAM, 512 KiB BIOS region, memory-mapped device access, interrupt registers, three simplified root counters, and partial DMA support.
- **Input:** One digital controller on port 1, mapped to the keyboard.
- **CD-ROM:** Minimal controller implementation; the source describes it as a drive with no disc inserted.
- **Frontend:** SDL3 window, letterboxed 4:3 display, audio playback, and optional VRAM window.

## Requirements

- C++20-compatible compiler
- CMake 3.20 or newer
- SDL3 development package with its CMake config package available
- A legally obtained PlayStation BIOS image of exactly **512 KiB (524,288 bytes)**

The BIOS is not included in this repository/package. You must provide your own legally obtained copy.

## Build

From the project root:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

The CMake project uses `find_package(SDL3 REQUIRED CONFIG)` and links against `SDL3::SDL3`. Install SDL3 development files using the package manager or instructions appropriate for your operating system before configuring.

The executable is named `ePS1mu` (on Windows, the generated executable may have the `.exe` suffix).

## Run

```sh
./build/ePS1mu /path/to/bios.bin
```

Optionally, load a PS-X EXE file:

```sh
./build/ePS1mu /path/to/bios.bin /path/to/program.exe
```

The BIOS argument is mandatory. The optional executable is passed to the CPU's PS-X EXE loader. The program reports an error and exits if the BIOS cannot be loaded or has the wrong size, or if the optional EXE cannot be opened.

## Keyboard controls

The frontend maps keyboard state to a single digital controller. Buttons are active-low internally.

| Controller button | Keyboard |
|---|---|
| Select | Right Shift |
| Start | Enter |
| D-pad Up / Right / Down / Left | Arrow keys |
| L2 / R2 | `1` / `2` |
| L1 / R1 | `Q` / `W` |
| Triangle / Circle | `S` / `C` |
| Cross / Square | `X` / `Z` |

Click **Show VRAM** in the top toolbar to open the separate 1024 × 512 VRAM viewer. Close that window, or click the toolbar button again, to hide it.

## Project layout

```text
.
├── CMakeLists.txt
├── LICENSE
└── src/
    ├── main.cpp    # SDL3 frontend, main loop, keyboard and audio
    ├── cpu.cpp     # CPU execution and PS-X EXE loading
    ├── cpu.hpp
    ├── bus.cpp     # Memory map, timers, interrupts and DMA
    ├── bus.hpp
    ├── gpu.cpp     # GPU command processing and VRAM
    ├── gpu.hpp
    ├── gte.cpp     # Geometry Transformation Engine
    ├── gte.hpp
    ├── spu.cpp     # Sound Processing Unit
    ├── spu.hpp
    ├── cdrom.cpp   # Minimal CD-ROM controller
    ├── cdrom.hpp
    └── pad.hpp     # Digital controller protocol
```

## Known limitations

The implementation is deliberately partial. Examples visible in the source include:

- CD-ROM is modeled as a minimal controller with no disc inserted; this is not a complete disc-reading implementation.
- SIO0 supports one digital controller on port 1; memory cards are not implemented.
- DMA support is partial. The source currently handles selected GPU transfers, ordering-table clear, and SPU transfers; it is not a complete implementation of all DMA channels and modes.
- Root-counter clock sources are approximated.
- SPU features such as reverb, noise, pitch modulation, and sweeps are not fully implemented.
- GPU command and rendering support is a subset of the hardware.
- CPU/GTE timing and overall hardware behavior should not be assumed cycle-accurate.
- The frontend advances using a PAL-oriented frame interval (20 ms).

These limitations may prevent commercial software or homebrew programs from booting or rendering correctly.

## License

The package includes the **Apache License 2.0** in `LICENSE`. Review that file for the complete terms. The BIOS is not included and is not covered by this project's license.

---

<a id="polski"></a>
# Polski

## ePS1mu

Mały, eksperymentalny emulator konsoli PlayStation (PS1), napisany w C++20. Projekt implementuje część podsystemów konsoli i udostępnia interfejs desktopowy oparty na SDL3, obsługujący obraz, dźwięk, sterowanie klawiaturą oraz podgląd VRAM.

> **Status projektu:** To niekompletny emulator, a nie wydanie zapewniające wysoką zgodność. Część funkcji sprzętowych jest uproszczona lub niezaimplementowana. Zgodność z grami nie została potwierdzona na podstawie dostarczonego kodu.

## Zaimplementowane funkcje

- **CPU:** wykonywanie instrukcji w stylu MIPS R3000A, w tym podzbiór COP0 oraz obsługa opóźnień ładowania i skoków.
- **GTE:** operacje Geometry Transformation Engine, m.in. projekcja, operacje na macierzach i wektorach, przycinanie, korekcja głębi i operacje kolorów.
- **GPU:** 16-bitowa pamięć VRAM o rozmiarze 1024 × 512, obsługa poleceń GP0/GP1, podstawowe rysowanie wielokątów i prostokątów, teksturowanie, konfiguracja obszaru wyświetlania oraz osobne okno podglądu VRAM.
- **SPU:** 24 głosy ADPCM, obwiednie ADSR, 512 KiB pamięci dźwięku, dostęp DMA i stereofoniczne wyjście 44,1 kHz. Pogłos, szum, modulacja wysokości dźwięku i inne funkcje nie są w pełni zaimplementowane.
- **Magistrala systemowa:** 2 MiB RAM, obszar BIOS o rozmiarze 512 KiB, dostęp do urządzeń mapowanych w pamięci, rejestry przerwań, trzy uproszczone liczniki systemowe i częściowa obsługa DMA.
- **Wejście:** jeden kontroler cyfrowy w porcie 1, mapowany na klawiaturę.
- **CD-ROM:** minimalna implementacja kontrolera; kod opisuje napęd bez włożonej płyty.
- **Interfejs:** okno SDL3, obraz 4:3 z zachowaniem proporcji, odtwarzanie dźwięku i opcjonalne okno VRAM.

## Wymagania

- Kompilator obsługujący C++20
- CMake w wersji 3.20 lub nowszej
- Pakiet developerski SDL3 z dostępną konfiguracją CMake
- Legalnie pozyskany obraz BIOS-u PlayStation o dokładnym rozmiarze **512 KiB (524 288 bajtów)**

BIOS nie jest dołączony do projektu. Należy samodzielnie dostarczyć legalnie pozyskaną kopię.

## Kompilacja

W katalogu głównym projektu wykonaj:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Projekt CMake używa `find_package(SDL3 REQUIRED CONFIG)` i łączy program z `SDL3::SDL3`. Przed konfiguracją zainstaluj pliki developerskie SDL3, korzystając z menedżera pakietów lub instrukcji właściwych dla systemu operacyjnego.

Plik wykonywalny nazywa się `ePS1mu` (w systemie Windows może otrzymać rozszerzenie `.exe`).

## Uruchamianie

```sh
./build/ePS1mu /ścieżka/do/bios.bin
```

Opcjonalnie można wczytać plik PS-X EXE:

```sh
./build/ePS1mu /ścieżka/do/bios.bin /ścieżka/do/program.exe
```

Argument BIOS-u jest wymagany. Opcjonalny plik wykonywalny jest przekazywany do procedury wczytywania PS-X EXE w CPU. Program zgłasza błąd i kończy działanie, jeśli BIOS nie może zostać wczytany lub ma niewłaściwy rozmiar albo jeśli nie można otworzyć opcjonalnego pliku EXE.

## Sterowanie klawiaturą

Interfejs mapuje stan klawiatury na jeden kontroler cyfrowy. Wewnętrznie przyciski są aktywne stanem niskim.

| Przycisk kontrolera | Klawisz |
|---|---|
| Select | Prawy Shift |
| Start | Enter |
| D-pad góra / prawo / dół / lewo | Klawisze strzałek |
| L2 / R2 | `1` / `2` |
| L1 / R1 | `Q` / `W` |
| Triangle / Circle | `S` / `C` |
| Cross / Square | `X` / `Z` |

Kliknij **Show VRAM** na górnym pasku, aby otworzyć osobne okno podglądu VRAM o rozmiarze 1024 × 512. Zamknij to okno lub ponownie kliknij przycisk na pasku, aby je ukryć.

## Struktura projektu

Układ katalogów i plików jest taki sam jak w sekcji angielskiej: `CMakeLists.txt`, `LICENSE` oraz katalog `src/` zawierający moduły CPU, magistrali, GPU, GTE, SPU, CD-ROM, kontrolera i interfejsu SDL3.

## Znane ograniczenia

Implementacja jest częściowa. Przykłady widoczne w kodzie:

- CD-ROM jest minimalnym kontrolerem bez włożonej płyty; nie implementuje pełnego odczytu nośników.
- SIO0 obsługuje jeden kontroler cyfrowy w porcie 1; karty pamięci nie są zaimplementowane.
- Obsługa DMA jest częściowa i obejmuje wybrane transfery GPU, czyszczenie tablicy kolejności oraz transfery SPU.
- Źródła zegara liczników systemowych są przybliżone.
- Funkcje SPU, takie jak pogłos, szum, modulacja wysokości dźwięku i sweep, nie są w pełni zaimplementowane.
- Obsługa poleceń GPU i renderowanie obejmują tylko część sprzętu.
- Nie należy zakładać dokładności cyklowej CPU, GTE ani całego sprzętu.
- Interfejs działa z interwałem klatek przeznaczonym dla PAL (20 ms).

Ograniczenia te mogą uniemożliwiać uruchamianie lub poprawne renderowanie komercyjnych gier i programów homebrew.

## Licencja

Pakiet zawiera **Apache License 2.0** w pliku `LICENSE`. Pełne warunki znajdują się w tym pliku. BIOS nie jest dołączony i nie jest objęty licencją projektu.

---

<a id="deutsch"></a>
# Deutsch

## ePS1mu

Ein kleiner, experimenteller PlayStation-(PS1-)Emulator in C++20. Das Projekt implementiert Teile der Konsolen-Subsysteme und bietet eine SDL3-basierte Desktop-Oberfläche für Video, Audio, Tastatureingaben und die VRAM-Ansicht.

> **Projektstatus:** Dies ist ein unvollständiger Emulator und keine auf Kompatibilität ausgelegte Veröffentlichung. Einige Hardwarefunktionen sind vereinfacht oder nicht implementiert. Die Kompatibilität mit Spielen ist anhand des bereitgestellten Quellcodes nicht nachgewiesen.

## Derzeit implementierte Funktionen

- **CPU:** Ausführung von MIPS-R3000A-artigen Instruktionen, einschließlich einer Teilmenge von COP0 sowie Load- und Branch-Delay-Behandlung.
- **GTE:** Geometry-Transformation-Engine-Operationen, darunter Projektion, Matrix-/Vektoroperationen, Clipping, Tiefeninterpolation und Farboperationen.
- **GPU:** 16-Bit-VRAM mit 1024 × 512 Pixeln, GP0-/GP1-Befehlsverarbeitung, grundlegendes Zeichnen von Polygonen und Rechtecken, Texturierung, Konfiguration des Anzeigebereichs und ein separates VRAM-Ansichtsfenster.
- **SPU:** 24 ADPCM-Stimmen, ADSR-Hüllkurven, 512 KiB Sound-RAM, DMA-Zugriff und interleavte Stereoausgabe mit 44,1 kHz. Reverb, Rauschen, Pitch-Modulation und weitere Funktionen sind nicht vollständig implementiert.
- **Systembus:** 2 MiB RAM, ein 512-KiB-BIOS-Bereich, speicherabgebildeter Gerätezugriff, Interruptregister, drei vereinfachte Root-Counter und teilweise DMA-Unterstützung.
- **Eingabe:** Ein digitaler Controller an Port 1, über die Tastatur gesteuert.
- **CD-ROM:** Minimale Controller-Implementierung; der Quellcode beschreibt ein Laufwerk ohne eingelegte Disc.
- **Frontend:** SDL3-Fenster, 4:3-Darstellung mit Letterboxing, Audiowiedergabe und optionales VRAM-Fenster.

## Voraussetzungen

- C++20-kompatibler Compiler
- CMake 3.20 oder neuer
- SDL3-Entwicklungspaket mit verfügbarer CMake-Konfigurationsdatei
- Ein legal beschafftes PlayStation-BIOS-Abbild mit exakt **512 KiB (524.288 Byte)**

Das BIOS ist nicht in diesem Projektpaket enthalten. Eine legal beschaffte eigene Kopie muss bereitgestellt werden.

## Kompilieren

Im Projektstammverzeichnis ausführen:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Das CMake-Projekt verwendet `find_package(SDL3 REQUIRED CONFIG)` und verknüpft das Programm mit `SDL3::SDL3`. Installiere vor der Konfiguration die SDL3-Entwicklungsdateien gemäß den Anweisungen oder dem Paketmanager deines Betriebssystems.

Die ausführbare Datei heißt `ePS1mu` (unter Windows kann sie die Endung `.exe` haben).

## Starten

```sh
./build/ePS1mu /pfad/zu/bios.bin
```

Optional kann eine PS-X-EXE-Datei geladen werden:

```sh
./build/ePS1mu /pfad/zu/bios.bin /pfad/zu/program.exe
```

Das BIOS-Argument ist erforderlich. Die optionale ausführbare Datei wird an den PS-X-EXE-Lader der CPU übergeben. Das Programm meldet einen Fehler und beendet sich, wenn das BIOS nicht geladen werden kann oder die falsche Größe hat oder wenn die optionale EXE-Datei nicht geöffnet werden kann.

## Tastatursteuerung

Das Frontend bildet den Tastaturstatus auf einen digitalen Controller ab. Intern sind die Tasten aktiv-low.

| Controller-Taste | Tastatur |
|---|---|
| Select | Rechte Umschalttaste |
| Start | Enter |
| Steuerkreuz oben / rechts / unten / links | Pfeiltasten |
| L2 / R2 | `1` / `2` |
| L1 / R1 | `Q` / `W` |
| Triangle / Circle | `S` / `C` |
| Cross / Square | `X` / `Z` |

Klicke in der oberen Werkzeugleiste auf **Show VRAM**, um das separate VRAM-Fenster mit 1024 × 512 Pixeln zu öffnen. Schließe das Fenster oder klicke erneut auf die Schaltfläche, um es auszublenden.

## Projektstruktur

Die Verzeichnisstruktur entspricht dem englischen Abschnitt: `CMakeLists.txt`, `LICENSE` und das Verzeichnis `src/` mit den Modulen für CPU, Bus, GPU, GTE, SPU, CD-ROM, Controller und SDL3-Frontend.

## Bekannte Einschränkungen

Die Implementierung ist bewusst unvollständig. Im Quellcode erkennbare Beispiele:

- CD-ROM ist ein minimaler Controller ohne eingelegte Disc und unterstützt kein vollständiges Lesen von Datenträgern.
- SIO0 unterstützt einen digitalen Controller an Port 1; Speicherkarten sind nicht implementiert.
- Die DMA-Unterstützung ist teilweise implementiert und umfasst ausgewählte GPU-Transfers, das Löschen der Ordering Table und SPU-Transfers.
- Die Taktquellen der Root-Counter werden angenähert.
- SPU-Funktionen wie Reverb, Rauschen, Pitch-Modulation und Sweeps sind nicht vollständig implementiert.
- GPU-Befehlsverarbeitung und Rendering decken nur einen Teil der Hardware ab.
- Zyklusgenauigkeit für CPU, GTE oder das Gesamtsystem darf nicht vorausgesetzt werden.
- Das Frontend verwendet ein PAL-orientiertes Frameintervall von 20 ms.

Diese Einschränkungen können verhindern, dass kommerzielle Spiele oder Homebrew-Programme starten oder korrekt dargestellt werden.

## Lizenz

Das Paket enthält die **Apache License 2.0** in der Datei `LICENSE`. Die vollständigen Bedingungen stehen in dieser Datei. Das BIOS ist nicht enthalten und fällt nicht unter die Projektlizenz.

---

<a id="russian"></a>
# Русский

## ePS1mu

Небольшой экспериментальный эмулятор PlayStation (PS1), написанный на C++20. Проект частично реализует подсистемы консоли и предоставляет настольный интерфейс на SDL3 для вывода изображения и звука, управления с клавиатуры и просмотра VRAM.

> **Состояние проекта:** Это незавершённый эмулятор, а не релиз с гарантированной совместимостью. Некоторые аппаратные функции упрощены или не реализованы. Совместимость с играми по предоставленному исходному коду не подтверждена.

## Реализованные на данный момент функции

- **CPU:** выполнение инструкций в стиле MIPS R3000A, включая подмножество COP0 и обработку задержек загрузки и переходов.
- **GTE:** операции Geometry Transformation Engine, включая проецирование, операции с матрицами и векторами, отсечение, коррекцию глубины и обработку цвета.
- **GPU:** 16-битная VRAM размером 1024 × 512, обработка команд GP0/GP1, базовая отрисовка полигонов и прямоугольников, текстурирование, настройка области вывода и отдельное окно просмотра VRAM.
- **SPU:** 24 ADPCM-голоса, огибающие ADSR, 512 КиБ звуковой памяти, доступ DMA и чередующийся стереовыход с частотой 44,1 кГц. Реверберация, шум, модуляция высоты тона и другие функции реализованы не полностью.
- **Системная шина:** 2 МиБ RAM, область BIOS размером 512 КиБ, доступ к устройствам через memory-mapped I/O, регистры прерываний, три упрощённых системных счётчика и частичная поддержка DMA.
- **Ввод:** один цифровой контроллер в порту 1, управление с клавиатуры.
- **CD-ROM:** минимальная реализация контроллера; в исходном коде он описан как привод без диска.
- **Интерфейс:** окно SDL3, вывод изображения 4:3 с сохранением пропорций, воспроизведение звука и дополнительное окно VRAM.

## Требования

- Компилятор с поддержкой C++20
- CMake версии 3.20 или новее
- Пакет разработки SDL3 с доступной конфигурацией CMake
- Законно полученный образ BIOS PlayStation точного размера **512 КиБ (524 288 байт)**

BIOS не входит в состав проекта. Необходимо самостоятельно предоставить законно полученную копию.

## Сборка

Выполните команды из корневого каталога проекта:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Проект CMake использует `find_package(SDL3 REQUIRED CONFIG)` и связывает программу с `SDL3::SDL3`. Перед конфигурацией установите файлы разработки SDL3 согласно инструкциям или через менеджер пакетов вашей операционной системы.

Исполняемый файл называется `ePS1mu` (в Windows он может иметь расширение `.exe`).

## Запуск

```sh
./build/ePS1mu /путь/к/bios.bin
```

При необходимости можно загрузить файл PS-X EXE:

```sh
./build/ePS1mu /путь/к/bios.bin /путь/к/program.exe
```

Аргумент BIOS обязателен. Дополнительный исполняемый файл передаётся загрузчику PS-X EXE в CPU. Программа сообщает об ошибке и завершает работу, если BIOS не удалось загрузить, его размер неверен или дополнительный EXE-файл не удалось открыть.

## Управление с клавиатуры

Интерфейс преобразует состояние клавиатуры в сигналы одного цифрового контроллера. Внутри эмулятора кнопки имеют активный низкий уровень.

| Кнопка контроллера | Клавиша |
|---|---|
| Select | Правый Shift |
| Start | Enter |
| D-pad вверх / вправо / вниз / влево | Клавиши со стрелками |
| L2 / R2 | `1` / `2` |
| L1 / R1 | `Q` / `W` |
| Triangle / Circle | `S` / `C` |
| Cross / Square | `X` / `Z` |

Нажмите **Show VRAM** на верхней панели, чтобы открыть отдельное окно просмотра VRAM размером 1024 × 512. Закройте это окно или повторно нажмите кнопку на панели, чтобы скрыть его.

## Структура проекта

Структура каталогов соответствует английскому разделу: `CMakeLists.txt`, `LICENSE` и каталог `src/`, содержащий модули CPU, системной шины, GPU, GTE, SPU, CD-ROM, контроллера и интерфейса SDL3.

## Известные ограничения

Реализация намеренно неполная. Примеры, подтверждаемые исходным кодом:

- CD-ROM представлен минимальным контроллером без диска; полноценное чтение дисков не реализовано.
- SIO0 поддерживает один цифровой контроллер в порту 1; карты памяти не реализованы.
- Поддержка DMA частичная: реализованы отдельные передачи GPU, очистка таблицы порядка и передачи SPU.
- Источники тактирования системных счётчиков моделируются приближённо.
- Функции SPU, такие как реверберация, шум, модуляция высоты тона и sweep, реализованы не полностью.
- Поддерживается только часть команд GPU и возможностей рендеринга.
- Не следует рассчитывать на точность по тактам для CPU, GTE или всей системы.
- Интерфейс использует интервал кадров, ориентированный на PAL (20 мс).

Эти ограничения могут мешать запуску коммерческих игр и homebrew-программ или приводить к некорректному отображению.

## Лицензия

В пакет включена **Apache License 2.0** в файле `LICENSE`. Полный текст условий находится в этом файле. BIOS не включён в пакет и не распространяется по лицензии проекта.
