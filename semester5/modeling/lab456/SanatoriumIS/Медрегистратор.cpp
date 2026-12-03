/**
 * Project SanatoriumIS. Лабораторная работа № 6
 */

#include "Медрегистратор.h"
#include "ВидПроцедуры.h"
#include "Заезд.h"
#include "ЗаписьНаПриём.h"
#include "ЗаписьНаСеанс.h"
#include "ИнтервалПриёма.h"
#include "Назначение.h"
#include "СеансПроцедуры.h"

Медрегистратор::Медрегистратор() {
}

Строка Медрегистратор::роль() const {
    // TODO implement here
    return {};
}

void Медрегистратор::добавитьИнтервал(ИнтервалПриёма& интервал) {
    // TODO implement here
}

void Медрегистратор::добавитьВидПроцедуры(ВидПроцедуры& вид) {
    // TODO implement here
}

void Медрегистратор::добавитьСеанс(СеансПроцедуры& сеанс) {
    // TODO implement here
}

bool Медрегистратор::записатьНаПриём(ЗаписьНаПриём& запись) {
    // TODO implement here
    return false;
}

Сеансы Медрегистратор::свободныеСеансы(const Назначение& назначение, const Заезд& заезд) const {
    // TODO implement here
    return {};
}

bool Медрегистратор::записатьНаСеанс(ЗаписьНаСеанс& запись) {
    // TODO implement here
    return false;
}
