# Korean daily fortune display 🇰🇷

A small touch display that paints a new Korean fortune every day, worked out on the board itself from one person's birth date. It combines 사주 (the four pillars), the moon's sign and numerology. This started as a small gift for my relatives, and became a much bigger project than I had expected!

![The eight reading screens](docs/screens.png)

It rests on an animated 일월오봉도, the painting of the sun, moon and five peaks that stood behind the Joseon throne. The light follows the real sun, the moon shows its real phase, and the seasons bring snow, petals, fireflies and leaves.

![The living picture at six times of day and year](docs/scenes.png)

All pictures here use the made-up sample birth date in `include/personal.example.h`.

## What it shows

Swipe to move between the screens:

1. The living picture, with today's headline and stars
2. **오늘**: today's reading, lucky colour, number and direction
3. **재물운**: money
4. **인연운**: relationships
5. The details behind today: 사주, moon sign and number
6. **이번 주**: seven lanterns, one for each day
7. **이번 달**: this month and its best days
8. This year and next
9. **대운**: the next ten-year period

There are almost 800 original sentences. In tests of 240 made-up birth dates over ten years, no full reading repeated and, apart from the short headlines, no daily sentence came back within 45 days. The paintings follow the words: magpies for news, a carp for effort rewarded, a golden toad for luck with money.

## What you need

- An ELEGOO ESP32 2.8" touch display, or another board with the same wiring as the ESP32-2432S028R ("Cheap Yellow Display")
- A USB data cable
- [PlatformIO](https://platformio.org/install), either in VS Code or on the command line

## Make your own

1. Get the project. Click **Code**, then **Download ZIP**, on GitHub, or clone it:

   ```bash
   git clone https://github.com/kaity02/korean-daily-fortune.git
   ```

2. Copy `include/personal.example.h` to `include/personal.h`:

   ```bash
   cp include/personal.example.h include/personal.h
   ```

3. In `include/personal.h`, fill in the birth details, and the time zone, UTC offset and latitude of the place where the display will live.
4. Plug in the board and install:

   ```bash
   pio run -t upload
   ```

5. The screen shows a QR code. Scan it with a phone to join the display's own network, then pick your home Wi-Fi on the page that opens.

The display uses Wi-Fi to set its clock, to accept updates and to answer the small web pages described below. The readings never leave your home network. To choose a different network later, hold the BOOT button on the back for 5 seconds. To turn the picture upside down, hold a finger still on the screen for 1.5 seconds.

If the colours look like a photo negative, or red and blue are swapped, set `cfg.invert` or `cfg.rgb_order` in `include/board.h`: under `_panel` for an ILI9341 screen, or `_panelAlt` for an ST7789.

## Keep birth details private

- Put real details only in `include/personal.h` and `secrets.ini`. Both are listed in `.gitignore`, so Git leaves them out. Do not edit the `.example` files with real details, because those are shared.
- Pictures give hints too. The 사주 line, the 대운 screen and the readings all depend on the birth date. That goes for photos of the display and for the images in `preview/`, which use your real details. Leave `preview/` out of your repository.
- The program you build contains the birth details as well, so do not share the finished firmware files.
- Anyone on the same Wi-Fi can open `http://fortune.local/screen.bmp` to see the screens, `/status` to see the display's state, and `/swipe` to change the page. These have no password.

## Update over Wi-Fi

Updates over Wi-Fi are off until you set a password. Copy `secrets.example.ini` to `secrets.ini`, fill in a long password, and install once by cable. After that:

```bash
pio run -e wifi -t upload
```

## Change it

| To change | Edit |
|---|---|
| Sentences | `src/text.h`, `src/luck_text.h` |
| Which painting goes with which words | `src/theme.h` |
| Paintings | `tools/decor.cpp`, `tools/paint.cpp` |
| Screens | `src/ui.cpp` |
| Scoring | `src/fortune.cpp` |
| Font and thickness | `tools/genfonts.py` |

Then run the checks, which rebuild the fonts and paintings, confirm that every sentence fits its screen, and draw the screens into `preview/`:

```bash
tools/check.sh
```

This needs Python 3 with Pillow, a C++ compiler and SDL2. The SDL2 paths in `platformio.ini` suit Homebrew on Apple silicon; adjust them for other computers. The program uses about 96% of the space on the board, so large additions need something else to shrink.

## How a reading is made

- **사주:** the pillars come from the real position of the sun, so months turn at the solar terms (절기) and the year at 입춘. Each day's stem is read against the birth day's stem (십신), and its branch against the birth branches (합, 충, 형, 해).
- **Moon and numbers:** the moon's sign is compared with the birth sun sign. The numbers are the usual personal year, month and day numbers.
- **Together** they give the score and choose the sentences. The same date always gives the same reading.

The weights are this project's own and follow no particular school. A few simple choices: the day changes at midnight, birth times are used as given without a solar-time correction, and birth times from 23:00 keep the same day pillar.

It is made for enjoyment. The sentences are kept gentle on purpose, and they are not medical, legal or financial advice.

## Licences

The code, sentences and paintings are under the [MIT licence](LICENSE). The font is [Gowun Dodum](https://github.com/yangheeryu/Gowun-Dodum), under the [SIL Open Font License](fonts/OFL-GowunDodum.txt); `src/fonts.h` is made from it and stays under that licence. PlatformIO downloads [LovyanGFX](https://github.com/lovyan03/LovyanGFX) and [WiFiManager](https://github.com/tzapu/WiFiManager), which have their own licences.
