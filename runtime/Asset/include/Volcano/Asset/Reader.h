#ifndef VOLCANO_ASSET_READER_H
#define VOLCANO_ASSET_READER_H

#include <optional>

#include <QByteArray>
#include <QString>
#include <QUrl>

#include <Volcano/Common.h>

VOLCANO_BEGIN
namespace Asset {

class Reader {
public:
    static std::optional<QByteArray> read(const QUrl& source, QString* error = nullptr);
};

}
VOLCANO_END

#endif // VOLCANO_ASSET_READER_H
