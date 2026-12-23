#pragma once
#include <QWidget>
#include <vector>
#include "../core/Graph.h"
#include "../core/RouteFinder.h"

using namespace std;

// Draws the schematic road network and handles clicks on roads (blockage toggle).
class MapWidget : public QWidget {
    Q_OBJECT
public:
    explicit MapWidget(const Graph* g, QWidget* parent = nullptr);

    // routes[selected] is drawn as the thick blue route; the others as thin green
    // dashed alternates. xRoads are blocked roads that sit on the unblocked best
    // route; they get a red X.
    void setState(int src, int dst, const vector<Route>& routes, int selected,
                  const vector<int>& xRoads);

    // When true (Critical path mode), the selected route is drawn in red instead of blue.
    void setCriticalMode(bool on) { critical_ = on; update(); }

signals:
    void roadClicked(int roadId);

protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent* e) override;
    void mouseMoveEvent(QMouseEvent* e) override;
    QSize sizeHint() const override { return QSize(760, 560); }

private:
    const Graph* g_;
    int src_ = -1, dst_ = -1, selected_ = 0, hover_ = -1;
    bool critical_ = false;
    vector<Route> routes_;
    vector<int> xRoads_;

    QPointF toScreen(int city) const;
    int roadAt(const QPointF& p) const;
    bool onRoute(const Route& r, int roadId) const;
};
