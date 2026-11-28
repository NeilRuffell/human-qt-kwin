// SPDX-License-Identifier: GPL-3.0-only
#pragma once

#include <KSharedConfig>
#include <KConfigGroup>
#include <QtGlobal>

namespace Human
{

struct Settings
{
    int buttonSize = 100;
    int buttonSpacing = 2;
    int titlebarHeight = 24;
    int borderWidth = 5;

    bool operator==(const Settings &) const = default;

    static Settings load()
    {
        auto config = KSharedConfig::openConfig(
            QStringLiteral("humanqtkwinrc"));

        config->reparseConfiguration();

        KConfigGroup group(config, QStringLiteral("Decoration"));

        return {
            qBound(75, group.readEntry("ButtonSize", 100), 150),
            qBound(0, group.readEntry("ButtonSpacing", 2), 12),
            qBound(18, group.readEntry("TitlebarHeight", 24), 48),
            qBound(1, group.readEntry("BorderWidth", 5), 12)
        };
    }

    void save() const
    {
        auto config = KSharedConfig::openConfig(
            QStringLiteral("humanqtkwinrc"));

        KConfigGroup group(config, QStringLiteral("Decoration"));

        group.writeEntry("ButtonSize", buttonSize);
        group.writeEntry("ButtonSpacing", buttonSpacing);
        group.writeEntry("TitlebarHeight", titlebarHeight);
        group.writeEntry("BorderWidth", borderWidth);

        config->sync();
    }
};

}
