#include "PocExplorer.hpp"
#include <QMouseEvent>
#include <QShowEvent>
#include <QGraphicsEllipseItem>
#include <QGraphicsLineItem>
#include <QGraphicsTextItem>
#include <QPen>
#include <QBrush>
#include <QFont>
#include <QPainter>
#include <QFrame>
#include <QTreeWidgetItem>
#include <QString>

// ── Dark-background widget ────────────────────────────────────────────────────

class DarkBg : public QWidget {
public:
    using QWidget::QWidget;
protected:
    void paintEvent(QPaintEvent*) override {
        QPainter p(this);
        QLinearGradient g(0, 0, 0, height());
        g.setColorAt(0.0, QColor(8, 18, 50));
        g.setColorAt(1.0, QColor(2, 5, 16));
        p.fillRect(rect(), g);
    }
};

// ── NetworkGraphView ──────────────────────────────────────────────────────────

NetworkGraphView::NetworkGraphView(QGraphicsScene* scene, QWidget* parent)
    : QGraphicsView(scene, parent) {}

void NetworkGraphView::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton && onNodeClicked) {
        for (QGraphicsItem* item : items(event->pos())) {
            QVariant d = item->data(0);
            if (d.isValid() && d.toInt() >= 0) {
                onNodeClicked(d.toInt());
                break;
            }
        }
    }
    QGraphicsView::mousePressEvent(event);
}

// ── Styles ────────────────────────────────────────────────────────────────────

static constexpr const char* PANEL_CSS =
    "background: rgba(5,8,20,210); border: 1px solid rgba(40,60,120,180); border-radius: 8px;";
static constexpr const char* TREE_CSS =
    "QTreeWidget { background: rgba(5,8,20,210); border: 1px solid rgba(40,60,120,150);"
    " border-radius: 6px; color: #ccccdd; font-family: monospace; font-size: 12px; }"
    "QTreeWidget::item:hover { background: rgba(30,50,100,120); }"
    "QTreeWidget::item:selected { background: rgba(0,60,140,200); }";
static constexpr const char* INFO_CSS =
    "color: #aaaacc; font-size: 13px; font-family: monospace;"
    " background: rgba(5,8,20,180); border-radius: 6px; padding: 8px;";
static constexpr const char* BTN_CSS =
    "QPushButton { color: white; background: rgba(0,80,0,220); border: 1px solid #00AA44;"
    " border-radius: 5px; font-size: 13px; font-weight: bold; padding: 4px 18px; }"
    "QPushButton:hover { background: rgba(0,120,0,255); }";
static constexpr const char* SLIDER_CSS =
    "QSlider::groove:horizontal { background: rgba(30,40,80,200); height: 4px; border-radius: 2px; }"
    "QSlider::handle:horizontal { background: #4466DD; width: 12px; height: 12px;"
    " margin: -4px 0; border-radius: 6px; }"
    "QSlider::sub-page:horizontal { background: #4466DD; border-radius: 2px; }";
static constexpr const char* SPIN_CSS =
    "QSpinBox { background: rgba(10,15,40,220); color: #aaaacc; border: 1px solid rgba(40,60,120,160);"
    " border-radius: 4px; padding: 2px 6px; font-size: 13px; }";
static constexpr const char* STATUS_CSS =
    "color: #556688; font-size: 11px; font-family: monospace; padding: 2px 8px;";

// ── Color helpers ─────────────────────────────────────────────────────────────

QColor PocExplorer::nodeColor(PocNodeType t) {
    switch (t) {
    case PocNodeType::ENTRY_POINT: return QColor(0,  180,  80);
    case PocNodeType::COMPUTER:    return QColor(30,  80, 180);
    case PocNodeType::SERVER:      return QColor(160, 80,   0);
    case PocNodeType::FIREWALL:    return QColor(180, 20,  20);
    case PocNodeType::PRINTER:     return QColor(50, 130, 160);
    }
    return QColor(80,80,80);
}

