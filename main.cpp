#include "editor.h"

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setApplicationName("Lab06");
    QPluginLoader module(QCoreApplication::applicationDirPath() + "/EditorTools");
    auto *factory = qobject_cast<Factory *>(module.instance());
    if (!factory) {
        qCritical() << module.errorString();
        QMessageBox::critical(nullptr, "EditorTools", module.errorString());
        return 1;
    }
    Scene scene(*factory);
    Editor window(scene);
    window.show();
    return app.exec();
}
