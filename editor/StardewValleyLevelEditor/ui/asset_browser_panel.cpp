#include "ui/asset_browser_panel.h"

#include <QFrame>
#include <QGraphicsView>
#include <QLabel>
#include <QPoint>
#include <QPointF>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QScrollBar>
#include <QSlider>
#include <QWidget>

#include "catalog/asset_library.h"
#include "scene/asset_browser_scene.h"
#include "tools/brush.h"
#include "tools/brush_state.h"

namespace {
constexpr int CATEGORY_FRAME_MIN_WIDTH = 360;
constexpr int SLIDE_DURATION_MS = 300;
}  // namespace

AssetBrowserPanel::AssetBrowserPanel(const AssetLibrary& assets, BrushState& brushState,
                                     const Widgets& widgets, QObject* parent):
        QObject(parent),
        m_assets(assets),
        m_brushState(brushState),
        m_widgets(widgets),
        m_scene(new AssetBrowserScene(this)),
        m_isOpen(false) {
    m_widgets.categoryFrame->setMinimumWidth(CATEGORY_FRAME_MIN_WIDTH);
    configureTilesetView();

    // What is chosen in the browser becomes the brush of every scene
    connect(m_scene, &AssetBrowserScene::tileSelected, this,
            [this](const TileRef& tile) { m_brushState.setBrush(Brush::ofTile(tile)); });
    connect(m_scene, &AssetBrowserScene::prefabSelected, this,
            [this](const QString& tilesetId, const PrefabDefinition& prefab) {
                m_brushState.setBrush(Brush::ofPrefab(tilesetId, prefab));
            });
    connect(m_scene, &AssetBrowserScene::selectionCleared, this,
            [this]() { m_brushState.setBrush(Brush::none()); });

    for (const QPair<QPushButton*, QString>& button: m_widgets.categoryButtons) {
        connect(button.first, &QPushButton::clicked, this,
                [this, category = button.second]() { toggleCategory(category); });
    }

    connect(m_widgets.zoomSlider, &QSlider::valueChanged, this, &AssetBrowserPanel::setTilesetZoom);
    setTilesetZoom(m_widgets.zoomSlider->value());
}

void AssetBrowserPanel::placeDrawer(int top, int height) {
    m_widgets.drawer->resize(
            m_widgets.categoryFrame->width() + m_widgets.categoryButtonsWidget->width(), height);
    m_widgets.drawer->move(m_isOpen ? 0 : closedX(), top);
}

void AssetBrowserPanel::clearSelection() { m_scene->clearSelection(); }

void AssetBrowserPanel::toggleCategory(const QString& category) {
    if (m_isOpen && m_currentCategory == category) {
        close();
        return;
    }

    m_currentCategory = category;
    showCategory(category);
    open();
}

void AssetBrowserPanel::showCategory(const QString& category) {
    QList<QList<TilesetViewData>> viewRows;
    for (const TilesetRow& categoryRow: m_assets.categories().value(category)) {
        QList<TilesetViewData> tilesets;
        for (const TilesetDefinition& definition: categoryRow) {
            tilesets.append({definition.id, definition.type, definition.name,
                             m_assets.spritesheet(definition.id), definition.prefabs});
        }
        if (!tilesets.isEmpty()) {
            viewRows.append(tilesets);
        }
    }
    m_scene->setTilesetRows(viewRows);
    m_widgets.tilesetView->horizontalScrollBar()->setValue(0);
    m_widgets.tilesetView->verticalScrollBar()->setValue(0);
}

void AssetBrowserPanel::open() {
    if (m_isOpen) {
        return;
    }
    animateTo(0, QEasingCurve::OutCubic);
    m_isOpen = true;
}

void AssetBrowserPanel::close() {
    if (!m_isOpen) {
        return;
    }
    animateTo(closedX(), QEasingCurve::InCubic);
    m_isOpen = false;
}

void AssetBrowserPanel::animateTo(int x, QEasingCurve::Type easing) {
    QPropertyAnimation* animation = new QPropertyAnimation(m_widgets.drawer, "pos");
    animation->setDuration(SLIDE_DURATION_MS);
    animation->setStartValue(m_widgets.drawer->pos());
    animation->setEndValue(QPoint(x, m_widgets.drawer->y()));
    animation->setEasingCurve(easing);
    animation->start(QAbstractAnimation::DeleteWhenStopped);
}

int AssetBrowserPanel::closedX() const { return -m_widgets.categoryFrame->width(); }

void AssetBrowserPanel::setTilesetZoom(int zoomPercent) {
    QGraphicsView* view = m_widgets.tilesetView;
    const QPointF sceneCenter = view->mapToScene(view->viewport()->rect().center());
    const double scale = zoomPercent / 100.0;
    view->resetTransform();
    view->scale(scale, scale);
    view->centerOn(sceneCenter);
    m_widgets.zoomLabel->setText(QString("%1%").arg(zoomPercent));
}

void AssetBrowserPanel::configureTilesetView() {
    QGraphicsView* view = m_widgets.tilesetView;
    view->setScene(m_scene);
    // The tilesets start at the top-left corner, also when zooming or resizing
    view->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    view->setTransformationAnchor(QGraphicsView::NoAnchor);
    view->setResizeAnchor(QGraphicsView::NoAnchor);
    view->setFrameShape(QFrame::NoFrame);
    // No dragging, so the tilesets are not moved by accident while choosing
    view->setDragMode(QGraphicsView::NoDrag);
    view->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    view->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
}
