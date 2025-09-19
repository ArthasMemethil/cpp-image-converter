#include "ppm_image.h"

#include <array>
#include <fstream>
#include <string_view>

using namespace std;

namespace img_lib {

static const string_view PPM_SIG = "P6"sv;
static const int PPM_MAX = 255;

bool SavePPM(const Path& file, const Image& image) {
    ofstream out(file, ios::binary);

    out << PPM_SIG << '\n' << image.GetWidth() << ' ' << image.GetHeight() << '\n' << PPM_MAX << '\n';

    const int w = image.GetWidth();
    const int h = image.GetHeight();
    std::vector<char> buff(w * 3);

    for (int y = 0; y < h; ++y) {
        const Color* line = image.GetLine(y);
        for (int x = 0; x < w; ++x) {
            buff[x * 3 + 0] = static_cast<char>(line[x].r);
            buff[x * 3 + 1] = static_cast<char>(line[x].g);
            buff[x * 3 + 2] = static_cast<char>(line[x].b);
        }
        out.write(buff.data(), w * 3);
    }

    return out.good();
}

Image LoadPPM(const Path& file) {
    // РѕС‚РєСЂС‹РІР°РµРј РїРѕС‚РѕРє СЃ С„Р»Р°РіРѕРј ios::binary
    // РїРѕСЃРєРѕР»СЊРєСѓ Р±СѓРґРµРј С‡РёС‚Р°С‚СЊ РґР°РЅРЅС‹Рµ РІ РґРІРѕРёС‡РЅРѕРј С„РѕСЂРјР°С‚Рµ
    ifstream ifs(file, ios::binary);
    if(!ifs.is_open()){
        return {};
    }
    
    std::string sign;
    int w, h, color_max;

    // С‡РёС‚Р°РµРј Р·Р°РіРѕР»РѕРІРѕРє: РѕРЅ СЃРѕРґРµСЂР¶РёС‚ С„РѕСЂРјР°С‚, СЂР°Р·РјРµСЂС‹ РёР·РѕР±СЂР°Р¶РµРЅРёСЏ
    // Рё РјР°РєСЃРёРјР°Р»СЊРЅРѕРµ Р·РЅР°С‡РµРЅРёРµ С†РІРµС‚Р°
    ifs >> sign >> w >> h >> color_max;

    // РјС‹ РїРѕРґРґРµСЂР¶РёРІР°РµРј РёР·РѕР±СЂР°Р¶РµРЅРёСЏ С‚РѕР»СЊРєРѕ С„РѕСЂРјР°С‚Р° P6
    // СЃ РјР°РєСЃРёРјР°Р»СЊРЅС‹Рј Р·РЅР°С‡РµРЅРёРµРј С†РІРµС‚Р° 255
    if (sign != PPM_SIG || color_max != PPM_MAX) {
        return {};
    }

    // РїСЂРѕРїСѓСЃРєР°РµРј РѕРґРёРЅ Р±Р°Р№С‚ - СЌС‚Рѕ РєРѕРЅРµС† СЃС‚СЂРѕРєРё
    const char next = ifs.get();
    if (next != '\n') {
        return {};
    }

    Image result(w, h, Color::Black());
    std::vector<char> buff(w * 3);

    for (int y = 0; y < h; ++y) {
        Color* line = result.GetLine(y);
        ifs.read(buff.data(), w * 3);

        for (int x = 0; x < w; ++x) {
            line[x].r = static_cast<byte>(buff[x * 3 + 0]);
            line[x].g = static_cast<byte>(buff[x * 3 + 1]);
            line[x].b = static_cast<byte>(buff[x * 3 + 2]);
        }
    }

    return result;
}

}  // namespace img_lib