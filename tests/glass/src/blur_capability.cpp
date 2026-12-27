#include "blur_capability.h"

#include "qwayland-ext-background-effect-v1.h"

#include <QtWaylandClient/QWaylandClientExtension>

namespace orla::proof {

class BlurCapability::Manager : public QWaylandClientExtensionTemplate<Manager>,
                                public QtWayland::ext_background_effect_manager_v1
{
public:
    explicit Manager(BlurCapability &owner)
        : QWaylandClientExtensionTemplate(1)
        , m_owner(owner)
    {
        connect(this, &QWaylandClientExtension::activeChanged, this, [this] {
            if (!isActive()) {
                m_owner.setAvailable(false);
            }
        });
        initialize();
    }
    ~Manager() override
    {
        if (isActive()) {
            destroy();
        }
    }
    Q_DISABLE_COPY_MOVE(Manager)

protected:
    void ext_background_effect_manager_v1_capabilities(uint32_t flags) override
    {
        m_owner.setAvailable((flags & capability_blur) != 0);
    }

private:
    BlurCapability &m_owner;
};

BlurCapability::BlurCapability(QObject *parent)
    : QObject(parent)
    , m_manager(std::make_unique<Manager>(*this))
{
}

BlurCapability::~BlurCapability() = default;

bool BlurCapability::isAvailable() const
{
    return m_available;
}

void BlurCapability::setAvailable(bool available)
{
    if (m_available != available) {
        m_available = available;
        Q_EMIT availableChanged();
    }
}

} // namespace orla::proof
