#include "editor.h"
#include <QtTest>
#include <stdexcept>

static int checks = 0;
#define CHECK(test)                                                                          \
    do {                                                                                     \
        ++checks;                                                                            \
        if (!(test)) {                                                                       \
            qCritical() << "Line" << __LINE__ << #test;                                      \
            return 2;                                                                        \
        }                                                                                    \
    } while (false)

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QPluginLoader module(app.applicationDirPath() + "/EditorTools");
    auto *factory = qobject_cast<Factory *>(module.instance());
    if (!factory)
        qCritical() << module.errorString();
    CHECK(factory);
    Scene s(*factory);
    Editor window(s);
    window.show();
    auto *c = window.canvas;
    QTemporaryDir temp;
    QString folder = qEnvironmentVariable("LAB06_CAPTURE", temp.path());
    auto capture = [&](QString name) {
        QApplication::processEvents();
        window.grab().save(folder + "/" + name + ".png");
    };
    auto center = [&](int id) { return s.get(id)->rect().center(); };
    auto click = [&](QPointF p, Qt::KeyboardModifiers m = Qt::NoModifier) {
        QTest::mouseClick(c, Qt::LeftButton, m, c->point(p));
        QApplication::processEvents();
    };
    auto key = [&](Qt::Key k, Qt::KeyboardModifiers m = Qt::NoModifier) {
        QTest::keyClick(c, k, m);
        QApplication::processEvents();
    };
    auto drag = [&](QPointF from, QPointF to) {
        QTest::mousePress(c, Qt::LeftButton, {}, c->point(from));
        QTest::mouseMove(c, c->point(to));
        QTest::mouseRelease(c, Qt::LeftButton, {}, c->point(to));
        QApplication::processEvents();
    };
    auto ok = [&] {
        for (auto &p : s.roots)
            if (!field.adjusted(-.0001, -.0001, .0001, .0001).contains(p->rect()))
                return false;
        return true;
    };
    QApplication::processEvents();
    window.activateWindow();
    c->setFocus();
    QTest::qWait(100);
    // Ввод через реальные сочетания клавиш и события мыши.
    key(Qt::Key_1);
    click({160, 210});
    key(Qt::Key_2);
    click({340, 215});
    CHECK(s.roots.getCount() == 2);
    click(center(1), Qt::ShiftModifier);
    CHECK(s.selected.size() == 2);
    key(Qt::Key_G, Qt::ControlModifier);
    CHECK(s.root(1) == 3 && s.root(2) == 3);
    auto diff = center(2) - center(1);
    auto old = center(1);
    drag(old, {380, 320});
    CHECK(center(1).x() > old.x() + 200);
    CHECK(QLineF(diff, center(2) - center(1)).length() < 1e-5);
    s.history.undo();
    CHECK(center(1) == old);
    s.history.redo();
    CHECK(center(1) != old);
    key(Qt::Key_G, Qt::ControlModifier | Qt::ShiftModifier);
    CHECK(s.roots.getCount() == 2);
    window.example();
    CHECK(s.get(7)->children()->getCount() == 2 && s.root(1) == 7);
    capture("nested");
    QString file = folder + "/groups.json";
    CHECK(s.writeFile(file));
    auto original = s.save();
    s.clear();
    CHECK(s.readFile(file) && s.save() == original);
    s.select({7});
    for (QPointF d :
         {QPointF(-2000, 0), QPointF(2000, 0), QPointF(0, 2000), QPointF(0, -2000)}) {
        auto gap = center(5) - center(1);
        s.move(d);
        CHECK(ok() && QLineF(gap, center(5) - center(1)).length() < 1e-5);
        auto bounds = s.get(7)->rect();
        s.resize(2);
        CHECK(s.get(7)->rect() == bounds);
    }
    s.select({7, 8});
    auto before = s.get(8)->rect();
    s.edit("Независимый рост", [&] { s.resize(1.3); });
    CHECK(s.get(8)->rect().width() > before.width());
    capture("border");
    s.move({0, -15});
    CHECK(center(8).y() == before.center().y() - 15);
    s.edit("Загрузить", [&] { s.load(original); });
    s.select({7});
    s.edit("Масштаб и цвет", [&] {
        s.resize(.74);
        s.paintColor(QColor("#5baddd"));
    });
    CHECK(s.get(1)->color() == s.get(5)->color());
    CHECK(qAbs(center(5).x() - center(1).x() - (735 - 170) * .74) < .01);
    capture("color");
    key(Qt::Key_G, Qt::ControlModifier | Qt::ShiftModifier);
    CHECK(s.root(1) == 3 && s.root(4) == 6 && s.roots.getCount() == 4);
    capture("split");
    key(Qt::Key_Backspace);
    CHECK(!s.get(1) && s.get(8));
    s.history.undo();
    s.history.undo();
    CHECK(s.root(2) == 7);
    capture("undo");
    // Повреждённые файлы не должны менять текущий проект.
    auto safe = s.save();
    for (QString field : {"count", "version", "objects", "arrows"}) {
        auto broken = safe;
        broken[field] = "ошибка";
        CHECK(!s.load(broken) && s.save() == safe);
    }
    auto broken = safe;
    auto a = broken["objects"].toArray();
    a[0] = QJsonObject{{"type", "Другой"}, {"name", "A"}, {"id", 232}};
    broken["objects"] = a;
    CHECK(!s.load(broken) && s.save() == safe);
    s.history.redo();
    CHECK(s.roots.getCount() == 4);
    s.history.redo();
    CHECK(s.roots.getCount() == 2);
    window.resize(980, 650);
    s.clear();
    for (auto type : factory->types())
        s.add(type, {100 + 130. * s.roots.getCount(), 260});
    auto shapes = s.save();
    CHECK(s.load(shapes) && s.save() == shapes);
    qInfo() << checks << "checks passed";
}
