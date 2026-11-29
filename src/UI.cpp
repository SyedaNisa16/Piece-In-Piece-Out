#include "UI.h"
#include <string>
#include <vector>
#include <sstream>

static void ShadowText(Font font, const char* text, Vector2 pos, float size, Color color) {
    DrawTextEx(font, text, {pos.x+1,pos.y+2}, size, 1, Fade(BLACK,0.7f));
    DrawTextEx(font, text, pos, size, 1, color);
}

void DrawDetectiveBox(Rectangle area, const char* line1, const char* line2, Font font) {
    Color border = {138,100,71,255};
    Color paper = {216,193,154,255};
    DrawRectangleRec({area.x+4,area.y+5,area.width,area.height}, Fade(BLACK,0.45f));
    DrawRectangleRec(area, {43,29,22,255});
    DrawRectangleLinesEx(area,3,border);
    DrawLineEx({area.x+12,area.y+35},{area.x+area.width-12,area.y+35},1,border);
    ShadowText(font,"DETECTIVE",{area.x+12,area.y+7},22,Color{201,154,58,255});
    float size = area.width < 400 ? 17.0f : 18.0f;
    float maxWidth = area.width - 28;
    float maxHeight = area.height - (area.width < 400 ? 56 : 71);
    const char* lines[2] = {line1,line2};
    std::vector<std::string> wrapped;
    // Wrap words first; only reduce the font if the wrapped text is too tall.
    for (;;) {
        wrapped.clear();
        bool fits = true;
        for (int i=0;i<2;i++) {
            if (!lines[i] || !*lines[i]) continue;
            std::istringstream words(lines[i]);
            std::string word, line;
            while (words >> word) {
                std::string candidate = line.empty() ? word : line + " " + word;
                if (!line.empty() && MeasureTextEx(font,candidate.c_str(),size,1).x > maxWidth) {
                    wrapped.push_back(line);
                    line = word;
                } else line = candidate;
                if (MeasureTextEx(font,line.c_str(),size,1).x > maxWidth) fits = false;
            }
            if (!line.empty()) wrapped.push_back(line);
        }
        if (fits && wrapped.size() * (size+5) <= maxHeight) break;
        if (size <= 1) return;
        size -= 0.5f;
    }
    for (size_t i=0;i<wrapped.size();i++)
        ShadowText(font,wrapped[i].c_str(),{area.x+12,area.y+45+(float)i*(size+5)},size,paper);
}
