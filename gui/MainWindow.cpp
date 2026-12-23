#include "MainWindow.h"
#include "MapWidget.h"
#include "../core/SampleData.h"
#include <QComboBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QButtonGroup>

using namespace std;

MainWindow::MainWindow() {
    setWindowTitle("Smart Route Finder - Pakistan");
    loadPakistanSample(graph_);
    finder_.reset(new RouteFinder(graph_));

    QWidget* central = new QWidget;
    setCentralWidget(central);
    QHBoxLayout* root = new QHBoxLayout(central);

    map_ = new MapWidget(&graph_);
    root->addWidget(map_, 1);

    QWidget* panel = new QWidget;
    panel->setFixedWidth(340);
    QVBoxLayout* side = new QVBoxLayout(panel);
    side->setContentsMargins(0, 0, 0, 0);
    root->addWidget(panel);

    // --- From / To ---
    from_ = new QComboBox; to_ = new QComboBox;
    fillCities();
    from_->setCurrentText("Chakwal");
    to_->setCurrentText("Lahore");
    side->addWidget(new QLabel("From"));  side->addWidget(from_);
    side->addWidget(new QLabel("To"));    side->addWidget(to_);

    // --- Mode buttons ---
    side->addWidget(new QLabel("Optimize by"));
    QHBoxLayout* mb = new QHBoxLayout;
    QButtonGroup* grp = new QButtonGroup(this);
    const char* names[3] = {"Shortest\npath", "Critical\npath", "Toll"};
    for (int i = 0; i < 3; ++i) {
        modeButtons_[i] = new QPushButton(names[i]);
        modeButtons_[i]->setCheckable(true);
        modeButtons_[i]->setMinimumHeight(44);
        modeButtons_[i]->setToolTip(i == 0 ? "Lowest total distance (km)"
                                  : i == 1 ? "Lowest total travel time - the time-critical path"
                                           : "Lowest total toll (PKR)");
        grp->addButton(modeButtons_[i], i);
        mb->addWidget(modeButtons_[i]);
    }
    modeButtons_[0]->setChecked(true);
    side->addLayout(mb);

    // --- Result ---
    summary_ = new QLabel; summary_->setWordWrap(true);
    summary_->setTextFormat(Qt::RichText);
    summary_->setFrameShape(QFrame::StyledPanel);
    summary_->setMargin(8);
    side->addWidget(summary_);

    notice_ = new QLabel; notice_->setWordWrap(true);
    notice_->setTextFormat(Qt::RichText);
    side->addWidget(notice_);

    // --- Alternates ---
    side->addWidget(new QLabel("Best route and alternate paths (click to show)"));
    alternates_ = new QListWidget;
    alternates_->setMaximumHeight(130);
    alternates_->setWordWrap(true);
    side->addWidget(alternates_);

    QPushButton* reopen = new QPushButton("Reopen all roads");
    side->addWidget(reopen);

    status_ = new QLabel; status_->setWordWrap(true);
    side->addWidget(status_);
    side->addStretch(1);

    connect(from_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::recalculate);
    connect(to_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &MainWindow::recalculate);
    connect(grp, &QButtonGroup::idClicked, this, &MainWindow::onModeChanged);
    connect(map_, &MapWidget::roadClicked, this, &MainWindow::onRoadClicked);
    connect(alternates_, &QListWidget::currentRowChanged, this, &MainWindow::onAlternateSelected);
    connect(reopen, &QPushButton::clicked, this, &MainWindow::reopenAll);

    resize(1280, 780);
    recalculate();
}

void MainWindow::fillCities() {
    QComboBox* boxes[2] = {from_, to_};
    for (QComboBox* b : boxes) {
        b->blockSignals(true);
        int keep = b->currentIndex();
        b->clear();
        for (int i = 0; i < graph_.locationCount(); ++i)
            b->addItem(QString::fromStdString(graph_.location(i).name));
        b->setCurrentIndex(keep >= 0 ? keep : 0);
        b->blockSignals(false);
    }
}