QColor PocExplorer::fileColor(PocFileType t, bool sensitive) {
    if (sensitive) return QColor(255,100,150);
    switch (t) {
    case PocFileType::FOLDER:     return QColor(190,190,200);
    case PocFileType::CORE:       return QColor(0,  210, 230);
    case PocFileType::ANTIVIRUS:  return QColor(220, 60,  60);
    case PocFileType::SUPERVISOR: return QColor(180, 60, 220);
    case PocFileType::ARCHIVE:    return QColor(220,180,  0);
    case PocFileType::LOG:        return QColor(120,200,100);
    default:                      return QColor(140,140,155);
    }
}

QString PocExplorer::nodeTypeName(PocNodeType t) {
    switch (t) {
    case PocNodeType::ENTRY_POINT: return "Entry Point";
    case PocNodeType::COMPUTER:    return "Computer";
    case PocNodeType::SERVER:      return "Server";
    case PocNodeType::FIREWALL:    return "Firewall";
    case PocNodeType::PRINTER:     return "Printer";
    }
    return "?";
}

QString PocExplorer::filePrefix(PocFileType t, bool sensitive) {
    if (sensitive) return "[SENS]";
    switch (t) {
    case PocFileType::CORE:       return "[CORE]";
    case PocFileType::ANTIVIRUS:  return "[AV]  ";
    case PocFileType::SUPERVISOR: return "[SV]  ";
    case PocFileType::ARCHIVE:    return "[ZIP] ";
    case PocFileType::LOG:        return "[LOG] ";
    case PocFileType::TEXT:       return "[TXT] ";
    case PocFileType::EMAIL:      return "[EML] ";
    case PocFileType::PICTURE:    return "[PNG] ";
    case PocFileType::MUSIC:      return "[MP3] ";
    case PocFileType::VIDEO:      return "[MP4] ";
    case PocFileType::FOLDER:     return "";
    default:                      return "[   ] ";
    }
}

// ── Constructor ───────────────────────────────────────────────────────────────

