#include "scene.h"
#include <QFile>
#include <QJsonDocument>
#include <QSaveFile>

QJsonObject Scene::save() const {
    QJsonArray items;
    for (const auto &p : roots)
        items.append(p->save());
    return {{"version", 1},
            {"count", items.size()},
            {"objects", items},
            {"arrows", QJsonArray()}};
}

// Имена классов известны фабрике. Сцена заменяется только после полной проверки.
bool Scene::load(const QJsonObject &data) {
    if (data["version"].toInt() != 1 || !data["objects"].isArray() ||
        !data["arrows"].isArray() || !data["arrows"].toArray().isEmpty())
        return false;
    auto list = data["objects"].toArray();
    int count = data["count"].toInt(-1);
    if (count != list.size())
        return false;
    Storage fresh;
    QHash<int, int> ids;
    int counter = 1;
    Read read = [&](QJsonObject j) -> Ptr {
        int id = j["id"].toInt();
        auto name = j["name"].toString();
        if (id <= 0 || id >= 1000000000 || ids.contains(id) || name.trimmed().isEmpty() ||
            name.size() > 60)
            return {};
        Ptr p = factory.create(j["type"].toString());
        if (!p)
            return {};
        p->id = ids[id] = id;
        counter = qMax(counter, p->id + 1);
        p->name = name;
        if (!p->load(j, read))
            return {};
        return p;
    };
    for (int i = 0; i < count; ++i) {
        Ptr p = read(list[i].toObject());
        if (!p)
            return false;
        fresh.add(std::move(p));
    }
    clear();
    roots = std::move(fresh);
    next = counter;
    rebuild();
    return true;
}

bool Scene::writeFile(QString path) const {
    QSaveFile file(path);
    auto bytes = QJsonDocument(save()).toJson(QJsonDocument::Indented);
    return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() &&
           file.commit();
}

bool Scene::readFile(QString path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return false;
    return load(QJsonDocument::fromJson(file.readAll()).object());
}
