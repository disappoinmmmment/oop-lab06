#include "objects.h"
#include <QPainterPath>
#include <cmath>

class Shape : public Object {
  protected:
    QRectF box;
    QColor ink;
    bool filled;
    virtual QPainterPath outline() const = 0;

  public:
    Shape(int w, int h, const char *color, bool fill = true)
        : box(0, 0, w, h), ink(color), filled(fill) {}
    QRectF rect() const override { return box; }
    QColor color() const override { return ink; }
    void tint(QColor c) override { ink = c; }
    void move(QPointF d) override { box.translate(d); }
    double minSide() const override { return qMin(box.width(), box.height()); }
    void scale(QPointF origin, double k) override {
        box = QRectF(origin + (box.topLeft() - origin) * k, box.size() * k);
    }
    void paint(QPainter &p) const override {
        p.setPen(QPen(ink.darker(filled ? 150 : 100), filled ? 2 : 5, Qt::SolidLine,
                      Qt::RoundCap, Qt::RoundJoin));
        p.setBrush(filled ? QBrush(ink) : Qt::NoBrush);
        p.drawPath(outline());
    }
    bool hit(QPointF pt) const override {
        QPainterPathStroker band;
        band.setWidth(filled ? 4 : 12);
        return (filled && outline().contains(pt)) ||
               band.createStroke(outline()).contains(pt);
    }
    QJsonObject save() const override {
        auto j = Object::save();
        j["rect"] = QJsonArray{box.x(), box.y(), box.width(), box.height()};
        j["color"] = ink.name();
        return j;
    }
    bool load(const QJsonObject &j, const Read &) override {
        auto a = j["rect"].toArray();
        if (a.size() != 4 || j.contains("children"))
            return false;
        for (auto v : a)
            if (!v.isDouble() || !std::isfinite(v.toDouble()))
                return false;
        bool equalSides = box.width() == box.height();
        box = {a[0].toDouble(), a[1].toDouble(), a[2].toDouble(), a[3].toDouble()};
        ink = QColor(j["color"].toString());
        return ink.isValid() && ink.alpha() == 255 && minSide() >= 11.99999 &&
               (!equalSides || qFuzzyCompare(box.width(), box.height())) &&
               field.adjusted(-1e-6, -1e-6, 1e-6, 1e-6).contains(box);
    }
};

class Ellipse : public Shape {
  public:
    Ellipse(int w = 132, int h = 82, const char *c = "#81b7fa") : Shape(w, h, c) {}
    QPainterPath outline() const override {
        QPainterPath path;
        path.addEllipse(box);
        return path;
    }
};
class Circle final : public Ellipse {
  public:
    Circle() : Ellipse(96, 96, "#53c7ad") {}
};
class Rectangle : public Shape {
  public:
    Rectangle(int w = 132, int h = 76, const char *c = "#f49b72") : Shape(w, h, c) {}
    QPainterPath outline() const override {
        QPainterPath path;
        path.addRect(box);
        return path;
    }
};
class Square final : public Rectangle {
  public:
    Square() : Rectangle(92, 92, "#ab97ed") {}
};
class Triangle final : public Shape {
  public:
    Triangle() : Shape(115, 100, "#f5c055") {}
    QPainterPath outline() const override {
        QPainterPath path;
        path.moveTo(box.center().x(), box.top());
        path.lineTo(box.bottomRight());
        path.lineTo(box.bottomLeft());
        path.closeSubpath();
        return path;
    }
};
class Segment final : public Shape {
  public:
    Segment() : Shape(128, 74, "#356399", false) {}
    QPainterPath outline() const override {
        QPainterPath path(box.bottomLeft());
        path.lineTo(box.topRight());
        return path;
    }
};

// Состояние после действия уже показано на холсте при занесении в стек.
class Edit final : public QUndoCommand {
    Action back, forward;
    bool first = true;

  public:
    Edit(QString title, Action undo, Action redo)
        : QUndoCommand(title), back(undo), forward(redo) {}
    void undo() override { back(); }
    void redo() override {
        if (!first)
            forward();
        first = false;
    }
};

class Tools final : public QObject, public Factory {
    Q_OBJECT
    Q_PLUGIN_METADATA(IID "ru.oop.Lab06.Factory/1.0")
    Q_INTERFACES(Factory)
  public:
    QStringList types() const override {
        return {"Круг", "Квадрат", "Эллипс", "Прямоугольник", "Треугольник", "Отрезок"};
    }
    Ptr create(QString type) const override {
        Ptr p;
        if (type == "Группа")
            p = makeGroup();
        else if (type == "Круг")
            p = std::make_unique<Circle>();
        else if (type == "Квадрат")
            p = std::make_unique<Square>();
        else if (type == "Эллипс")
            p = std::make_unique<Ellipse>();
        else if (type == "Прямоугольник")
            p = std::make_unique<Rectangle>();
        else if (type == "Треугольник")
            p = std::make_unique<Triangle>();
        else if (type == "Отрезок")
            p = std::make_unique<Segment>();
        if (p)
            p->type = type;
        return p;
    }
    QUndoCommand *command(QString name, Action undo, Action redo) const override {
        return new Edit(name, undo, redo);
    }
};
#include "tools.moc"
