#include "objects.h"

// Composite: все операции обращаются только к интерфейсу Object.
class Group final : public Object {
    Storage parts;

  public:
    Storage *children() override { return &parts; }
    QRectF rect() const override {
        QRectF box;
        for (auto &p : parts)
            box |= p->rect();
        return box;
    }
    void paint(QPainter &painter) const override {
        for (auto &p : parts)
            p->paint(painter);
    }
    bool hit(QPointF point) const override {
        for (auto &p : parts)
            if (p->hit(point))
                return true;
        return false;
    }
    void move(QPointF delta) override {
        for (auto &p : parts)
            p->move(delta);
    }
    void scale(QPointF origin, double factor) override {
        for (auto &p : parts)
            p->scale(origin, factor);
    }
    double minSide() const override {
        double side = field.width();
        for (auto &p : parts)
            side = qMin(side, p->minSide());
        return side;
    }
    QColor color() const override { return parts.getObject(0)->color(); }
    void tint(QColor c) override {
        for (auto &p : parts)
            p->tint(c);
    }
    QJsonObject save() const override {
        auto json = Object::save();
        QJsonArray list;
        for (auto &p : parts)
            list.append(p->save());
        json["children"] = list;
        json["count"] = list.size();
        return json;
    }
    bool load(const QJsonObject &json, const Read &read) override {
        auto list = json["children"].toArray();
        if (list.size() < 2 || list.size() != json["count"].toInt(-1))
            return false;
        for (auto v : list) {
            Ptr child = read(v.toObject());
            if (!child)
                return false;
            parts.add(std::move(child));
        }
        return true;
    }
};

Ptr makeGroup() {
    return std::make_unique<Group>();
}
