#include <Volcano/Asset/Reader.h>

#include <QFile>

#include <Volcano/Diagnostic.h>

VOLCANO_BEGIN
namespace Asset {

std::optional<QByteArray> Reader::read(const QUrl& source, QString* error) {
    if (error) {
        error->clear();
    }

    QString path;
    if (source.scheme() == QStringLiteral("qrc")) {
        path = QStringLiteral(":") + source.path();
    } else if (source.isLocalFile()) {
        path = source.toLocalFile();
    } else if (source.isRelative()) {
        path = source.path();
    }

    QFile file(path);
    if (path.isEmpty() || !file.open(QIODevice::ReadOnly)) {
        const QString message = path.isEmpty() ? QStringLiteral("Unsupported or empty asset URL") : file.errorString();
        if (error) {
            *error = message;
        }
        qCWarning(assetLog) << "Could not open asset" << source << message;
        return std::nullopt;
    }

    auto data = file.readAll();
    if (file.error() != QFileDevice::NoError) {
        if (error) {
            *error = file.errorString();
        }
        qCWarning(assetLog) << "Could not read asset" << source << file.errorString();
        return std::nullopt;
    }
    return data;
}

}
VOLCANO_END
