#pragma once

#include <QFile>
#include <QImage>
#include <QImageWriter>
#include <QPainter>
#include <QtEndian>

// Pictures of a few colors, so that a test tells how one is seen: red on the left above, green on the right above, blue
// on the left below and yellow on the right below.
namespace Samples
{
inline QImage corners(QSize size)
{
    QImage image(size, QImage::Format_RGB32);
    QPainter painter(&image);
    const QRect half(0, 0, size.width() / 2, size.height() / 2);
    painter.fillRect(half, Qt::red);
    painter.fillRect(half.translated(size.width() / 2, 0), Qt::green);
    painter.fillRect(half.translated(0, size.height() / 2), Qt::blue);
    painter.fillRect(half.translated(size.width() / 2, size.height() / 2), Qt::yellow);
    return image;
}

inline void save(const QString &path, const QImage &image, const char *format)
{
    QImageWriter writer(path, format);
    writer.setQuality(95);
    if (!writer.write(image)) {
        qFatal("%s: %s", qPrintable(path), qPrintable(writer.errorString()));
    }
}

inline QByteArray read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

inline void write(const QString &path, const QByteArray &content)
{
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size()) {
        qFatal("%s was not written", qPrintable(path));
    }
}

// A photograph of a camera that was held on its side: Exif, orientation 6. It is seen turned to the right.
inline void saveOnItsSide(const QString &path, QSize size)
{
    save(path, corners(size), "jpg");
    QByteArray data = read(path);
    const QByteArray exif =
        QByteArrayLiteral("Exif\0\0MM\0*\0\0\0\x08\0\x01\x01\x12\0\x03\0\0\0\x01\0\x06\0\0\0\0\0\0");
    QByteArray part("\xff\xe1\0\0", 4);
    qToBigEndian(quint16(exif.size() + 2), part.data() + 2);
    data.insert(2, part + exif);
    write(path, data);
}

// The name of the color of a point, given as a part of the picture.
inline QString colorAt(const QImage &image, double x, double y)
{
    const QColor color = image.pixelColor(int(x * image.width()), int(y * image.height()));
    const auto high = [](int value) { return value > 150; };
    const auto low = [](int value) { return value < 100; };
    if (high(color.red()) && high(color.green()) && low(color.blue())) {
        return QStringLiteral("yellow");
    }
    return high(color.red()) && low(color.green())    ? QStringLiteral("red")
           : high(color.green()) && low(color.red())  ? QStringLiteral("green")
           : high(color.blue()) && low(color.green()) ? QStringLiteral("blue")
                                                      : color.name();
}

inline QStringList cornersOf(const QImage &image)
{
    return {colorAt(image, .2, .2), colorAt(image, .8, .2), colorAt(image, .2, .8), colorAt(image, .8, .8)};
}
} // namespace Samples
