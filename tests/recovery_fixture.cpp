#include "desktop/MainWindow.h"
#include "desktop/WriterPane.h"
#include <QApplication>
#include <QSettings>
#include <QTextEdit>
#include <QTimer>
#include <cstdlib>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    if (app.arguments().size() != 3 && app.arguments().size() != 4)
        return 2;
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, app.arguments()[1]);
    app.setOrganizationName("CinderlunaTests");
    app.setApplicationName("FolimereTests");
    QSettings().setValue("recovery/directory", app.arguments()[2]);
    folimere::MainWindow window;
    window.loadProject(folimere::Project::sample());
    window.show();
    if (app.arguments().size() == 4 && !window.saveTo(app.arguments()[3]))
        std::_Exit(3);
    window.findChild<folimere::WriterPane *>("leftWriter")
        ->currentEditor()
        ->setPlainText("Interrupted unsaved manuscript checkpoint.");
    // Deliberately bypass close handlers/destructors in this synthetic fixture.
    QTimer::singleShot(app.arguments().size() == 4 ? 2200 : 1700, [] { std::_Exit(0); });
    return app.exec();
}
