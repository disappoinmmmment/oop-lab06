#include "scene.h"
#include <algorithm>
#include <cmath>

void Scene::index(Object &p, int top) {
    byId[p.id] = &p;
    owners[p.id] = top;
    if (auto *parts = p.children())
        for (auto &child : *parts)
            index(*child, top);
}

void Scene::rebuild() {
    byId.clear();
    owners.clear();
    for (auto &p : roots)
        index(*p, p->id);
}

Ids Scene::targets() const {
    Ids result;
    for (int id : selected)
        if (root(id))
            result.insert(root(id));
    return result;
}

void Scene::select(Ids ids) {
    selected.clear();
    for (int id : ids)
        if (get(id))
            selected.insert(id);
    emit selectionChanged();
}

void Scene::all() {
    Ids ids;
    for (auto &p : roots)
        ids.insert(p->id);
    select(ids);
}

static QPointF limit(QRectF box, QPointF d) {
    const double x = field.left() - box.left(), y = field.top() - box.top();
    return {std::clamp(d.x(), x, qMax(x, field.right() - box.right())),
            std::clamp(d.y(), y, qMax(y, field.bottom() - box.bottom()))};
}

int Scene::add(QString type, QPointF center) {
    Ptr p = factory.create(type);
    if (!p || p->children())
        return 0;
    int id = p->id = next++;
    p->name = type;
    p->move(limit(p->rect(), center - p->rect().center()));
    roots.add(std::move(p));
    selected = {id};
    rebuild();
    return id;
}

void Scene::group() {
    Ids ids = targets();
    if (ids.size() < 2)
        return;
    Ptr group = factory.create("Группа");
    group->id = next++;
    group->name = group->type;
    // Группа занимает место первого участника, сохраняя порядок соседних слоёв.
    Storage rest;
    Storage *parts = group->children();
    int groupId = group->id;
    for (auto &p : roots) {
        if (ids.contains(p->id)) {
            if (group)
                rest.add(std::move(group));
            parts->add(std::move(p));
        } else {
            rest.add(std::move(p));
        }
    }
    selected = {groupId};
    roots = std::move(rest);
    rebuild();
}

void Scene::ungroup() {
    Ids ids = targets(), after;
    if (ids.empty())
        return;
    Storage result;
    for (auto &p : roots) {
        if (ids.contains(p->id) && p->children()) {
            for (auto &child : *p->children()) {
                after.insert(child->id);
                result.add(std::move(child));
            }
        } else {
            if (ids.contains(p->id))
                after.insert(p->id);
            result.add(std::move(p));
        }
    }
    roots = std::move(result);
    selected = after;
    rebuild();
}

void Scene::erase() {
    Ids ids = targets();
    for (int i = int(roots.getCount()) - 1; i >= 0; --i)
        if (ids.contains(roots.getObject(i)->id))
            roots.remove(i);
    selected.clear();
    rebuild();
}

void Scene::clear() {
    roots = Storage();
    selected.clear();
    next = 1;
    rebuild();
}

// Каждый корневой объект получает допустимый для него сдвиг.
void Scene::move(QPointF delta) {
    for (int id : targets()) {
        auto *p = get(id);
        p->move(limit(p->rect(), delta));
    }
}

void Scene::resize(double k) {
    if (!std::isfinite(k) || k <= 0)
        return;
    for (int id : targets()) {
        auto *p = get(id);
        auto box = p->rect();
        auto c = box.center();
        double maxX = 2 * qMin(c.x() - field.left(), field.right() - c.x()) / box.width();
        double maxY = 2 * qMin(c.y() - field.top(), field.bottom() - c.y()) / box.height();
        double factor =
            std::clamp(k, qMin(1., 12 / p->minSide()), qMax(1., qMin(maxX, maxY)));
        if (!qFuzzyCompare(factor, 1.))
            p->scale(c, factor);
    }
}

void Scene::paintColor(QColor c) {
    if (c.isValid())
        for (int id : targets())
            get(id)->tint(c);
}

void Scene::restore(const Snapshot &s) {
    if (!load(s.data))
        return;
    selected = s.selected;
    emit changed();
}

void Scene::commit(QString title, Snapshot before) {
    rebuild();
    auto after = snapshot();
    if (before.data != after.data)
        history.push(factory.command(
            title, [this, before] { restore(before); }, [this, after] { restore(after); }));
    emit changed();
}

void Scene::edit(QString title, Action change) {
    auto before = snapshot();
    change();
    commit(title, before);
}
