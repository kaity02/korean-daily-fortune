// Backgrounds and ornaments for the reading pages. All paint into a 320-wide 16-bit strip and respect its clip.
#pragma once
#include <LovyanGFX.hpp>
enum Orn { O_PLUM, O_JAR, O_POUCH, O_LANTERN, O_EAVE, O_CLOUD, O_CRANE, O_MAGPIE, O_CARP, O_PEONY, O_LOTUS, O_DUCKS, O_BOOKS, O_TIGER, O_BUTTERFLY, O_TEA,
           O_COINS, O_PIG, O_TOAD, O_PERSIMMON, O_TREASURE, O_KNOT, O_GEESE, O_SHOES, O_TREES, O_BRIDGE };
struct Tint { int month = 1; uint32_t red = 0; float light = 1; uint8_t alpha = 255; bool flip = false, half = false; };   // red: recolours the pouch
void decorArt(lgfx::LGFX_Sprite& g, int y0, Orn o, int x, int y, const Tint& t = Tint());
void decorPaper(lgfx::LGFX_Sprite& g, int y0);
void decorSky(lgfx::LGFX_Sprite& g, int y0, uint32_t top, uint32_t bottom);
void decorChart(lgfx::LGFX_Sprite& g, int y0);
void decorGlow(lgfx::LGFX_Sprite& g, int y0, int cx, int cy, int r, uint32_t c, float k);
void decorDisc(lgfx::LGFX_Sprite& g, int y0, int cx, int cy, float r, uint32_t c, float k, float elong = 180);
void decorRidges(lgfx::LGFX_Sprite& g, int y0, uint32_t ink);
void decorLacquer(lgfx::LGFX_Sprite& g, int y0);
void decorPatchwork(lgfx::LGFX_Sprite& g, int y0);
