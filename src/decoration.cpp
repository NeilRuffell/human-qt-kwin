// SPDX-License-Identifier: GPL-3.0-only

#include "humanstyle.h"
#include "settings.h"
#include "auxiliaryglyphs.h"
#include "boxshadowrenderer.h"
#include <KDecoration3/DecorationShadow>
#include <KDecoration3/ScaleHelpers>
#include <memory>

#include <KDecoration3/Decoration>
#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationButtonGroup>
#include <KPluginFactory>

#include <QPainter>
#include <QFontMetricsF>
#include <QTimer>

namespace Human
{
using namespace KDecoration3;

class Decoration;

class Button : public DecorationButton
{
    Q_OBJECT

public:
    Button(DecorationButtonType type,
           KDecoration3::Decoration *decoration,
           QObject *parent)
        : DecorationButton(type, decoration, parent)
    {
        setGeometry(QRectF(0, 0, 24, 24));
    }

    static Button *create(
        DecorationButtonType type,
        KDecoration3::Decoration *decoration,
        QObject *parent)
    {
        auto *b = new Button(type, decoration, parent);
        auto w = decoration->window();

        switch (type) {
        case DecorationButtonType::Close:
            b->setVisible(w->isCloseable());
            connect(w, &DecoratedWindow::closeableChanged,
                    b, &Button::setVisible);
            break;

        case DecorationButtonType::Maximize:
            b->setVisible(w->isMaximizeable());
            connect(w, &DecoratedWindow::maximizeableChanged,
                    b, &Button::setVisible);
            break;

        case DecorationButtonType::Minimize:
            b->setVisible(w->isMinimizeable());
            connect(w, &DecoratedWindow::minimizeableChanged,
                    b, &Button::setVisible);
            break;

        case DecorationButtonType::ContextHelp:
            b->setVisible(w->providesContextHelp());
            connect(w, &DecoratedWindow::providesContextHelpChanged,
                    b, &Button::setVisible);
            break;

        case DecorationButtonType::Shade:
            b->setVisible(w->isShadeable());
            connect(w, &DecoratedWindow::shadeableChanged,
                    b, &Button::setVisible);
            break;

        case DecorationButtonType::Menu:
            connect(w, &DecoratedWindow::iconChanged,
                    b, [b]() { b->update(); });
            break;

        default:
            break;
        }

        return b;
    }

    void paint(QPainter *p, const QRectF &) override
    {
        auto w = decoration()->window();

        const auto group = w->isActive()
            ? ColorGroup::Active : ColorGroup::Inactive;

        QColor base = w->color(group, ColorRole::TitleBar);
        QColor foreground = w->color(group, ColorRole::Foreground);

        base.setAlpha(255);

        const QRectF slot = geometry();
        const QPointF center = slot.center();
        const qreal factor = slot.width() / 24.0;

        if (type() == DecorationButtonType::Spacer)
            return;

        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->translate(center);
        p->scale(factor, factor);
        p->translate(-center);

        if (type() == DecorationButtonType::Menu) {
            w->icon().paint(p, QRectF(
                center.x() - 8,
                center.y() - 8,
                16, 16).toRect());
            p->restore();
            return;
        }

        const QRectF surround(
            center.x() - 12,
            center.y() - 9,
            24, 18);

        Human::button(
            p, surround, 2, base,
            w->isActive(), isHovered(),
            isPressed() || (isChecked() && (
                type() == DecorationButtonType::KeepAbove ||
                type() == DecorationButtonType::KeepBelow ||
                type() == DecorationButtonType::OnAllDesktops ||
                type() == DecorationButtonType::Shade ||
                type() == DecorationButtonType::ExcludeFromCapture)));

        const QRectF symbol(
            center.x() - 5,
            center.y() - 5,
            10, 10);

        if (!Human::glyph(
                p, symbol, type(), isChecked(),
                foreground, base, w->isActive())) {
            Human::auxiliaryGlyph(
                p,
                QRectF(center.x() - 8, center.y() - 8, 16, 16),
                type(), isChecked(), foreground);
        }

        p->restore();
    }
};

class Decoration : public KDecoration3::Decoration
{
    Q_OBJECT

public:
    explicit Decoration(
        QObject *parent = nullptr,
        const QVariantList &args = {})
        : KDecoration3::Decoration(parent, args)
    {
    }

