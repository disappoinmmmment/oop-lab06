#pragma once
#include "mystorage.h"
#include <QJsonArray>
#include <QJsonObject>
#include <QPainter>
#include <QUndoCommand>
#include <QtPlugin>
#include <functional>
#include <memory>

class Object;
using Ptr = std::unique_ptr<Object>;
using Storage = MyStorage<Ptr>;
using Read = std::function<Ptr(QJsonObject)>;
using Action = std::function<void()>;
inline const QRectF field(6, 6, 888, 588);

class Object {
  public:
    int id = 0;
    QString type, name;
    virtual ~Object() = default;
    virtual Storage *children() { return nullptr; }
    virtual QRectF rect() const = 0;
    virtual void paint(QPainter &) const = 0;
    virtual bool hit(QPointF p) const = 0;
    virtual void move(QPointF delta) = 0;
    virtual void scale(QPointF origin, double factor) = 0;
    virtual double minSide() const = 0;
    virtual QColor color() const = 0;
    virtual void tint(QColor) = 0;
    virtual bool load(const QJsonObject &, const Read &) = 0;
    virtual QJsonObject save() const { return {{"id", id}, {"type", type}, {"name", name}}; }
};

// Единственный интерфейс для создания объектов и команд в модуле.
struct Factory {
    virtual ~Factory() = default;
    virtual QStringList types() const = 0;
    virtual Ptr create(QString type) const = 0;
    virtual QUndoCommand *command(QString, Action, Action) const = 0;
};
Q_DECLARE_INTERFACE(Factory, "ru.oop.Lab06.Factory/1.0")
Ptr makeGroup();
