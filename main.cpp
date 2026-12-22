// SafeRoute - animated Qt interface. All DSA logic lives in the .h files.
#include <QtWidgets>
#include <functional>
#include <cmath>
#include "algorithms.h"

static QString Q(const string &s) { return QString::fromStdString(s); }

class MapView : public QWidget {
public:
    int from = -1, to = -1, level = 3, hover = -1;
    Route safe, plain;
    int order[MAXP], shown = 0;
    std::function<void(int)> picked;
    std::function<void(double, double)> clicked;
    QPointF cam{10, 11}, goal{10, 11}, last, press;     // camera centre in km
    double scale = 40, want = 40, progress = 0, reveal = 0, phase = 0, toastLife = 0;
    QString toastText, banner, seen;
    std::function<void(int, QPoint)> menu;

    MapView() {
        setMinimumSize(600, 500);
        setMouseTracking(true);
        QTimer *t = new QTimer(this);
        connect(t, &QTimer::timeout, this, [this] {      // drives every animation
            goal = QPointF(qBound(-8.0, goal.x(), 23.0), qBound(0.0, goal.y(), 25.0));
            bool busy = QLineF(cam, goal).length() > .002 || qAbs(want - scale) > .05 || progress < 1
                        || reveal < shown || toastLife > 0 || banner != seen;
            seen = banner;
            cam += (goal - cam) * 0.18;
            scale += (want - scale) * 0.18;
            progress = qMin(1.0, progress + 0.015);
            reveal = qMin(double(shown), reveal + 0.15);
            phase += 0.03;
            toastLife = qMax(0.0, toastLife - 0.016);
            if (busy) update();
        });
        t->start(16);
    }
    void toast(const QString &s) { toastText = s; toastLife = 3; }
    void fit() { goal = QPointF(9, 12); want = qMax(32.0, qMin((width() - 560) / 24.0, height() / 24.0)); }
    void flyTo(const Route &r) {                         // zoom to the route
        if (!r.len) return;
        QPolygonF poly;
        for (int i = 0; i < r.len; i++) poly << QPointF(g.p[r.path[i]].x, g.p[r.path[i]].y);
        QRectF b = poly.boundingRect().adjusted(-2, -2, 2, 2);
        goal = b.center();
        want = qBound(24.0, qMin((width() - 560) / b.width(), height() / b.height()), 500.0);
    }
    QPointF screen(double x, double y) const { return QPointF(width() / 2.0, height() / 2.0) + (QPointF(x, y) - cam) * scale; }
    QPointF pos(int i) const { return screen(g.p[i].x, g.p[i].y); }
    QPointF world(QPointF s) const { return cam + (s - QPointF(width() / 2.0, height() / 2.0)) / scale; }
    void zoomBy(double f) { want = qBound(18.0, want * f, 500.0); }
protected:
    int at(QPointF m) const {
        for (int i = 0; i < g.n; i++)
            if (g.p[i].alive && QLineF(m, pos(i)).length() < 16) return i;
        return -1;
    }
    QPointF drawRoute(QPainter &p, const Route &r, QColor c, double w) {   // grows along the path
        double left = progress * r.km;
        QPointF tip;
        for (int i = 1; i < r.len; i++) {
            double km = g.find(r.path[i - 1], r.path[i])->km, part = qBound(0.0, left / km, 1.0);
            if (part <= 0) break;
            QPointF a = pos(r.path[i - 1]);
            tip = a + (pos(r.path[i]) - a) * part;
            p.setPen(QPen(QColor(c.red(), c.green(), c.blue(), 60), w * 3, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, tip);
            p.setPen(QPen(c, w, Qt::SolidLine, Qt::RoundCap));
            p.drawLine(a, tip);
            left -= km;
        }
        return tip;
    }
    void land(QPainter &p, double x, double y, double w, double h, QColor c, const QString &label) {
        QRectF r(screen(x, y), screen(x + w, y + h));
        p.setPen(Qt::NoPen);
        p.setBrush(c);
        p.drawRoundedRect(r, scale * .6, scale * .6);
        p.setPen(QColor(255, 255, 255, 70));
        p.drawText(r.adjusted(8, 6, -8, -6), Qt::AlignTop | Qt::AlignHCenter, label);
    }
    void paintEvent(QPaintEvent *) override {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        QLinearGradient bg(0, 0, width(), height());
        bg.setColorAt(0, QColor("#17112b"));
        bg.setColorAt(.55, QColor("#0d1020"));
        bg.setColorAt(1, QColor("#1f0f1c"));
        p.fillRect(rect(), bg);
        QFont f("Segoe UI");
        f.setPixelSize(13);
        f.setBold(true);
        p.setFont(f);
        p.setPen(QColor(255, 255, 255, 12));             // street grid
        QPointF lo = world(QPointF(0, 0)), hi = world(QPointF(width(), height()));
        double step = scale < 40 ? 1 : .5;
        for (double x = std::floor(lo.x()); x <= hi.x(); x += step) p.drawLine(screen(x, lo.y()), screen(x, hi.y()));
        for (double y = std::floor(lo.y()); y <= hi.y(); y += step) p.drawLine(screen(lo.x(), y), screen(hi.x(), y));
        for (int layer = 0; layer < 3; layer++) {        // layered mountain ridge
            QPainterPath h;
            h.moveTo(screen(-11, -5));
            for (double x = -11; x <= 28; x += 1.5)
                h.lineTo(screen(x, -1.3 + layer * .55 + .5 * std::sin(x * 1.3 + layer * 2)));
            h.lineTo(screen(28, -5));
            p.fillPath(h, QColor(40 + layer * 14, 70 + layer * 22, 100 + layer * 14, 110));
        }
        p.setPen(QColor("#b9d4e8"));
        p.drawText(screen(8, .1), "MARGALLA HILLS");
        land(p, 0.2, 1.8, 17, 8, QColor(255, 59, 82, 14), "ISLAMABAD");
        land(p, 4.5, 12.6, 15, 9.8, QColor(255, 140, 60, 14), "RAWALPINDI");
        for (int i = 0; i < g.n && i < 15; i++)          // sector blocks
            if (g.p[i].alive) land(p, g.p[i].x - .85, g.p[i].y - .85, 1.7, 1.7, QColor(255, 255, 255, 12), "");
        land(p, 7.3, 4.3, 1.4, 1.4, QColor(30, 140, 80, 90), "PARK");
        land(p, 14, 8.3, 2, 1.5, QColor(30, 140, 80, 90), "SHAKARPARIAN");
        land(p, 17, 6.4, 2.8, 2.8, QColor(30, 130, 210, 130), "RAWAL LAKE");
        QPolygonF river;
        for (int i = 0; i <= 24; i++) river << screen(19 - i * .8, 9.4 + i * .55 + std::sin(i * 1.1) * .45);
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(QColor(30, 130, 210, 120), scale * .14, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p.drawPolyline(river);
        struct Mark { double x, y; const char *icon, *text; };
        static const Mark marks[] = {{9.4, 2.2, "🕌", "Shah Faisal Masjid"}, {15, 9.5, "🗼", "Monument"}, {10.6, 4.4, "🏬", "Centaurus"},
            {16.6, 5, "🏛", "Parliament"}, {1.4, 9.8, "🎓", "NUST"}, {10.4, 8.5, "🎓", "SZABIST"}, {10.9, 7.4, "🏥", "PIMS"},
            {13.6, 7.4, "🕌", "Lal Masjid"}, {8.3, 16.6, "🕌", "Jamia Masjid"}, {7, 19, "🚉", "Station"}, {13.4, 16, "✈", "Airbase"},
            {13.6, 19.4, "🎡", "Ayub Park"}, {9.4, 19.8, "🛍", "Saddar"}, {17.6, 2.6, "🕌", "Bari Imam"}};
        p.setPen(QColor("#d8c9cc"));
        for (const Mark &m : marks) {
            p.drawText(screen(m.x, m.y), QString::fromUtf8(m.icon) + (scale > 55 ? " " + QString(m.text) : QString()));
        }
        for (int i = 0; i < g.n; i++)
            for (Road *r = g.roads(i); r; r = r->next) {
                if (i > r->to) continue;
                static const char *tone[] = {"#e0525f", "#e8884f", "#d9bd55", "#62b58f", "#4fa8d8"};
                QColor c(r->closed ? "#ff0033" : tone[r->safety - 1]);
                c.setAlpha(r->safety < level ? 80 : 190);
                p.setPen(QPen(QColor("#000000"), qBound(6.0, scale / 9, 18.0), Qt::SolidLine, Qt::RoundCap));
                p.drawLine(pos(i), pos(r->to));
                p.setPen(QPen(c, qBound(3.0, scale / 14, 12.0), r->closed ? Qt::DotLine : Qt::SolidLine, Qt::RoundCap));
                p.drawLine(pos(i), pos(r->to));
                if (scale > 90) {
                    p.setPen(QColor("#94a3b8"));
                    p.drawText((pos(i) + pos(r->to)) / 2, QString("%1 km | S%2").arg(r->km, 0, 'f', 1).arg(r->safety));
                }
            }
        drawRoute(p, plain, QColor("#ffb020"), 11);
        QPointF tip = drawRoute(p, safe, QColor("#2ee6a6"), 6);
        if (safe.len) {                                  // moving marker
            p.setPen(QPen(QColor("#2ee6a6"), 4));
            p.setBrush(Qt::white);
            p.drawEllipse(tip, 9, 9);
        }
        QList<QRectF> used;
        for (int i = 0; i < g.n; i++) {
            if (!g.p[i].alive) continue;
            bool end = i == from || i == to;
            QColor c(i == from ? "#2ee6a6" : i == to ? "#ff1f3d" : "#ff3b52");
            double s = end ? 11 : i == hover ? 10 : 6;
            if (end) {                                   // steady glow
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(c.red(), c.green(), c.blue(), 70));
                p.drawEllipse(pos(i), s + 9, s + 9);
            }
            p.setPen(QPen(Qt::white, 2));
            p.setBrush(c);
            p.drawEllipse(pos(i), s, s);
            if (scale > 30 || end || i == hover) {
                QPointF at = pos(i) + QPointF(s + 4, -s);
                QRectF tag = QFontMetricsF(p.font()).boundingRect(Q(g.p[i].name)).translated(at).adjusted(-6, -2, 6, 2);
                bool clash = false;
                for (const QRectF &u : used) clash = clash || u.intersects(tag);
                if (clash && !end && i != hover) continue;
                used << tag;
                p.setPen(Qt::NoPen);
                p.setBrush(QColor(10, 8, 20, 190));
                p.drawRoundedRect(tag, 8, 8);
                p.setPen(QColor("#f8f4ff"));
                p.drawText(at, Q(g.p[i].name));
            }
        }
        for (int i = 0; i < int(reveal) && i < shown; i++) {   // BFS / DFS playback
            QRectF b(pos(order[i]) + QPointF(-12, 10), QSizeF(24, 20));
            p.setPen(Qt::NoPen);
            p.setBrush(QColor("#facc15"));
            p.drawRoundedRect(b, 8, 8);
            p.setPen(Qt::black);
            p.drawText(b, Qt::AlignCenter, QString::number(i + 1));
        }
        const char *key[] = {"#e0525f", "#e8884f", "#d9bd55", "#62b58f", "#4fa8d8"};
        for (int i = 0; i < 5; i++) {
            QRectF b(width() / 2.0 - 190 + i * 76, height() - 34, 72, 22);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(key[i]));
            p.drawRoundedRect(b, 11, 11);
            p.setPen(Qt::black);
            p.drawText(b, Qt::AlignCenter, QString("Safety %1").arg(i + 1));
        }
        if (!banner.isEmpty()) {
            QRectF b(width() / 2.0 - 260, 72, 520, 46);
            p.setPen(QPen(QColor("#ffd1e1"), 2));
            p.setBrush(QColor("#a11d63"));
            p.drawRoundedRect(b, 23, 23);
            p.setPen(Qt::white);
            p.drawText(b, Qt::AlignCenter, banner);
        }
        if (toastLife > 0) {
            p.setOpacity(qMin(1.0, toastLife * 2));
            QRectF b(width() / 2.0 - 260, 18, 520, 46);
            p.setPen(QPen(QColor("#ff3b52"), 2));
            p.setBrush(QColor("#1c0a0d"));
            p.drawRoundedRect(b, 14, 14);
            p.setPen(Qt::white);
            p.drawText(b, Qt::AlignCenter, toastText);
        }
    }
    void wheelEvent(QWheelEvent *e) override {
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
        QPointF mousePosition = e->position();
#else
        QPointF mousePosition = e->posF();
#endif
        QPointF offset = mousePosition - QPointF(width() / 2.0, height() / 2.0);
        QPointF pointUnderMouse = cam + offset / scale;
        zoomBy(std::pow(1.0015, e->angleDelta().y()));
        goal = pointUnderMouse - offset / want;
    }
    void mouseDoubleClickEvent(QMouseEvent *e) override {
        if (at(e->pos()) >= 0) return;
        goal = world(e->pos());
        zoomBy(1.7);
    }
    void mousePressEvent(QMouseEvent *e) override { last = press = e->pos(); }
    void mouseMoveEvent(QMouseEvent *e) override {
        QPointF m = e->pos();
        hover = at(m);
        setCursor(hover >= 0 ? Qt::PointingHandCursor : Qt::OpenHandCursor);
        if (e->buttons()) { goal -= (m - last) / scale; cam = goal; }
        last = m;
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        QPointF m = e->pos();
        if (QLineF(m, press).length() > 5) return;      // it was a drag
        int i = at(m);
        if (e->button() == Qt::RightButton) { if (i >= 0) menu(i, e->globalPos()); return; }
        if (i >= 0) picked(i);
        else clicked(world(m).x(), world(m).y());
    }
};

