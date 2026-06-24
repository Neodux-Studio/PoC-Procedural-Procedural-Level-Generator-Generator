#include <QApplication>
#include "PocExplorer.hpp"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("Procedural Procedural Generator — PoC");

    PocExplorer explorer;
    explorer.setWindowTitle("Procedural Procedural Generator — PoC");
    explorer.resize(1300, 800);
    explorer.show();

    return app.exec();
}
