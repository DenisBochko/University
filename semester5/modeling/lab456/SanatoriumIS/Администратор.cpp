/**
 * Project SanatoriumIS. Лабораторная работа № 6
 */

#include "Администратор.h"
#include "Заезд.h"
#include "Мероприятие.h"
#include "Номер.h"
#include "Путёвка.h"
#include "РассылкаАкции.h"

Администратор::Администратор() {
}

Строка Администратор::роль() const {
    // TODO implement here
    return {};
}

void Администратор::добавитьНомер(Номер& номер) {
    // TODO implement here
}

Номера Администратор::свободныеНомера(Дата заезд, Дата выезд) const {
    // TODO implement here
    return {};
}

void Администратор::оформитьЗаезд(Заезд& заезд) {
    // TODO implement here
}

Путёвка Администратор::сформироватьПутёвку(const Заезд& заезд) const {
    // TODO implement here
    return {};
}

void Администратор::записатьНаМероприятие(Мероприятие& событие, Заезд& заезд) {
    // TODO implement here
}

void Администратор::запланироватьАкцию(РассылкаАкции& рассылка) {
    // TODO implement here
}
