#include "core/tile_ref.h"

namespace {
constexpr QStringView EMPTY_TILE_TEXT = u"EMPTY";
}  // namespace

bool TileRef::isEmpty() const { return tilesetId.isEmpty() || x < 0 || y < 0; }

QString TileRef::toString() const {
    if (isEmpty()) {
        return EMPTY_TILE_TEXT.toString();
    }
    return QString("%1:%2,%3").arg(tilesetId).arg(x).arg(y);
}

std::optional<TileRef> TileRef::parse(QStringView text) {
    if (text == EMPTY_TILE_TEXT) {
        return TileRef{};
    }

    // Expected layout: '<tilesetId>:<x>,<y>'
    const qsizetype idSeparator = text.indexOf(u':');
    const qsizetype coordinateSeparator =
            idSeparator >= 0 ? text.indexOf(u',', idSeparator + 1) : -1;
    if (idSeparator <= 0 || coordinateSeparator <= idSeparator + 1 ||
        coordinateSeparator >= text.size() - 1 || text.indexOf(u':', idSeparator + 1) >= 0) {
        return std::nullopt;
    }

    bool xIsNumber = false;
    bool yIsNumber = false;
    const int x =
            text.sliced(idSeparator + 1, coordinateSeparator - idSeparator - 1).toInt(&xIsNumber);
    const int y = text.sliced(coordinateSeparator + 1).toInt(&yIsNumber);
    if (!xIsNumber || !yIsNumber || x < 0 || y < 0) {
        return std::nullopt;
    }

    return TileRef{text.first(idSeparator).toString(), x, y};
}