QString MainWindow::routeLine(const RouteFinder& rf, const Route& r) {
    return QString::fromStdString(rf.describe(r)).replace("->", QString::fromUtf8("\u2192"));
}

void MainWindow::showMessage(const QString& text, bool error) {
    status_->setStyleSheet(error ? "color:#b91c1c;" : "color:#15803d;");
    status_->setText(text);
}

void MainWindow::onModeChanged(int mode) {
    mode_ = static_cast<Mode>(mode);
    recalculate();
}

void MainWindow::onRoadClicked(int roadId) {
    bool nowBlocked = graph_.toggleRoad(roadId);
    recalculate();
    showMessage(QString("%1 %2.").arg(QString::fromStdString(graph_.roadName(roadId)),
                                      nowBlocked ? "blocked" : "reopened"), false);
}

void MainWindow::reopenAll() {
    graph_.reopenAll();
    recalculate();
    showMessage("All roads reopened.", false);
}

void MainWindow::recalculate() {
    int src = from_->currentIndex(), dst = to_->currentIndex();
    status_->clear();
    notice_->clear();
    alternates_->blockSignals(true);
    alternates_->clear();
    alternates_->blockSignals(false);

    if (src == dst) {
        report_ = RouteReport();
        summary_->setText("<span style='color:#b91c1c'>Please choose two different cities.</span>");
        map_->setState(src, dst, {}, 0, {});
        return;
    }

    map_->setCriticalMode(mode_ == Mode::Time);
    report_ = finder_->plan(src, dst, mode_, 3);

    if (!report_.reachable) {
        summary_->setText("<b style='color:#b91c1c'>No route available.</b><br>"
                          "Every connection between these cities is blocked.");
        if (!report_.blockedOnBaseline.empty())
            notice_->setText("<span style='color:#b91c1c'>&#10005; Blockage on the original route: "
                             + QString::fromStdString(graph_.roadName(report_.blockedOnBaseline[0])) + "</span>");
        map_->setState(src, dst, {}, 0, report_.blockedOnBaseline);
        return;
    }

    if (report_.rerouted) {
        QString names;
        for (int id : report_.blockedOnBaseline) {
            if (!names.isEmpty()) names += ", ";
            names += QString::fromStdString(graph_.roadName(id));
        }
        notice_->setText("<span style='color:#b91c1c'><b>&#10005; Blockage:</b> " + names +
                         "</span><br><span style='color:#374151'>Using the alternate (next best) path.</span>");
    }

    for (size_t i = 0; i < report_.routes.size(); ++i) {
        const Route& r = report_.routes[i];
        QString head = (i == 0) ? (report_.rerouted ? "Alternate path" : "Best") : QString("Alt %1").arg(i);
        alternates_->addItem(QString("%1: %2  [%3 km, %4, PKR %5]")
            .arg(head, routeLine(*finder_, r)).arg(r.distance)
            .arg(QString::fromStdString(RouteFinder::formatTime(r.time))).arg(r.toll));
    }
    alternates_->setCurrentRow(0);   // triggers onAlternateSelected(0)
}

void MainWindow::onAlternateSelected(int row) {
    if (row < 0 || row >= int(report_.routes.size())) return;
    const Route& r = report_.routes[row];
    QString title = (row == 0) ? (report_.rerouted ? "Alternate path" : QString::fromUtf8(modeName(mode_)))
                               : QString("Alternate path %1").arg(row);
    summary_->setText(QString("<b>%1</b><br><span style='color:#555'>%2</span><br><br>"
                              "<table width='100%'>"
                              "<tr><td>Distance</td><td align='right'><b>%3 km</b></td></tr>"
                              "<tr><td>Time</td><td align='right'><b>%4</b></td></tr>"
                              "<tr><td>Toll</td><td align='right'><b>PKR %5</b></td></tr></table>")
        .arg(routeLine(*finder_, r), title).arg(r.distance)
        .arg(QString::fromStdString(RouteFinder::formatTime(r.time))).arg(r.toll));
    map_->setState(from_->currentIndex(), to_->currentIndex(), report_.routes, row, report_.blockedOnBaseline);
}