class Window : public QMainWindow {
    MapView *map = new MapView;
    QComboBox *from = new QComboBox, *to = new QComboBox, *strategy = new QComboBox;
    QSpinBox *level = new QSpinBox;
    QLabel *stats = new QLabel;
    QScrollArea *leftPanel = nullptr, *rightPanel = nullptr;
    QString pending;                                     // place waiting to be put on the map
    ShortestSafeRoute shortSafe;
    SafestRoute safest;
    NormalRoute normal;

    int id(QComboBox *c) { return c->currentData().isValid() ? c->currentData().toInt() : -1; }
    void choose(QComboBox *c, int i) { c->setCurrentIndex(c->findData(i)); }
    void popup(const QString &title, const QString &body) { QMessageBox::information(this, title, body); }
    bool sure(const QString &q) { return QMessageBox::question(this, "Please confirm", q) == QMessageBox::Yes; }
    QString ask(const QString &title, const QString &label) {
        return QInputDialog::getText(this, title, label).remove('|').trimmed();
    }
    int wanted = 0, first = -1;                          // guided picking
    std::function<void(int, int)> action;
    void cancel() { wanted = 0; first = -1; pending.clear(); map->banner.clear(); }
    void pick(int count, const QString &title, std::function<void(int, int)> then) {
        cancel();
        QString how = count == 1 ? "Click the place on the map." : "Step 1: click the first place.<br>Step 2: click the second place.";
        if (QMessageBox::information(this, title, "<h3>" + title + "</h3>" + how + "<br><br>Press Esc to cancel.",
                                     QMessageBox::Ok | QMessageBox::Cancel) != QMessageBox::Ok) return;
        wanted = count;
        action = then;
        map->banner = "👉 " + title + (count == 1 ? ": click a place" : ": click place 1 of 2");
    }
    void handlePick(int i) {
        if (wanted == 2 && first < 0) {
            first = i;
            choose(to, -1);
            choose(from, i);
            map->banner = "👉 Now click place 2 of 2 (not " + from->currentText() + ")";
            return;
        }
        if (wanted == 2 && i == first) { popup("Oops", "Pick a different second place."); return; }
        int a = wanted == 2 ? first : i;
        if (wanted == 2) choose(to, i);
        auto then = action;
        cancel();
        then(a, i);
    }
    bool taken(const QString &s) {
        for (int i = 0; i < g.n; i++)
            if (g.p[i].alive && Q(g.p[i].name).compare(s, Qt::CaseInsensitive) == 0) {
                popup("Name taken", "A place with that name already exists.");
                return true;
            }
        return false;
    }
    void roadTool(const QString &title, int what) {
        pick(2, title, [this, what](int, int) { editRoad(what); });
    }
    bool need(bool two) {
        if (id(from) >= 0 && (!two || (id(to) >= 0 && id(to) != id(from)))) return true;
        popup("One step first", two ? "Choose a START and a different DESTINATION (click two dots on the map)."
                                    : "Choose a START place (click a dot on the map).");
        return false;
    }
    void reload(int a = -1, int b = -1) {
        int ids[MAXP], n = sortedNames(ids);             // A-Z using the BST
        for (QComboBox *c : {from, to}) {
            QSignalBlocker block(c);
            c->clear();
            for (int i = 0; i < n; i++) c->addItem(Q(g.p[ids[i]].name), ids[i]);
        }
        choose(from, a);
        choose(to, b);
        route();
    }
    void route() {
        map->from = id(from);
        map->to = id(to);
        map->level = level->value();
        map->safe = map->plain = Route();
        map->shown = 0;
        map->progress = 0;
        stats->setText("<span style='color:#8d8d99'>Pick a start and destination</span>");
        if (map->from >= 0 && map->to >= 0) {
            RouteFinder *f = strategy->currentIndex() ? (RouteFinder *)&safest : &shortSafe;
            map->safe = f->find(g, map->from, map->to, map->level);
            map->plain = normal.find(g, map->from, map->to, map->level);
            map->flyTo(map->safe);
            const Route &s = map->safe;
            stats->setText(s.len ? QString("<span style='font-size:34px;color:#ff3b52'><b>%1</b></span> km<br>Safety %2 / 5 &middot; %3 stops<br><span style='color:#ffb020'>Normal: %4 km</span>")
                .arg(s.km, 0, 'f', 1).arg(s.lowest).arg(s.len).arg(map->plain.km, 0, 'f', 1) : QString("<b style='color:#ff3b52'>No safe route</b>"));
            map->toast(map->safe.len ? QString("🔥 Route found: %1 km").arg(map->safe.km, 0, 'f', 1) : "😬 No safe route, lower the safety");
        }
    }
    void details() {
        if (!need(true)) return;
        route();
        const Route &s = map->safe;
        if (!s.len) { popup("No safe route", "Try a lower minimum safety level."); return; }
        QString t = QString("<h2>Safe route: %1 km</h2><p>Lowest safety on the way: %2 / 5</p><p>Normal shortest: %3 km, safety %4 / 5</p><ol>")
                        .arg(s.km, 0, 'f', 1).arg(s.lowest).arg(map->plain.km, 0, 'f', 1).arg(map->plain.lowest);
        for (int i = 0; i < s.len; i++) t += "<li>" + Q(g.p[s.path[i]].name) + "</li>";
        popup("Route details", t + "</ol>");
    }
    void editRoad(int what) {
        if (!need(true)) return;
        int a = id(from), b = id(to);
        Road *r = g.find(a, b), *back = g.find(b, a);
        if (what == 0) {
            if (r) { popup("🛣️\nNew road", "These two places already have a road."); return; }
            bool ok;
            int s = QInputDialog::getInt(this, "🛣️\nNew road", "Safety level (1 = unsafe, 5 = safe):", 3, 1, 5, 1, &ok);
            if (!ok) return;
            g.addRoad(a, b, s);
        } else if (!r) { popup("No road", "There is no direct road between these two places."); return; }
        else if (what == 1) {
            bool ok;
            int s = QInputDialog::getInt(this, "Road safety", "New safety level (1-5):", r->safety, 1, 5, 1, &ok);
            if (!ok) return;
            r->safety = back->safety = s;
        } else if (what == 2) r->closed = back->closed = !r->closed;
        else { if (!sure("Delete this road?")) return; g.removeRoad(a, b); }
        route();
        r = g.find(a, b);
        popup("Road updated", r ? QString("Safety %1 / 5, %2.").arg(r->safety).arg(r->closed ? "BLOCKED" : "open") : "Road deleted.");
    }
    void traverse(bool breadth) {
        if (!need(false)) return;
        int n = 0;
        if (breadth) n = bfs(id(from), map->order);
        else { bool seen[MAXP] = {}; dfs(id(from), seen, map->order, n); }
        map->shown = n;
        map->reveal = 0;
        map->fit();
        map->toast(QString("%1: visiting %2 places in order").arg(breadth ? "🌊\nBFS" : "🕳️\nDFS").arg(n));
    }
    void roadList() {
        static Link v[2000], tmp[2000];
        int n = 0;
        for (int i = 0; i < g.n; i++)
            for (Road *r = g.roads(i); r; r = r->next)
                if (i < r->to && n < 2000) v[n++] = {i, r->to, r->safety, r->km, r->closed};
        mergeSort(v, tmp, 0, n);
        QDialog d(this);
        d.setWindowTitle("All roads, shortest first");
        d.resize(700, 600);
        QTableWidget *t = new QTableWidget(n, 4);
        t->setHorizontalHeaderLabels({"From", "To", "Km", "Safety"});
        t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
        for (int i = 0; i < n; i++) {
            QStringList c{Q(g.p[v[i].a].name), Q(g.p[v[i].b].name), QString::number(v[i].km, 'f', 1),
                          QString::number(v[i].safety) + (v[i].closed ? " (blocked)" : "")};
            for (int j = 0; j < 4; j++) t->setItem(i, j, new QTableWidgetItem(c[j]));
        }
        (new QVBoxLayout(&d))->addWidget(t);
        d.exec();
    }
    bool eventFilter(QObject *o, QEvent *e) override {      // keep panels on the edges
        if (o == map && e->type() == QEvent::Resize) {
            leftPanel->setGeometry(14, 14, 290, map->height() - 28);
            rightPanel->setGeometry(map->width() - 284, 14, 270, map->height() - 28);
        }
        return false;
    }
public:
    Window() {
        setWindowTitle("SafeRoute - Islamabad & Rawalpindi");
        setCentralWidget(map);
        QVBoxLayout *v = nullptr;
        auto panel = [&](int w) {
            QScrollArea *a = new QScrollArea(map);
            QWidget *body = new QWidget;
            body->setObjectName("glass");
            v = new QVBoxLayout(body);
            a->setWidget(body);
            a->setWidgetResizable(true);
            a->setFixedWidth(w);
            a->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
            return a;
        };
        auto title = [&](const QString &s) { QLabel *l = new QLabel(s); l->setObjectName("head"); v->addWidget(l); };
        QGridLayout *grid = nullptr;
        int k = 0, cols = 2;
        auto group = [&](const QString &s) { title(s); grid = new QGridLayout; v->addLayout(grid); k = 0; };
        auto add = [&](const char *label, const char *tip, std::function<void()> act) {
            QPushButton *b = new QPushButton(label);
            b->setToolTip(tip);
            b->setCursor(Qt::PointingHandCursor);
            connect(b, &QPushButton::clicked, this, act);
            grid->addWidget(b, k / cols, k % cols);
            k++;
        };
        level->setRange(1, 5);
        level->setValue(3);
        level->setPrefix("🛡️ Min safety: ");
        strategy->addItems({"⚡ Shortest safe", "🛡️ Safest vibes"});
        leftPanel = panel(290);
        QLabel *logo = new QLabel("SAFE<span style='color:#ff3b52'>ROUTE</span>");
        logo->setObjectName("logo");
        v->addWidget(logo);
        title("✨ WHERE WE GOING?");
        v->addWidget(new QLabel("🟢 Start")); v->addWidget(from);
        v->addWidget(new QLabel("🏁 Destination")); v->addWidget(to);
        QPushButton *swapBtn = new QPushButton("🔁 Swap start and end");
        connect(swapBtn, &QPushButton::clicked, this, [this] {
            int a = id(from), b = id(to);
            QSignalBlocker one(from), two(to);
            choose(from, b);
            choose(to, a);
            route();
        });
        v->addWidget(swapBtn);
        v->addWidget(level); v->addWidget(strategy);
        stats->setObjectName("card");
        stats->setWordWrap(true);
        v->addWidget(stats);
        cols = 1; group("");
        add("🚀 Show me the way", "Step-by-step directions", [this] {
            if (id(from) >= 0 && id(to) >= 0 && id(from) != id(to)) details();
            else pick(2, "Plan a route", [this](int, int) { details(); });
        });
        add("🧹 Start over", "Start again", [this] { cancel(); reload(); map->fit(); map->toast("🧼 Fresh start. Pick a spot."); });
        v->addStretch();
        rightPanel = panel(270);
        cols = 2;
        group("📌 SPOTS");
        add("🔍\nFind", "Find a place by name", [this] {
            QString s = ask("🔍\nFind", "Place name (or part of it):");
            if (s.isEmpty()) return;
            int i = searchPlace(s.toStdString());
            if (i < 0) popup("🔍\nFind", "No place matches \"" + s.toHtmlEscaped() + "\".");
            else { map->picked(i); map->goal = QPointF(g.p[i].x, g.p[i].y); map->want = 120; }
        });
        add("📍\nDrop pin", "Name it, then click the map", [this] {
            cancel();
            QString s = ask("Drop a pin", "Name of the new place:");
            if (s.isEmpty() || taken(s)) return;
            popup("Drop your pin", "Click an empty spot on the map to place <b>" + s.toHtmlEscaped() + "</b>. Press Esc to cancel.");
            pending = s;
            map->banner = "📍 Click an empty spot to drop " + s;
        });
        add("✏️\nRename", "Rename any place", [this] {
            pick(1, "Rename a place", [this](int i, int) {
                QString s = ask("Rename", "New name for " + Q(g.p[i].name) + ":");
                if (s.isEmpty() || taken(s)) return;
                g.p[i].name = s.toStdString();
                reload(i);
                popup("Renamed", "It is now called " + s.toHtmlEscaped() + ".");
            });
        });
        add("🗑️\nRemove", "Delete any place or pin", [this] {
            pick(1, "Remove a place", [this](int i, int) {
                QString s = Q(g.p[i].name);
                if (!sure("Delete " + s + " and any roads attached to it?")) return;
                g.removePlace(i);
                reload();
                map->toast("🗑️ " + s + " removed");
            });
        });
        group("🚗 ROADS (start ↔ end)");
        add("🛣️\nNew road", "", [this] { roadTool("Add a road", 0); });
        add("🛡️\nSafety", "", [this] { roadTool("Change road safety", 1); });
        add("🚧\nBlock", "", [this] { roadTool("Block or open a road", 2); });
        add("💥\nDelete", "", [this] { roadTool("Delete a road", 3); });
        group("🔮 EXPLORE");
        add("🌊\nBFS", "Level-by-level visit (queue)", [this] { pick(1, "BFS start point", [this](int i, int) { choose(to, -1); choose(from, i); traverse(true); }); });
        add("🕳️\nDFS", "Depth-first visit (recursion)", [this] { pick(1, "DFS start point", [this](int i, int) { choose(to, -1); choose(from, i); traverse(false); }); });
        add("📜\nAll roads", "Sorted with merge sort", [this] { roadList(); });
        add("💾\nSave", "Writes map.txt", [this] { saveMap(); popup("Saved", "Your map is saved in map3.txt."); });
        group("👀 VIEW");
        add("➕\nZoom", "", [this] { map->zoomBy(1.4); });
        add("➖\nZoom", "", [this] { map->zoomBy(0.7); });
        add("🌍\nWhole map", "", [this] { map->fit(); });
        v->addStretch();
        QPushButton *full = new QPushButton("🗺️ Full map", map);
        full->setObjectName("float");
        full->move(320, 16);
        connect(full, &QPushButton::clicked, this, [this] {
            bool show = !leftPanel->isVisible();
            leftPanel->setVisible(show);
            rightPanel->setVisible(show);
        });
        map->installEventFilter(this);

        for (QComboBox *c : {from, to, strategy})
            connect(c, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this] { route(); });
        connect(level, QOverload<int>::of(&QSpinBox::valueChanged), this, [this] { route(); });
        map->picked = [this](int i) {
            if (wanted) { handlePick(i); return; }
            if (id(from) < 0 || id(to) >= 0) { choose(to, -1); choose(from, i); map->toast("📍 Start locked in. Where to?"); }
            else choose(to, i);
        };
        map->clicked = [this](double x, double y) {
            if (pending.isEmpty()) return;
            int i = g.addPlace(pending.toStdString(), x, y);
            pending.clear();
            map->banner.clear();
            if (i < 0) { popup("Map full", "No more places can be added."); return; }
            reload(i);
            if (QMessageBox::question(this, "Pin dropped 📍", "Connect it to another place with a road now?") != QMessageBox::Yes) return;
            wanted = 2;
            first = i;
            action = [this](int, int) { editRoad(0); };
            map->banner = "👉 Click the place to connect it to";
        };
        QShortcut *esc = new QShortcut(QKeySequence(Qt::Key_Escape), this);
        connect(esc, &QShortcut::activated, this, [this] { cancel(); map->toast("Cancelled"); });
        map->menu = [this](int i, QPoint at) {
            cancel();
            QMenu menu(this);
            menu.addSection(Q(g.p[i].name));
            QAction *a = menu.addAction("🟢 Start here"), *b = menu.addAction("🏁 Go here"), *d = menu.addAction("🗑️ Delete");
            QAction *c = menu.exec(at);
            if (c == a) choose(from, i);
            else if (c == b) choose(to, i);
            else if (c == d && sure("Delete " + Q(g.p[i].name) + " and its roads?")) { g.removePlace(i); reload(); }
        };
        auto key = [this](QKeySequence k, std::function<void()> act) {
            connect(new QShortcut(k, this), &QShortcut::activated, this, act);
        };
        key(QKeySequence("+"), [this] { map->zoomBy(1.4); });
        key(QKeySequence("="), [this] { map->zoomBy(1.4); });
        key(QKeySequence("-"), [this] { map->zoomBy(0.7); });
        key(QKeySequence(Qt::Key_Home), [this] { map->fit(); });
        key(QKeySequence("Ctrl+S"), [this] { saveMap(); map->toast("💾 Saved"); });
        reload();
        QTimer::singleShot(100, this, [this] { map->fit(); map->toast("Click a dot to choose your start. Scroll to zoom, drag to move."); });
    }
};

