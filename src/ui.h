#pragma once
#include <LovyanGFX.hpp>
#include "fortune.h"
#include "scene.h"
enum Page : uint8_t { PAGE_SCENE, PAGE_TODAY, PAGE_MONEY, PAGE_LOVE, PAGE_DETAIL, PAGE_WEEK, PAGE_MONTH, PAGE_FUTURE, PAGE_ERA, PAGE_COUNT };
constexpr int SCREEN_W = 320, SCREEN_H = 240, BAND_H = 40;
struct View { Reading r; Outlook o; bool morning; };
bool uiBegin();
// Living picture. Call sceneSet / sceneFrame first; every strip must be drawn at y0 = strip top.
void uiScene(lgfx::LGFX_Sprite& g, int y0, const View& v);
// Each draws the whole screen shifted up by y0, so it can be painted in strips.
void uiPage(lgfx::LGFX_Sprite& g, int y0, Page p, const View& v);
void uiMessage(lgfx::LGFX_Sprite& g, int y0, const char* title, const char* a, const char* b);
void uiSetup(lgfx::LGFX_Sprite& g, int y0, const char* ap, const char* pass);
int uiWorstFit(const char** worst);   // checks every sentence; returns how many do not fit
