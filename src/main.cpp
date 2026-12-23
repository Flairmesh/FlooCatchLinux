#include "MainWindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setOrganizationName("Flairmesh");
    app.setApplicationName("FlooCatch");
    app.setApplicationVersion(QStringLiteral(FLOOCATCH_VERSION));
    app.setDesktopFileName("flairmesh-floocatch");
    qRegisterMetaType<PinPromptContext>("PinPromptContext");

    MainWindow window;
    window.show();

    return app.exec();
}
