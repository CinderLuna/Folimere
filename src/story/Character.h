#ifndef FOLIMERE_STORY_CHARACTER_H
#define FOLIMERE_STORY_CHARACTER_H
#include <QString>
#include <QUuid>

namespace folimere
{
struct Character
{
    QUuid id = QUuid::createUuid();
    QString name = "New character";
    QString aliases, pronouns, role, group, description, motivation, notes;
};
} // namespace folimere

#endif // FOLIMERE_STORY_CHARACTER_H
