#ifndef ASSET_BROWSER_PANEL_H
#define ASSET_BROWSER_PANEL_H

#include <QEasingCurve>
#include <QList>
#include <QObject>
#include <QPair>
#include <QString>

class AssetBrowserScene;
class AssetLibrary;
class BrushState;
class QGraphicsView;
class QLabel;
class QPushButton;
class QSlider;
class QWidget;

// The drawer on the left to choose tiles and prefabs: each category button opens it with the
// tilesets of that category (drawn by AssetBrowserScene, with its own zoom) and what is chosen
// there becomes the brush. It drives widgets of main_window.ui meaning, it doesn't create them
class AssetBrowserPanel: public QObject {
    Q_OBJECT

public:
    // The widgets of main_window.ui it drives
    struct Widgets {
        QWidget* drawer;  // Slides in and out of the window
        // The part of the drawer that hides when closed (where assets are shown)
        QWidget* categoryFrame;
        QWidget* categoryButtonsWidget;  // The part with the category buttons, always visible
        QGraphicsView* tilesetView;
        QSlider* zoomSlider;
        QLabel* zoomLabel;
        QList<QPair<QPushButton*, QString>> categoryButtons;  // Button -> category name
    };

    AssetBrowserPanel(const AssetLibrary& assets, BrushState& brushState, const Widgets& widgets,
                      QObject* parent = nullptr);

    // Sizes the drawer and puts it open or closed below `top`. Called when the window resizes
    void placeDrawer(int top, int height);
    void clearSelection();  // Nothing selected in the browser (Escape in a tile layer)

private:
    void toggleCategory(const QString& category);  // The open category again closes the drawer
    void showCategory(const QString& category);
    void open();
    void close();
    void animateTo(int x, QEasingCurve::Type easing);
    int closedX() const;  // Only the category buttons stay inside the window
    void setTilesetZoom(int zoomPercent);
    void configureTilesetView();

    const AssetLibrary& m_assets;
    BrushState& m_brushState;
    Widgets m_widgets;
    AssetBrowserScene* m_scene;
    bool m_isOpen;
    QString m_currentCategory;
};

#endif  // ASSET_BROWSER_PANEL_H
