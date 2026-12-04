#include "MainWindow.hpp"

#include <qcustomplot.h>

#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDebug>
#include <QEventLoop>
#include <QGraphicsView>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTimer>

#include <iostream>
#include <stdexcept>

int main(int argc, char* argv[]) {
    QApplication application(argc, argv);
    MainWindow window;
    window.show();
    const bool hasMetrics = window.findChild<QLabel*>(QStringLiteral("feedSummary")) != nullptr;
    if (!window.isVisible() || !hasMetrics) {
        std::cerr << "GUI smoke test failed: window or metrics page was not created.\n";
        return 1;
    }
    auto* latencyPlot = window.findChild<QCustomPlot*>(QStringLiteral("latencyPlot"));
    auto* activityPlot = window.findChild<QCustomPlot*>(QStringLiteral("activityPlot"));
    if (!latencyPlot || !activityPlot) {
        std::cerr << "GUI smoke test failed: metric charts were not created.\n";
        return 1;
    }
    auto* orderHistory = window.findChild<QTableWidget*>(
        QStringLiteral("orderHistoryTable"));
    if (!orderHistory ||
        orderHistory->horizontalScrollBarPolicy() != Qt::ScrollBarAsNeeded ||
        orderHistory->horizontalHeader()->sectionResizeMode(0) != QHeaderView::Interactive ||
        orderHistory->columnCount() != 8 ||
        orderHistory->horizontalHeaderItem(3)->text() != QStringLiteral("Price")) {
        std::cerr << "GUI smoke test failed: order history is not horizontally scrollable.\n";
        return 1;
    }
    auto* matchPricePlot = window.findChild<QCustomPlot*>(
        QStringLiteral("matchPricePlot"));
    auto* topKInput = window.findChild<QSpinBox*>(QStringLiteral("topKInput"));
    auto* topBuy = window.findChild<QTableWidget*>(QStringLiteral("topBuyOrdersTable"));
    auto* topSell = window.findChild<QTableWidget*>(QStringLiteral("topSellOrdersTable"));
    auto* replayOrders = window.findChild<QTableWidget*>(
        QStringLiteral("replayedOrdersTable"));
    auto* replayTree = window.findChild<QGraphicsView*>(
        QStringLiteral("reconstructedTreeView"));
    auto* replayZoomIn = window.findChild<QPushButton*>(
        QStringLiteral("reconstructedTreeZoomIn"));
    auto* replayZoomOut = window.findChild<QPushButton*>(
        QStringLiteral("reconstructedTreeZoomOut"));
    auto* replayFit = window.findChild<QPushButton*>(
        QStringLiteral("reconstructedTreeFit"));
    bool hasRemovedControl = false;
    for (QCheckBox* checkBox : window.findChildren<QCheckBox*>()) {
        if (checkBox->text().contains(QStringLiteral("OpenGL"), Qt::CaseInsensitive) ||
            checkBox->text().contains(QStringLiteral("animation"), Qt::CaseInsensitive)) {
            hasRemovedControl = true;
        }
    }
    bool mentionsWorkletThree = false;
    for (QLabel* label : window.findChildren<QLabel*>()) {
        if (label->text().contains(QStringLiteral("Worklet 3"), Qt::CaseInsensitive)) {
            mentionsWorkletThree = true;
        }
    }
    if (!matchPricePlot || matchPricePlot->graphCount() != 2 ||
        matchPricePlot->graph(0)->name() != QStringLiteral("Limit buy") ||
        matchPricePlot->graph(1)->name() != QStringLiteral("Limit sell") ||
        !matchPricePlot->xAxis->grid()->subGridVisible() ||
        !matchPricePlot->yAxis->grid()->subGridVisible() ||
        !topKInput || !topBuy || !topSell || !replayOrders || !replayTree ||
        replayTree->dragMode() != QGraphicsView::ScrollHandDrag ||
        replayTree->transformationAnchor() != QGraphicsView::AnchorUnderMouse ||
        !replayZoomIn || !replayZoomOut || !replayFit ||
        hasRemovedControl || mentionsWorkletThree) {
        std::cerr << "GUI smoke test failed: revised order book, metrics, or replay UI is incomplete.\n";
        return 1;
    }
    const double replayScaleBeforeZoom = replayTree->transform().m11();
    replayZoomIn->click();
    if (replayTree->transform().m11() <= replayScaleBeforeZoom) {
        std::cerr << "GUI smoke test failed: reconstructed tree zoom-in did not change its scale.\n";
        return 1;
    }
    replayZoomOut->click();
    replayFit->click();
    for (QComboBox* combo : window.findChildren<QComboBox*>()) {
        for (int index = 0; index < combo->count(); ++index) {
            if (combo->itemText(index).contains(QStringLiteral("Engine only"),
                                                Qt::CaseInsensitive)) {
                std::cerr << "GUI smoke test failed: engine-only mode is still selectable.\n";
                return 1;
            }
        }
    }

    latencyPlot->mouseWheel(nullptr);
    activityPlot->mousePress(nullptr);
    latencyPlot->xAxis->setRange(2, 8);
    latencyPlot->yAxis->setRange(0.2, 0.8);
    activityPlot->xAxis->setRange(3, 9);
    activityPlot->yAxis->setRange(4, 10);
    QEventLoop waitForDashboardUpdate;
    QTimer::singleShot(1100, &waitForDashboardUpdate, &QEventLoop::quit);
    waitForDashboardUpdate.exec();

    if (latencyPlot->xAxis->range().lower != 2 ||
        latencyPlot->xAxis->range().upper != 8 ||
        latencyPlot->yAxis->range().lower != 0.2 ||
        latencyPlot->yAxis->range().upper != 0.8 ||
        activityPlot->xAxis->range().lower != 3 ||
        activityPlot->xAxis->range().upper != 9 ||
        activityPlot->yAxis->range().lower != 4 ||
        activityPlot->yAxis->range().upper != 10) {
        std::cerr << "GUI smoke test failed: chart zoom did not persist across dashboard updates.\n";
        return 1;
    }
    application.processEvents();
    window.close();
    return 0;
}
