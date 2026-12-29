#include "PackageCategories.hpp"

#include <QRegularExpression>

namespace {

struct Category {
    QString name;
    QRegularExpression pattern;
};

Category category(const QString& name, const QString& pattern) {
    return { name, QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption) };
}

// Checked with the names of all packages and the slots of all items, as of December 2026. A few
// packs have items of several kinds, and are listed by what is in them.
const QList<Category>& categories() {
    static const QString core = "(Core|Engine|GFxUI|IpDrv|WinDrv|AkAudio|ProjectX|TAGame|Startup|GuidCache|OnlineSubsystem.*)$";
    static const QList<Category> instance = {
        category("Core", "^" + core),
        // Everything but levels and Core ends in _SF, so this also finds new maps
        category("Maps", "^(?!" + core + ")(?!.*_SF$)"),
        category("Cars", "^Body_(?!.*Skin)"),
        category("Toppers", "^(Hat_|Crown_|Pack_.*(Hats|Helmets))"),
        category("Antennas", "^(Antenna_|AT_|Pennant_|(Country|Streamer|Tourney)?Flag_|Pack_(.*Flags|BB_SF|BB_T_SF|NBA))"),
        category("Wheels", "^Wheel"),
        category("Boosts", "^(Boost|S11_SR)"),
        category("Trails", "^SS_"),
        category("Goal Explosions", "^(Explosion_|Pack_.*Explosions)"),
        category("Decals", "^(Skins?_|Body_.*Skin|Pack_.*(Skin|Decals|RLCS|SphereGulp))"),
        category("Borders", "^AvatarBorder_"),
        category("Banners", "^(PlayerBanner_|Pack_.*Banner)"),
        // Includes the sounds of maps and the player anthems
        category("Audio", "^(AkAudio$|GFxSounds_|Anthem_|Album_|MX_)|_SFX$|_Audio(_Map)?$"),
        category("Engine Sounds", "^EngineAudio_"),
        category("Paint Finishes", "^PaintFinish_"),
    };
    return instance;
}

}

QStringList packageCategories() {
    QStringList names;
    for (const Category& category : categories()) {
        names.append(category.name);
    }
    return names;
}

quint32 categoriesOf(const QString& package) {
    quint32 bits = 0;
    for (int i = 0; i < categories().size(); ++i) {
        if (categories()[i].pattern.match(package).hasMatch()) {
            bits |= 1u << i;
        }
    }
    return bits;
}
