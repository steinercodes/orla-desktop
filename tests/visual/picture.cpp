#include "picture.h"

#include <QFile>

#include <algorithm>
#include <cmath>

using namespace Qt::StringLiterals;

namespace
{
int distance(QRgb first, QRgb second)
{
    return std::max({std::abs(qRed(first) - qRed(second)), std::abs(qGreen(first) - qGreen(second)),
                     std::abs(qBlue(first) - qBlue(second))});
}
} // namespace

namespace Picture
{
QJsonDocument readJson(const QString &name)
{
    QFile file(QStringLiteral(ORLA_VISUAL_DIR "/") + name);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()) : QJsonDocument();
}

QImage readReference(const QString &name)
{
    return QImage(QStringLiteral(ORLA_VISUAL_DIR "/reference/") + name).convertToFormat(QImage::Format_RGB32);
}

double difference(const QImage &first, const QImage &second)
{
    double sum = 0;
    for (int y = 0; y < first.height(); ++y) {
        for (int x = 0; x < first.width(); ++x) {
            const QRgb a = first.pixel(x, y);
            const QRgb b = second.pixel(x, y);
            sum += std::abs(qRed(a) - qRed(b)) + std::abs(qGreen(a) - qGreen(b)) + std::abs(qBlue(a) - qBlue(b));
        }
    }
    return sum / 3 / first.width() / first.height();
}

int strongestInk(const QImage &cell)
{
    int strongest = 0;
    for (int y = 0; y < cell.height(); ++y) {
        for (int x = 0; x < cell.width(); ++x) {
            strongest = std::max(strongest, distance(cell.pixel(x, y), cell.pixel(0, 0)));
        }
    }
    return strongest;
}

QRect drawnArea(const QImage &cell)
{
    QRect area;
    for (int y = 0; y < cell.height(); ++y) {
        for (int x = 0; x < cell.width(); ++x) {
            if (distance(cell.pixel(x, y), cell.pixel(0, 0)) > 6) {
                area = area.united(QRect(x, y, 1, 1));
            }
        }
    }
    return area;
}
} // namespace Picture