PocExplorer::PocExplorer(QWidget* parent) : QWidget(parent) {
    setMinimumSize(1200, 750);

    DarkBg* bg = new DarkBg(this);
    QVBoxLayout* rootLay = new QVBoxLayout(this);
    rootLay->setContentsMargins(0,0,0,0);
    rootLay->addWidget(bg);

    QVBoxLayout* mainLay = new QVBoxLayout(bg);
    mainLay->setContentsMargins(12, 10, 12, 8);
    mainLay->setSpacing(8);

    // ── Top bar ────────────────────────────────────────────────────────────────
    QHBoxLayout* topBar = new QHBoxLayout;
    topBar->setSpacing(12);

    QLabel* titleLbl = new QLabel("PROCEDURAL  PROCEDURAL  GENERATOR  —  PoC");
    titleLbl->setStyleSheet("color: white; font-size: 20px; font-weight: bold; letter-spacing: 3px;");
    topBar->addWidget(titleLbl);
    topBar->addStretch();

    // Param controls
    auto makeLabel = [](const QString& text) {
        QLabel* l = new QLabel(text);
        l->setStyleSheet("color: #8899bb; font-size: 11px; font-family: monospace;");
        return l;
    };

    m_nodesSpin = new QSpinBox;
    m_nodesSpin->setRange(3, 12);
    m_nodesSpin->setValue(6);
    m_nodesSpin->setStyleSheet(SPIN_CSS);
    m_nodesSpin->setFixedWidth(55);

    m_diffSlider   = new QSlider(Qt::Horizontal); m_diffSlider->setRange(0,100);  m_diffSlider->setValue(50);
    m_rewardSlider = new QSlider(Qt::Horizontal); m_rewardSlider->setRange(0,100); m_rewardSlider->setValue(50);
    m_envSlider    = new QSlider(Qt::Horizontal); m_envSlider->setRange(0,100);   m_envSlider->setValue(50);

    for (auto* sl : {m_diffSlider, m_rewardSlider, m_envSlider}) {
        sl->setFixedWidth(80);
        sl->setStyleSheet(SLIDER_CSS);
    }

    topBar->addWidget(makeLabel("Nodes"));
    topBar->addWidget(m_nodesSpin);
    topBar->addSpacing(8);
    topBar->addWidget(makeLabel("Diff"));
    topBar->addWidget(m_diffSlider);
    topBar->addWidget(makeLabel("Reward"));
    topBar->addWidget(m_rewardSlider);
    topBar->addWidget(makeLabel("Env"));
    topBar->addWidget(m_envSlider);
    topBar->addSpacing(12);

    QPushButton* genBtn = new QPushButton("GENERATE");
    genBtn->setStyleSheet(BTN_CSS);
    genBtn->setFixedHeight(36);
    genBtn->setCursor(Qt::PointingHandCursor);
    topBar->addWidget(genBtn);

    connect(genBtn, &QPushButton::clicked, this, &PocExplorer::regenerate);

    mainLay->addLayout(topBar);

    QFrame* sep = new QFrame;
    sep->setFrameShape(QFrame::HLine);
    sep->setStyleSheet("color: rgba(40,60,120,140);");
    mainLay->addWidget(sep);

    // ── Content: graph left, side panel right ─────────────────────────────────
    QHBoxLayout* contentLay = new QHBoxLayout;
    contentLay->setSpacing(10);

    // Network graph
    m_scene    = new QGraphicsScene(this);
    m_graphView = new NetworkGraphView(m_scene, this);
    m_graphView->setRenderHint(QPainter::Antialiasing);
    m_graphView->setDragMode(QGraphicsView::ScrollHandDrag);
    m_graphView->setStyleSheet(
        "QGraphicsView { background: rgba(4,8,24,255); border: 1px solid rgba(40,60,120,160);"
        " border-radius: 8px; }");
    m_graphView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    m_graphView->onNodeClicked = [this](int id) {
        m_selectedNode = nullptr;
        for (auto& n : m_network.nodes)
            if (n.id == id) { m_selectedNode = &n; break; }
        buildGraph();
        showSystem(id);
    };

    contentLay->addWidget(m_graphView, 3);

    // Right side panel
    QWidget* sidePanelWidget = new QWidget;
    sidePanelWidget->setFixedWidth(340);
    QVBoxLayout* sideLay = new QVBoxLayout(sidePanelWidget);
    sideLay->setContentsMargins(0,0,0,0);
    sideLay->setSpacing(8);

    // Node info box
    m_nodeInfoLabel = new QLabel("Click a node to inspect its system.");
    m_nodeInfoLabel->setStyleSheet(INFO_CSS);
    m_nodeInfoLabel->setWordWrap(true);
    m_nodeInfoLabel->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    m_nodeInfoLabel->setFixedHeight(110);
    sideLay->addWidget(m_nodeInfoLabel);

    // File tree
    QLabel* treeTitleLbl = new QLabel("FILE SYSTEM");
    treeTitleLbl->setStyleSheet("color: #556688; font-size: 11px; font-family: monospace; letter-spacing: 2px;");
    sideLay->addWidget(treeTitleLbl);

    m_fileTree = new QTreeWidget;
    m_fileTree->setHeaderHidden(true);
    m_fileTree->setStyleSheet(TREE_CSS);
    m_fileTree->setIndentation(16);
    sideLay->addWidget(m_fileTree, 1);

    contentLay->addWidget(sidePanelWidget, 0);
    mainLay->addLayout(contentLay, 1);

    // ── Status bar ─────────────────────────────────────────────────────────────
    m_statusLabel = new QLabel;
    m_statusLabel->setStyleSheet(STATUS_CSS);
    mainLay->addWidget(m_statusLabel);

    // Initial generation
    regenerate();
}

