#pragma once

#include <KDecoration3/DecorationButton>

namespace orla::proof {

class OrlaDecoration;

class CaptionButton : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    CaptionButton(KDecoration3::DecorationButtonType type, OrlaDecoration *decoration);

    void paint(QPainter *painter, const QRectF &repaintArea) override;

private:
    const OrlaDecoration &m_owner;
};

} // namespace orla::proof
