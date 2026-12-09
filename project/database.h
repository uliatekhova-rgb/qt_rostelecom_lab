#ifndef DATABASE_H
#define DATABASE_H

#include <QString>

// Номера столбцов представления figures_view (используются моделью и делегатом)
namespace Col {
enum { Id = 0, Type = 1, Links = 2, Count = 3 };
}

namespace Database {
// Открывает SQLite, создаёт таблицы и представление. При ошибке пишет текст в *error
bool init(QString *error);
}

#endif // DATABASE_H
