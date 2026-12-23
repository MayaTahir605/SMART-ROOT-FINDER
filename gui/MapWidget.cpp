#include "MapWidget.h"
#include <QPainter>
#include <QMouseEvent>
#include <QtMath>
#include <algorithm>

using namespace std;

MapWidget::MapWidget(const Graph* g, QWidget* parent) : QWidget(parent), g_(g) {
    setMouseTracking(true);
    setMinimumSize(520, 420);
    setAutoFillBackground(true);
    QPalette p = palette();
    p.setColor(QPalette::Window, QColor("#ffffff"));
    setPalette(p);
}

void MapWidget::setState(int src, int dst, const vector<Route>& routes, int selected,
                         const vector<int>& xRoads) {
    src_ = src; dst_ = dst; routes_ = routes; selected_ = selected; xRoads_ = xRoads;
    update();
}

QPointF MapWidget::toScreen(int city) const {
    const int mx = 70, mt = 40, mb = 60;
    const Location& l = g_->location(city);
    return QPointF(mx + l.x * (width() - 2 * mx), mt + l.y * (height() - mt - mb));
}

bool MapWidget::onRoute(const Route& r, int roadId) const {
    return std::find(r.roads.begin(), r.roads.end(), roadId) != r.roads.end();
}

static double distToSegment(const QPointF& p, const QPointF& a, const QPointF& b) {
    QPointF ab = b - a, ap = p - a;
    double len2 = ab.x() * ab.x() + ab.y() * ab.y();
    double t = len2 > 0 ? (ap.x() * ab.x() + ap.y() * ab.y()) / len2 : 0;
    t = qBound(0.0, t, 1.0);
    QPointF c = a + ab * t;
    QPointF d = p - c;
    return qSqrt(d.x() * d.x() + d.y() * d.y());
}

int MapWidget::roadAt(const QPointF& p) const {
    int best = -1; double bestD = 8.0;
    for (int id = 0; id < g_->roadCount(); ++id) {
        const Road& r = g_->road(id);
        if (r.removed) continue;
        double d = distToSegment(p, toScreen(r.a), toScreen(r.b));
        if (d < bestD) { bestD = d; best = id; }
    }
    return best;
}

void MapWidget::mousePressEvent(QMouseEvent* e) {
    if (e->button() != Qt::LeftButton) return;
    int id = roadAt(e->pos());
    if (id >= 0) emit roadClicked(id);
}

void MapWidget::mouseMoveEvent(QMouseEvent* e) {
    int id = roadAt(e->pos());
    if (id != hover_) {
        hover_ = id;
        setCursor(id >= 0 ? Qt::PointingHandCursor : Qt::ArrowCursor);
        update();
    }
}

void MapWidget::paintEvent(QPaintEvent*) {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    QFont base = font();
    base.setPointSize(9);
    p.setFont(base);

    const Route* sel = (selected_ >= 0 && selected_ < int(routes_.size())) ? &routes_[selected_] : nullptr;

    struct Label { QPointF pos; QString text; QColor color; };
    vector<Label> labels;

    // 1) plain roads, 2) alternates, 3) selected route (so the best route is on top)
    for (int pass = 0; pass < 3; ++pass) {
        for (int id = 0; id < g_->roadCount(); ++id) {
            const Road& r = g_->road(id);
            if (r.removed) continue;
            bool isSel = sel && onRoute(*sel, id);
            bool isAlt = false;
            for (size_t i = 0; i < routes_.size() && !isAlt; ++i)
                if (int(i) != selected_ && onRoute(routes_[i], id)) isAlt = true;
            int layer = r.blocked ? 0 : (isSel ? 2 : (isAlt ? 1 : 0));
            if (layer != pass) continue;

            QPointF a = toScreen(r.a), b = toScreen(r.b);
            QPen pen;
            QColor lab("#6b7280");
            if (r.blocked) {
                pen = QPen(QColor("#dc2626"), 2.2, Qt::DashLine);
                lab = QColor("#dc2626");
            } else if (isSel) {
                pen = QPen(QColor(critical_ ? "#dc2626" : "#2563eb"), 5, Qt::SolidLine, Qt::RoundCap);
                lab = QColor(critical_ ? "#b91c1c" : "#1d4ed8");
            } else if (isAlt) {
                pen = QPen(QColor("#16a34a"), 3, Qt::DashLine, Qt::RoundCap);
                lab = QColor("#15803d");
            } else {
                pen = QPen(QColor(id == hover_ ? "#6b7280" : "#b0b0b0"), id == hover_ ? 3 : 1.6);
            }
            p.setPen(pen);
            p.drawLine(a, b);
            if (pass == 0) labels.push_back({(a * 0.5 + b * 0.5), QString::number(r.distance) + " km", lab});
            else           labels.push_back({(a * 0.5 + b * 0.5), QString::number(r.distance) + " km", lab});
        }
    }

    // road labels with a white halo so overlapping lines stay readable
    for (const Label& l : labels) {
        QFontMetrics fm(p.font());
        QRectF rc(0, 0, fm.horizontalAdvance(l.text) + 6, fm.height());
        rc.moveCenter(l.pos);
        p.setPen(Qt::NoPen);
        p.setBrush(QColor(255, 255, 255, 215));
        p.drawRoundedRect(rc, 3, 3);
        p.setPen(l.color);
        p.drawText(rc, Qt::AlignCenter, l.text);
    }

    // red X on blocked roads that the unblocked best route would have used
    for (int id : xRoads_) {
        const Road& r = g_->road(id);
        QPointF m = (toScreen(r.a) + toScreen(r.b)) / 2.0;
        p.setPen(QPen(QColor("#dc2626"), 3.2, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(m + QPointF(-9, -9), m + QPointF(9, 9));
        p.drawLine(m + QPointF(-9, 9), m + QPointF(9, -9));
    }

    // cities
    QFont bold = base; bold.setBold(true); bold.setPointSize(10);
    for (int c = 0; c < g_->locationCount(); ++c) {
        QPointF pt = toScreen(c);
        bool end = (c == src_ || c == dst_);
        p.setPen(QPen(QColor("#111827"), 1.5));
        p.setBrush(end ? QColor("#2563eb") : QColor("#f3f4f6"));
        p.drawEllipse(pt, end ? 10 : 7, end ? 10 : 7);
        p.setFont(bold);
        p.setPen(QColor("#111827"));
        QRectF tr(pt.x() - 60, pt.y() + 12, 120, 20);
        p.drawText(tr, Qt::AlignHCenter | Qt::AlignTop, QString::fromStdString(g_->location(c).name));
    }

    // legend
    p.setFont(base);
    p.setPen(QColor("#6b7280"));
    p.drawText(QRectF(10, height() - 40, width() - 20, 18), Qt::AlignLeft | Qt::AlignVCenter,
               "Click a road to block / unblock it.   Blue = best route   Green dashed = alternate path");
    p.drawText(QRectF(10, height() - 22, width() - 20, 18), Qt::AlignLeft | Qt::AlignVCenter,
               "Red dashed = blocked road   X = blockage on the original best route");
}