    bool init() override
    {
        m_left = new DecorationButtonGroup(
            DecorationButtonGroup::Position::Left,
            this, &Button::create);

        m_right = new DecorationButtonGroup(
            DecorationButtonGroup::Position::Right,
            this, &Button::create);

        connect(m_left,
                &DecorationButtonGroup::geometryChanged,
                this, [this]() {
                    QTimer::singleShot(0, this,
                        &Decoration::positionButtons);
                });

        connect(m_right,
                &DecorationButtonGroup::geometryChanged,
                this, [this]() {
                    QTimer::singleShot(0, this,
                        &Decoration::positionButtons);
                });

        m_left->setSpacing(2);
        m_right->setSpacing(2);

        connect(window(), &DecoratedWindow::widthChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::heightChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::maximizedChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::adjacentScreenEdgesChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::activeChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::captionChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::paletteChanged,
                this, &Decoration::refresh);

        connect(settings().get(),
                &DecorationSettings::reconfigured,
                this, [this]() {
                    m_options = Human::Settings::load();
                    refresh();
                });

        connect(window(), &DecoratedWindow::scaleChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::nextScaleChanged,
                this, &Decoration::refresh);

        connect(window(), &DecoratedWindow::shadedChanged,
                this, &Decoration::refresh);

        refresh();
        return true;
    }

    void paint(QPainter *p, const QRectF &region) override
    {
        const bool active = window()->isActive();

        const auto group = active
            ? ColorGroup::Active : ColorGroup::Inactive;

        QColor base = window()->color(group, ColorRole::TitleBar);
        QColor frameColor = window()->color(group, ColorRole::Frame);
        QColor foreground = window()->color(group, ColorRole::Foreground);

        base.setAlpha(255);
        frameColor.setAlpha(255);

        const QRectF bounds = rect();
        const QRectF title(
            bounds.x(), bounds.y(),
            bounds.width(), borderTop());

        Corners corners = AllCorners;

        if (window()->isMaximizedHorizontally()
            || window()->adjacentScreenEdges().testFlag(Qt::LeftEdge))
            corners &= ~(Corners(CornerTopLeft) | CornerBottomLeft);

        if (window()->isMaximizedHorizontally()
            || window()->adjacentScreenEdges().testFlag(Qt::RightEdge))
            corners &= ~(Corners(CornerTopRight) | CornerBottomRight);

        if (borderBottom() == 0
            || settings()->borderSize() == BorderSize::None)
            corners &= ~(Corners(CornerBottomLeft) | CornerBottomRight);

        auto titleCorners = corners
            & (Corners(CornerTopLeft) | CornerTopRight);

        if (window()->adjacentScreenEdges().testFlag(Qt::TopEdge)
            || window()->isMaximized()) {
            titleCorners = {};
            corners &= ~(Corners(CornerTopLeft) | CornerTopRight);
        }

        const auto framePath =
            Human::steppedPath(bounds, corners, 5);

        const auto titlePath =
            Human::steppedPath(title, titleCorners, 5);

        p->save();

        p->setCompositionMode(QPainter::CompositionMode_Source);
        p->fillRect(region, Qt::transparent);
        p->setCompositionMode(QPainter::CompositionMode_SourceOver);

        p->setClipPath(framePath);
        p->fillPath(framePath, frameColor);

        Human::frame(
            p, bounds, framePath, frameColor,
            borderLeft(), borderRight(), borderBottom());

        Human::titlebar(
            p, title, titlePath, base, active,
            borderLeft() == 0, borderRight() == 0);

        QFont font = settings()->font();
        font.setWeight(QFont::Bold);
        p->setFont(font);

        const qreal left = m_left->buttons().isEmpty()
            ? 2 : m_left->geometry().right() + 2;
        const qreal right = m_right->buttons().isEmpty()
            ? bounds.width() - 2
            : m_right->geometry().left() - 2;

        QRectF caption(left, 0,
                      qMax(qreal(0), right - left),
                      borderTop());

        const QString text = p->fontMetrics().elidedText(
            window()->caption(),
            Qt::ElideMiddle,
            caption.width());

        constexpr int alignment =
            Qt::AlignCenter | Qt::TextSingleLine;

        if (active) {
            p->save();
            p->setClipRect(caption, Qt::IntersectClip);
            p->setPen(Human::shade(base, 0.75));
            p->drawText(caption.translated(1, 2), alignment, text);

            p->setPen(Human::shade(base, 0.70));
            p->drawText(caption.translated(2, 2), alignment, text);

            p->setPen(Human::shade(base, 0.40));
            p->drawText(caption.translated(1, 1), alignment, text);
            p->restore();
        }

        p->setPen(foreground);
        p->drawText(caption, alignment, text);

        m_left->paint(p, region);
        m_right->paint(p, region);

        p->restore();
    }

private:
    void refreshShadow()
    {
        if (window()->isMaximized()) {
            setShadow(nullptr);
            return;
        }

        static const auto activeShadow = makeShadow(255, false);
        static const auto inactiveShadow = makeShadow(128, false);
        static const auto activeBorderless = makeShadow(255, true);
        static const auto inactiveBorderless = makeShadow(128, true);

        const bool borderless =
            settings()->borderSize() == BorderSize::None
            && !window()->isShaded();

        setShadow(borderless
            ? (window()->isActive()
                ? activeBorderless : inactiveBorderless)
            : (window()->isActive()
                ? activeShadow : inactiveShadow));
    }

