#include <QFile>
#include <QTemporaryDir>

#include <gtest/gtest.h>

#include <Volcano/Asset/Reader.h>

TEST(AssetReader, ReadsFilesAndReportsFailures) {
    QTemporaryDir directory;
    ASSERT_TRUE(directory.isValid());
    const QString path = directory.filePath(QStringLiteral("test.bin"));
    QFile file(path);
    ASSERT_TRUE(file.open(QIODevice::WriteOnly));
    ASSERT_EQ(file.write("asset", 5), 5);
    file.close();

    QString error = QStringLiteral("stale");
    const auto contents = Volcano::Asset::Reader::read(QUrl::fromLocalFile(path), &error);
    ASSERT_TRUE(contents.has_value());
    EXPECT_EQ(*contents, QByteArray("asset"));
    EXPECT_TRUE(error.isEmpty());

    EXPECT_FALSE(Volcano::Asset::Reader::read(QUrl::fromLocalFile(path + ".missing"), &error));
    EXPECT_FALSE(error.isEmpty());
    EXPECT_FALSE(Volcano::Asset::Reader::read(QUrl(QStringLiteral("https://example.invalid/test")), &error));
    EXPECT_FALSE(error.isEmpty());
}
