#include "PackageCategories.hpp"

namespace {

PackageCategory category(const QString& name, const QString& icon, const QString& pattern) {
    return { name, icon, QRegularExpression(pattern, QRegularExpression::CaseInsensitiveOption) };
}

}

// Checked with the names of all packages and the slots of all items, as of December 2026. A few
// packs have items of several kinds, and are listed by what is in them.
const QList<PackageCategory>& packageCategories() {
    static const QString core = "(Core|Engine|GFxUI|IpDrv|WinDrv|AkAudio|ProjectX|TAGame|Startup|GuidCache|OnlineSubsystem.*)$";
    static const QList<PackageCategory> instance = {
        category("Core", "hardware/cpu", "^" + core),
        // Everything but levels and Core ends in _SF, so this also finds new maps
        category("Maps", "navigation/map", "^(?!" + core + ")(?!.*_SF$)"),
        category("Cars", "misc/meter-high", "^Body_(?!.*Skin)"),
        category("Toppers", "misc/education", "^(Hat_|Crown_|Pack_.*(Hats|Helmets))"),
        category("Antennas", "navigation/flag", "^(Antenna_|AT_|Pennant_|(Country|Streamer|Tourney)?Flag_|Pack_(.*Flags|BB_SF|BB_T_SF|NBA))"),
        category("Wheels", "hardware/disk", "^Wheel"),
        category("Boosts", "media/seek-forward", "^(Boost|S11_SR)"),
        category("Trails", "misc/stars", "^SS_"),
        category("Goal Explosions", "misc/sun", "^(Explosion_|Pack_.*Explosions)"),
        category("Decals", "misc/paint-brush-thin", "^(Skins?_|Body_.*Skin|Pack_.*(Skin|Decals|RLCS|SphereGulp))"),
        category("Borders", "shape/borders", "^AvatarBorder_"),
        category("Banners", "misc/id-card", "^(PlayerBanner_|Pack_.*Banner)"),
        // Includes the sounds of maps and the player anthems
        category("Audio", "audio/speaker-2", "^(AkAudio$|GFxSounds_|Anthem_|Album_|MX_)|_SFX$|_Audio(_Map)?$"),
        category("Engine Sounds", "misc/wave", "^EngineAudio_"),
        category("Paint Finishes", "misc/paint-bucket-drop", "^PaintFinish_"),
    };
    return instance;
}

quint32 categoriesOf(const QString& package) {
    quint32 bits = 0;
    for (int i = 0; i < packageCategories().size(); ++i) {
        if (packageCategories()[i].pattern.match(package).hasMatch()) {
            bits |= 1u << i;
        }
    }
    return bits;
}