    static std::shared_ptr<DecorationShadow> makeShadow(int opacity, bool borderless)
    {
        const QSize boxSize =
            BoxShadowRenderer::calculateMinimumBoxSize(16)
            .expandedTo(
                BoxShadowRenderer::calculateMinimumBoxSize(8));

        BoxShadowRenderer renderer;
        renderer.setBoxSize(boxSize);
        renderer.setBorderRadius(5.5);

        renderer.addShadow(
            QPoint(0, 0), 16,
            QColor(0, 0, 0, opacity));

        renderer.addShadow(
            QPoint(0, -2), 8,
            QColor(0, 0, 0, qRound(opacity * 0.4)));

        QImage texture = renderer.render();

        const QRect outer = texture.rect();

        QRect box(QPoint(0, 0), boxSize);
        box.moveCenter(outer.center());

        const QMargins padding(
            box.left() - outer.left() - 3,
            box.top() - outer.top() - 7,
            outer.right() - box.right() - 3,
            outer.bottom() - box.bottom() + 1);

        QPainter painter(&texture);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setCompositionMode(
            QPainter::CompositionMode_DestinationOut);
        painter.setPen(Qt::NoPen);
        painter.setBrush(Qt::black);
        const QRectF inner(outer - padding);

        QPainterPath mask;
        mask.addRoundedRect(inner, 5.5, 5.5);

        if (borderless) {
            QPainterPath lower;
            lower.addRect(inner.adjusted(
                0, inner.height() / 2, 0, 0));
            mask = mask.united(lower);
        }

        painter.drawPath(mask);
        painter.end();

        auto shadow = std::make_shared<DecorationShadow>();
        shadow->setPadding(padding);
        shadow->setInnerShadowRect(
            QRect(outer.center(), QSize(1, 1)));
        shadow->setShadow(texture);

        return shadow;
    }

private Q_SLOTS:
    void positionButtons()
    {
        const qreal margin = KDecoration3::snapToPixelGrid(
            4, window()->scale());

        m_left->setPos(QPointF(margin, 0));
        m_right->setPos(QPointF(
            rect().width() - margin
            - m_right->geometry().width(), 0));

        update();
    }

    void refresh()
    {
        const auto edges = window()->adjacentScreenEdges();
        const bool horizontal = window()->isMaximizedHorizontally();
        const bool vertical = window()->isMaximizedVertically();

        const qreal scale = window()->nextScale();

        const auto snap = [scale](qreal value) {
            return KDecoration3::snapToPixelGrid(value, scale);
        };

        const bool bordered =
            settings()->borderSize() != BorderSize::None;

        const bool sides = bordered
            && settings()->borderSize() != BorderSize::NoSides;

        const qreal left =
            sides && !horizontal && !edges.testFlag(Qt::LeftEdge) ? snap(m_options.borderWidth) : 0;

        const qreal right =
            sides && !horizontal && !edges.testFlag(Qt::RightEdge) ? snap(m_options.borderWidth) : 0;

        const qreal bottom =
            bordered && !vertical && !window()->isShaded()
                && !edges.testFlag(Qt::BottomEdge) ? snap(m_options.borderWidth) : 0;

        const qreal top = snap(qMax(
            qMax(qreal(m_options.titlebarHeight),
                 24.0 * m_options.buttonSize / 100.0),
            qreal(QFontMetrics(settings()->font()).height())));

        setBorders(QMarginsF(left, top, right, bottom));

        const qreal extension = snap(6);

        setResizeOnlyBorders(QMarginsF(
            horizontal ? 0 : extension,
            vertical ? 0 : extension,
            horizontal ? 0 : extension,
            !bordered && !vertical ? extension : 0));

        const qreal buttonScale = window()->scale();
        const qreal slot = KDecoration3::snapToPixelGrid(
            24.0 * m_options.buttonSize / 100.0, buttonScale);

        for (auto *group : {m_left, m_right}) {
            group->setSpacing(
                KDecoration3::snapToPixelGrid(m_options.buttonSpacing, buttonScale));

            for (auto *button : group->buttons())
                button->setGeometry(QRectF(
                    button->geometry().topLeft(),
                    QSizeF(slot, top)));
        }

        const qreal width = rect().width();

        m_left->setPos(QPointF(snap(4), 0));

        m_right->setPos(QPointF(
            width - snap(4) - m_right->geometry().width(),
            0));

        setTitleBar(QRectF(0, 0, width, top));
        refreshShadow();
        update();
    }

private:
    Human::Settings m_options = Human::Settings::load();
    DecorationButtonGroup *m_left = nullptr;
    DecorationButtonGroup *m_right = nullptr;
};

}

K_PLUGIN_FACTORY_WITH_JSON(
    HumanQtKWinFactory,
    "metadata.json",
    registerPlugin<Human::Decoration>();
)

#include "decoration.moc"