// ── Regenerate ────────────────────────────────────────────────────────────────

void PocExplorer::regenerate() {
    m_params.nodeCount         = m_nodesSpin->value();
    m_params.difficulty        = m_diffSlider->value()   / 100.f;
    m_params.reward            = m_rewardSlider->value() / 100.f;
    m_params.environment       = m_envSlider->value()    / 100.f;
    m_params.connectionDensity = 0.3f;
    m_params.seed              = 0; // random each time

    PocGenerator gen;
    m_network      = gen.generate(m_params);
    m_selectedNode = nullptr;
    m_fileTree->clear();
    m_nodeInfoLabel->setText("Click a node to inspect its system.");
    buildGraph();
    updateStatus();

    // Auto-select entry point so the tree is populated on load
    if (!m_network.nodes.empty()) {
        m_selectedNode = &m_network.nodes[0];
        buildGraph();
        showSystem(m_network.nodes[0].id);
    }
}

// ── Graph drawing ─────────────────────────────────────────────────────────────

void PocExplorer::buildGraph() {
    m_scene->clear();

    // Edges
    for (const auto& edge : m_network.edges) {
        PocNode* from = nullptr; PocNode* to = nullptr;
        for (auto& n : m_network.nodes) {
            if (n.id == edge.fromId) from = &n;
            if (n.id == edge.toId)   to   = &n;
        }
        if (!from || !to) continue;

        QColor col;
        switch (edge.connType) {
        case PocConnType::ETHERNET: col = QColor(140,100,  0); break;
        case PocConnType::WIFI:     col = QColor( 30,100,200); break;
        case PocConnType::FIBER:    col = QColor(180,180,200); break;
        }
        auto* line = m_scene->addLine(
            from->position.x(), from->position.y(),
            to->position.x(),   to->position.y(),
            QPen(col, 2.f));
        line->setData(0, -1);
        line->setZValue(0);
    }

    // Nodes
    for (const auto& node : m_network.nodes) {
        const bool selected = (m_selectedNode && m_selectedNode->id == node.id);
        QColor fill = nodeColor(node.type);

        QPen pen;
        if (selected)                           pen = QPen(QColor(0xFF,0xD7,0x00), 3.5f);
        else if (node.type == PocNodeType::ENTRY_POINT) pen = QPen(QColor(0x22,0xCC,0x44), 3.0f);
        else                                    pen = QPen(QColor(0x55,0x77,0xAA), 2.0f);

        auto* el = m_scene->addEllipse(
            node.position.x()-34, node.position.y()-34, 68, 68,
            pen, QBrush(fill));
        el->setData(0, node.id);
        el->setCursor(Qt::PointingHandCursor);
        el->setZValue(1);

        // Type label inside node
        auto* inner = m_scene->addText(
            QString::fromStdString(node.name.substr(0, 5)),
            QFont("Monospace", 7, QFont::Bold));
        inner->setDefaultTextColor(QColor(220,230,255));
        inner->setData(0, -1);
        inner->setPos(node.position.x() - inner->boundingRect().width()/2.0,
                      node.position.y() - inner->boundingRect().height()/2.0);
        inner->setZValue(2);

        // Name below node
        auto* lbl = m_scene->addText(
            QString::fromStdString(node.name),
            QFont("Monospace", 7));
        lbl->setDefaultTextColor(QColor(160,175,210));
        lbl->setData(0, -1);
        lbl->setPos(node.position.x() - lbl->boundingRect().width()/2.0,
                    node.position.y() + 36);
        lbl->setZValue(2);
    }

    QTimer::singleShot(0, this, [this]{ fitGraph(); });
}

void PocExplorer::fitGraph() {
    QRectF bounds = m_scene->itemsBoundingRect();
    if (!bounds.isEmpty())
        m_graphView->fitInView(bounds.adjusted(-60,-60,60,60), Qt::KeepAspectRatio);
}

