#include <KDecoration3/Decoration>

#include <KPluginFactory>

#include <QVariantList>

namespace orla::proof {

// Loads correctly but never starts, like a decoration that finds an unusable environment.
class RefusingDecoration : public KDecoration3::Decoration
{
    Q_OBJECT

public:
    explicit RefusingDecoration(QObject *parent = nullptr, const QVariantList &args = {})
        : Decoration(parent, args)
    {
    }

    void paint(QPainter * /*painter*/, const QRectF & /*repaintArea*/) override {}

public Q_SLOTS:
    bool init() override { return false; }
};

} // namespace orla::proof

using orla::proof::RefusingDecoration;
K_PLUGIN_FACTORY_WITH_JSON(RefusingDecorationFactory, "orla_decoration.json", registerPlugin<RefusingDecoration>();)

#include "refusing_decoration.moc"
