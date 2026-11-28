// SPDX-License-Identifier: GPL-3.0-only

#include "settings.h"

#include <KCModule>
#include <KPluginFactory>

#include <QFormLayout>
#include <QSpinBox>
#include <QDBusConnection>
#include <QDBusMessage>

class HumanConfig : public KCModule
{
    Q_OBJECT

public:
    HumanConfig(QObject *parent, const KPluginMetaData &data)
        : KCModule(parent, data)
    {
        auto *layout = new QFormLayout(widget());

        m_size = addSetting(layout, tr("Button size:"), 75, 150, QStringLiteral("%"));
        m_spacing = addSetting(layout, tr("Button spacing:"), 0, 12, QStringLiteral(" px"));
        m_height = addSetting(layout, tr("Minimum titlebar height:"), 18, 48, QStringLiteral(" px"));
        m_border = addSetting(layout, tr("Window border width:"), 1, 12, QStringLiteral(" px"));
    }

    void load() override
    {
        m_saved = Human::Settings::load();
        applyValues(m_saved);
        updateState();
    }

    void save() override
    {
        m_saved = values();
        m_saved.save();
        updateState();

        auto message = QDBusMessage::createSignal(
            QStringLiteral("/KWin"),
            QStringLiteral("org.kde.KWin"),
            QStringLiteral("reloadConfig"));

        QDBusConnection::sessionBus().send(message);
    }

    void defaults() override
    {
        applyValues(Human::Settings{});
        updateState();
    }

private:
    QSpinBox *addSetting(
        QFormLayout *layout,
        const QString &label,
        int minimum,
        int maximum,
        const QString &suffix)
    {
        auto *spin = new QSpinBox(widget());
        spin->setRange(minimum, maximum);
        spin->setSuffix(suffix);
        layout->addRow(label, spin);

        connect(spin, &QSpinBox::valueChanged,
                this, [this]() { updateState(); });

        return spin;
    }

    Human::Settings values() const
    {
        return {
            m_size->value(),
            m_spacing->value(),
            m_height->value(),
            m_border->value()
        };
    }

    void applyValues(const Human::Settings &s)
    {
        m_size->setValue(s.buttonSize);
        m_spacing->setValue(s.buttonSpacing);
        m_height->setValue(s.titlebarHeight);
        m_border->setValue(s.borderWidth);
    }

    void updateState()
    {
        if (!m_size || !m_spacing || !m_height || !m_border)
            return;

        setNeedsSave(!(values() == m_saved));
        setRepresentsDefaults(values() == Human::Settings{});
    }

    Human::Settings m_saved;

    QSpinBox *m_size = nullptr;
    QSpinBox *m_spacing = nullptr;
    QSpinBox *m_height = nullptr;
    QSpinBox *m_border = nullptr;
};

K_PLUGIN_CLASS_WITH_JSON(HumanConfig, "config.json")

#include "config.moc"