void PocExplorer::showEvent(QShowEvent* e) {
    QWidget::showEvent(e);
    QTimer::singleShot(0, this, [this]{ fitGraph(); });
}

// ── File tree ─────────────────────────────────────────────────────────────────

void PocExplorer::populateTree(QTreeWidgetItem* parent, const PocFileNode& node) {
    // Folders first, then files
    std::vector<const PocFileNode*> folders, files;
    for (const auto& child : node.children) {
        if (child.type == PocFileType::FOLDER) folders.push_back(&child);
        else                                   files.push_back(&child);
    }

    auto addItem = [&](const PocFileNode& child) {
        QString displayName;
        if (child.type == PocFileType::FOLDER) {
            displayName = QString::fromStdString(child.name);
        } else {
            displayName = filePrefix(child.type, child.isSensitive)
                        + " "
                        + QString::fromStdString(child.name);
        }

        QTreeWidgetItem* item = new QTreeWidgetItem;
        item->setText(0, displayName);
        item->setForeground(0, QBrush(fileColor(child.type, child.isSensitive)));

        // Bold for special files
        if (child.type == PocFileType::CORE || child.type == PocFileType::ANTIVIRUS ||
            child.type == PocFileType::SUPERVISOR || child.isSensitive) {
            QFont f = item->font(0);
            f.setBold(true);
            item->setFont(0, f);
        }

        if (parent) parent->addChild(item);
        else        m_fileTree->addTopLevelItem(item);

        if (child.type == PocFileType::FOLDER)
            populateTree(item, child);
    };

    for (const auto* f : folders) addItem(*f);
    for (const auto* f : files)   addItem(*f);
}

void PocExplorer::showSystem(int nodeId) {
    m_fileTree->clear();

    auto it = m_network.systems.find(nodeId);
    if (it == m_network.systems.end()) return;

    const PocSystem& sys  = it->second;
    PocNode* node = nullptr;
    for (auto& n : m_network.nodes)
        if (n.id == nodeId) { node = &n; break; }
    if (!node) return;

    // Update info panel
    QString os     = (sys.os == PocOS::WINDOWS) ? "Windows" : "Linux";
    QString variant;
    if (sys.bossVariant) variant = " [Boss]";
    if (sys.faxVariant)  variant = " [Fax]";

    m_nodeInfoLabel->setText(
        QString("<b style='color:#ddddff;'>%1</b>"
                "<br><span style='color:#8899cc;'>%2%3  ·  %4</span>"
                "<br>"
                "<span style='color:#00d0e8;'>Cores: %5</span>  "
                "<span style='color:#e03040;'>AV: %6</span>  "
                "<span style='color:#cc44ee;'>SV: %7</span>"
                "<br>"
                "<span style='color:#ffcc00;'>Archives: %8</span>  "
                "<span style='color:#ff6496;'>Sensitive: %9</span>  "
                "<span style='color:#8888aa;'>Passive: %10</span>")
            .arg(QString::fromStdString(node->name))
            .arg(nodeTypeName(node->type))
            .arg(variant)
            .arg(os)
            .arg(sys.coreCount)
            .arg(sys.avCount)
            .arg(sys.supervisorCount)
            .arg(sys.archiveCount)
            .arg(sys.sensitiveCount)
            .arg(sys.passiveCount)
    );

    // Populate tree starting from root folder
    populateTree(nullptr, sys.root);
    m_fileTree->expandToDepth(1);
}

// ── Status bar ────────────────────────────────────────────────────────────────

void PocExplorer::updateStatus() {
    m_statusLabel->setText(
        QString("Nodes: %1  |  Difficulty: %2  |  Reward: %3  |  Environment: %4  |  "
                "Connections: %5")
            .arg(m_params.nodeCount)
            .arg(m_params.difficulty,  0, 'f', 2)
            .arg(m_params.reward,      0, 'f', 2)
            .arg(m_params.environment, 0, 'f', 2)
            .arg((int)m_network.edges.size())
    );
}