class Fader : public QObject {
    bool eventFilter(QObject *o, QEvent *e) override {
        QDialog *d = qobject_cast<QDialog *>(o);
        if (d && e->type() == QEvent::Show) {
            QPropertyAnimation *a = new QPropertyAnimation(d, "windowOpacity", d);
            a->setDuration(280);
            a->setStartValue(0.0);
            a->setEndValue(0.97);
            a->start(QAbstractAnimation::DeleteWhenStopped);
        }
        return false;
    }
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    static Fader fader;
    app.installEventFilter(&fader);
    app.setStyleSheet(
        "QWidget{color:#f4eef0;font-family:'Segoe UI';font-size:14px}"
        "QMainWindow,QDialog{background:#111014}"
        "QScrollArea{background:rgba(16,12,16,205);border:1px solid rgba(255,59,82,110);border-radius:18px}"
        "QScrollArea>QWidget>QWidget,QWidget#glass{background:transparent}"
        "QLabel#logo{font-size:26px;font-weight:800;letter-spacing:2px}"
        "QLabel#head{color:#ff3b52;font-weight:bold;font-size:12px;margin-top:8px}"
        "QLabel#card{background:rgba(255,59,82,28);border-radius:12px;padding:10px}"
        "QPushButton{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #2a1830,stop:1 #3a1424);border:2px solid #ff3b7a;border-radius:18px;padding:8px 10px;font-weight:700}"
        "QPushButton:hover{background:qlineargradient(x1:0,y1:0,x2:1,y2:1,stop:0 #ff2d6f,stop:1 #a032ff);border-color:#ffd1e1}"
        "QPushButton:pressed{background:#7a1fbf}"
        "QPushButton#float{background:rgba(16,12,16,220)}"
        "QMessageBox QPushButton,QInputDialog QPushButton{background:#d91e36;min-width:90px}"
        "QComboBox,QSpinBox,QLineEdit,QTableWidget,QComboBox QAbstractItemView,QHeaderView::section{background:#1d191f;border:1px solid #47222b;border-radius:8px;padding:6px;selection-background-color:#d91e36}"
        "QToolTip{background:#111014;border:1px solid #ff3b52}");
    if (!loadMap()) defaultMap();
    Window w;
    w.showMaximized();
    return app.exec();
}
