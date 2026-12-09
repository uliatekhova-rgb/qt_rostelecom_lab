#include "database.h"

#include <QSqlDatabase>
#include <QSqlQuery>
#include <QSqlError>
#include <QStringList>

bool Database::init(QString *error)
{
    QSqlDatabase db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"),
                                                   QStringLiteral("qt_sql_default_connection"));
    db.setDatabaseName("figures.db");           // файл создастся рядом с exe
    if (!db.open()) {
        *error = db.lastError().text();
        return false;
    }

   const char *const sql[] = {
        // SQLite по умолчанию не проверяет внешние ключи - включаем
        "PRAGMA foreign_keys = ON",

        // при каждом запуске начинаем с чистой базы
        "DROP VIEW  IF EXISTS figures_view",
        "DROP TABLE IF EXISTS links",
        "DROP TABLE IF EXISTS figures",

        // фигуры: идентификатор, тип, размеры
        "CREATE TABLE figures ("
        " id   INTEGER PRIMARY KEY AUTOINCREMENT,"
        " type TEXT NOT NULL,"
        " w    REAL,"
        " h    REAL)",

        // связи: пара фигур. ON DELETE CASCADE - при удалении фигуры
        // СУБД сама удалит все её связи
        "CREATE TABLE links ("
        " a INTEGER NOT NULL REFERENCES figures(id) ON DELETE CASCADE,"
        " b INTEGER NOT NULL REFERENCES figures(id) ON DELETE CASCADE,"
        " PRIMARY KEY (a, b))",

        // то, что показываем пользователю: id, тип, id связанных фигур,
        // общее количество фигур такого типа
        "CREATE VIEW figures_view AS "
        "SELECT f.id AS id, f.type AS type,"
        " (SELECT group_concat(CASE WHEN l.a = f.id THEN l.b ELSE l.a END, ', ')"
        "    FROM links l WHERE l.a = f.id OR l.b = f.id) AS links,"
        " (SELECT COUNT(*) FROM figures g WHERE g.type = f.type) AS cnt "
        "FROM figures f"
    };

    QSqlQuery q(db);
    for (const char *text : sql) {
        const QString s = QString::fromUtf8(text);
        if (!q.exec(s)) {
            *error = q.lastError().text() + "\n" + s;
            return false;
        }
    }
    return true;
}
