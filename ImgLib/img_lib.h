#pragma once

#include <array>
#include <cassert>
#include <cstddef>
#include <vector>

namespace img_lib {

struct Size {
    int width;
    int height;
};

struct Color {
    static Color Black() {
        return {std::byte{0}, std::byte{0}, std::byte{0}, std::byte{255}};
    }

    std::byte r, g, b, a;
};

class Image {
public:
    // СЃРѕР·РґР°С‘С‚ РїСѓСЃС‚РѕРµ РёР·РѕР±СЂР°Р¶РµРЅРёРµ
    Image() = default;

    // СЃРѕР·РґР°С‘С‚ РёР·РѕР±СЂР°Р¶РµРЅРёРµ Р·Р°РґР°РЅРЅРѕРіРѕ СЂР°Р·РјРµСЂР°, Р·Р°РїРѕР»РЅСЏСЏ РµРіРѕ Р·Р°РґР°РЅРЅС‹Рј С†РІРµС‚РѕРј
    Image(int w, int h, Color fill);

    // РіРµС‚С‚РµСЂС‹ РґР»СЏ РѕС‚РґРµР»СЊРЅРѕРіРѕ РїРёРєСЃРµР»СЏ РёР·РѕР±СЂР°Р¶РµРЅРёСЏ
    Color GetPixel(int x, int y) const {
        return const_cast<Image*>(this)->GetPixel(x, y);
    }
    Color& GetPixel(int x, int y) {
        assert(x < GetWidth() && y < GetHeight() && x >= 0 && y >= 0);
        return GetLine(y)[x];
    }

    // РіРµС‚С‚РµСЂ РґР»СЏ Р·Р°РґР°РЅРЅРѕР№ СЃС‚СЂРѕРєРё РёР·РѕР±СЂР°Р¶РµРЅРёСЏ
    Color* GetLine(int y);
    const Color* GetLine(int y) const;

    int GetWidth() const;
    int GetHeight() const;

    // С€Р°Рі Р·Р°РґР°С‘С‚ СЃРјРµС‰РµРЅРёРµ СЃРѕСЃРµРґРЅРёС… СЃС‚СЂРѕРє РёР·РѕР±СЂР°Р¶РµРЅРёСЏ
    // РѕРЅ РѕР±С‹С‡РЅРѕ СЃРѕРІРїР°РґР°РµС‚ СЃ С€РёСЂРёРЅРѕР№, РЅРѕ РјРѕР¶РµС‚ Р±С‹С‚СЊ Р±РѕР»СЊС€Рµ РЅРµС‘
    int GetStep() const;

    // Р±СѓРґРµРј СЃС‡РёС‚Р°С‚СЊ РёР·РѕР±СЂР°Р¶РµРЅРёРµ РєРѕСЂСЂРµРєС‚РЅС‹Рј, РµСЃР»Рё
    // РµРіРѕ РїР»РѕС‰Р°РґСЊ РїРѕР»РѕР¶РёС‚РµР»СЊРЅР°
    explicit operator bool() const {
        return GetWidth() > 0 && GetHeight() > 0;
    }

    bool operator!() const {
        return !operator bool();
    }

private:
    int width_ = 0;
    int height_ = 0;
    int step_;

    std::vector<Color> pixels_;
};

}  // namespace img_lib