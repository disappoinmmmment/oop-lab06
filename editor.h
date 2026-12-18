#pragma once
#include "scene.h"
#include <QtWidgets>
#include <optional>
#include <cmath>

class Canvas : public QWidget {
    Scene &s;
    QPointF last;
    std::optional<Snapshot> drag;
    int cursorId = 0;
    QTransform view() const;
    void finishDrag();
    QVector<int> hits(QPointF p) const;
    void paintEvent(QPaintEvent *) override;
    void mousePressEvent(QMouseEvent *) override;
    void mouseMoveEvent(QMouseEvent *) override;
    void mouseReleaseEvent(QMouseEvent *) override;
    void wheelEvent(QWheelEvent *) override;
    void keyPressEvent(QKeyEvent *) override;
    bool focusNextPrevChild(bool next) override;

  public:
    explicit Canvas(Scene &scene);
    QLabel *hint = nullptr;
    QString tool;
    void mode(QString name);
    QPoint point(QPointF p) const { return view().map(p).toPoint(); }
    void place(QPointF p);
};

class Editor : public QMainWindow {
    QLabel *count;
    void sync();
    void actions();
    void open();
    void save();
    void tools(QString mode);

  public:
    Scene &s;
    Canvas *canvas;
    explicit Editor(Scene &scene);
    void example();
};
