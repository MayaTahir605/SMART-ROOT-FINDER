#pragma once
#include <QMainWindow>
#include <memory>
#include "../core/Graph.h"
#include "../core/RouteFinder.h"

using namespace std;

class MapWidget;
class QComboBox;
class QLabel;
class QListWidget;
class QPushButton;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    MainWindow();

private slots:
    void recalculate();
    void onRoadClicked(int roadId);
    void onModeChanged(int mode);
    void onAlternateSelected(int row);
    void reopenAll();

private:
    Graph graph_;
    unique_ptr<RouteFinder> finder_;
    RouteReport report_;
    Mode mode_ = Mode::Distance;

    MapWidget* map_;
    QComboBox *from_, *to_;
    QPushButton* modeButtons_[3];
    QLabel *summary_, *notice_, *status_;
    QListWidget* alternates_;

    void fillCities();
    void showMessage(const QString& text, bool error);
    static QString routeLine(const RouteFinder& rf, const Route& r);
};
