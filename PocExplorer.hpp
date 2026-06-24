#pragma once
#include <QWidget>
#include <QGraphicsScene>
#include <QGraphicsView>
#include <QLabel>
#include <QTreeWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QSlider>
#include <QSpinBox>
#include <QPushButton>
#include <QTimer>
#include <functional>

#include "PocData.hpp"
#include "PocGenerator.hpp"

class NetworkGraphView : public QGraphicsView {
public:
    std::function<void(int)> onNodeClicked;
    explicit NetworkGraphView(QGraphicsScene* scene, QWidget* parent = nullptr);
protected:
    void mousePressEvent(QMouseEvent* event) override;
};

class PocExplorer : public QWidget {
    Q_OBJECT
public:
    explicit PocExplorer(QWidget* parent = nullptr);

private:
    GenParams      m_params;
    PocNetwork     m_network;
    PocNode*       m_selectedNode = nullptr;
    unsigned int   m_lastSeed     = 0;

    // Network panel
    QGraphicsScene*   m_scene     = nullptr;
    NetworkGraphView* m_graphView = nullptr;

    // Side panel
    QLabel*      m_nodeInfoLabel = nullptr;
    QTreeWidget* m_fileTree      = nullptr;

    // Status bar
    QLabel* m_statusLabel = nullptr;

    // Parameter widgets
    QSpinBox* m_nodesSpin   = nullptr;
    QSlider*  m_diffSlider  = nullptr;
    QSlider*  m_rewardSlider= nullptr;
    QSlider*  m_envSlider   = nullptr;

    void regenerate();
    void buildGraph();
    void fitGraph();
protected:
    void showEvent(QShowEvent* e) override;
    void showSystem(int nodeId);
    void populateTree(QTreeWidgetItem* parent, const PocFileNode& node);
    void updateStatus();

    static QColor nodeColor(PocNodeType t);
    static QColor fileColor(PocFileType t, bool sensitive);
    static QString nodeTypeName(PocNodeType t);
    static QString filePrefix(PocFileType t, bool sensitive);
};
