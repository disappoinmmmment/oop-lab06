#pragma once
#include "objects.h"
#include <QUndoStack>
#include <QSet>

using Ids = QSet<int>;

struct Snapshot {
    QJsonObject data;
    Ids selected;
};

class Scene : public QObject {
    Q_OBJECT
    int next = 1;
    QHash<int, Object *> byId;
    QHash<int, int> owners;
    void index(Object &p, int root);
    void restore(const Snapshot &s);

  public:
    explicit Scene(Factory &f) : factory(f) { history.setUndoLimit(100); }
    Factory &factory;
    Storage roots;
    Ids selected;
    QUndoStack history;

    Object *get(int id) const { return byId.value(id); }
    int root(int id) const { return owners.value(id); }
    Ids targets() const;
    void rebuild();
    void select(Ids ids);
    void all();
    int add(QString type, QPointF center);
    void group();
    void ungroup();
    void erase();
    void clear();
    void move(QPointF d);
    void resize(double k);
    void paintColor(QColor c);

    QJsonObject save() const;
    bool load(const QJsonObject &data);
    bool writeFile(QString path) const;
    bool readFile(QString path);
    Snapshot snapshot() const { return {save(), selected}; }
    void commit(QString title, Snapshot before);
    void edit(QString title, Action change);
  signals:
    void changed();
    void selectionChanged();
};
