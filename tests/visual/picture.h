#pragma once

#include <QImage>
#include <QJsonDocument>
#include <QRect>
#include <QString>

// What the visual tests share: the reference files and the comparison of two pictures.
namespace Picture
{
QJsonDocument readJson(const QString &name);
QImage readReference(const QString &name);

// Mean distance per channel, from 0 to 255, between pictures of the same size.
double difference(const QImage &first, const QImage &second);

// The largest distance of one pixel from the plain background, given by the top left pixel.
int strongestInk(const QImage &cell);

// Where the drawing differs from the plain background.
QRect drawnArea(const QImage &cell);
} // namespace Picture
