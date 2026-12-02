#include <algorithm>
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

// Короткое имя для работы с путями и файлами
namespace fs = std::filesystem;

// Календарная дата с годом, месяцем и днём
typedef std::chrono::year_month_day Date;

// Количество должностей в справочнике класса Unemployed.
const int positionCount = 4;

// Проверяет условие и выбрасывает исключение с указанным сообщением, если условие ложно.
void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

// Возвращает дату в текстовом формате ГГГГ-ММ-ДД.
std::string formatDate(Date date) {
    std::ostringstream text;
    text << std::setfill('0') << std::setw(4) << int(date.year()) << '-'
         << std::setw(2) << unsigned(date.month()) << '-'
         << std::setw(2) << unsigned(date.day());
    return text.str();
}

// Возвращает дату через один календарный месяц.
Date oneMonthAfter(Date date) {
    using namespace std::chrono;
    const Date next = date + months{1};
    // Например, для 31 января конец календарного месяца приходится на последний день февраля.
    if (next.ok()) {
        return next;
    }
    return Date{next.year() / next.month() / last};
}

// Возвращает количество дней между двумя датами.
int countDaysBetween(Date from, Date to) {
    const std::chrono::sys_days firstDay{from};
    const std::chrono::sys_days lastDay{to};
    return (lastDay - firstDay).count();
}

// Проверяет, существует ли в справочнике элемент с заданным индексом.
bool isValidCatalogIndex(int index, std::size_t catalogSize) {
    return index >= 0 && static_cast<std::size_t>(index) < catalogSize;
}

// Преобразует строку цифр в число.
// Используем для коротких чисел в дате и времени.
int readDigits(const std::string& text) {
    int number = 0;
    for (char digit : text) {
        require(digit >= '0' && digit <= '9', "Ожидалось неотрицательное число");
        number = number * 10 + (digit - '0');
    }
    return number;
}

// Читает календарную дату из текста и проверяет её корректность.
Date readDate(const std::string& text) {
    using namespace std::chrono;
    require(text.size() == 10 && text[4] == '-' && text[7] == '-',
            "Дата должна быть в формате ГГГГ-ММ-ДД");

    const int yearNumber = readDigits(text.substr(0, 4));
    const unsigned monthNumber = readDigits(text.substr(5, 2));
    const unsigned dayNumber = readDigits(text.substr(8, 2));
    const Date date{year{yearNumber}, month{monthNumber}, day{dayNumber}};
    require(date.ok() && yearNumber > 0, "Некорректная календарная дата");
    return date;
}

// Кастомные типы
// Пол соискателя или требование вакансии. Any означает, что подходит любой пол.
enum class Sex { Any, Male, Female };

// Статус учёта соискателя. Active - состоит на учёте, Deregistered - снят с учёта.
enum class RegistrationStatus { Active, Deregistered };

// Статус вакансии.
enum class VacancyStatus { Open, Closed };

// Состояние направления. Pending - ожидает результата, Refused - отказ,
// Hired - соискатель трудоустроен, Cancelled - направление отменено.
enum class ReferralOutcome { Pending, Refused, Hired, Cancelled };

// Общие сведения о человеке.
class Person {
public:
    // Создаёт запись о человеке с фамилией, полом и возрастом.
    Person(std::string surname, Sex sex, int age) {
        surname_ = surname;
        sex_ = sex;
        age_ = age;
    }

    // Возвращает фамилию человека.
    std::string getSurname() const {
        // const после скобок относится к методу.
        // Он говорит компилятору, что метод только читает поля объекта.
        return surname_;
    }

    // Возвращает пол человека.
    Sex getSex() const {
        return sex_;
    }

    // Возвращает возраст человека в годах.
    int getAge() const {
        return age_;
    }
private:
    std::string surname_;
    Sex sex_;
    int age_;
};

// Одно направление соискателя на конкретную вакансию.
class Referral {
public:
    // Создаёт направление на указанную вакансию.
    Referral(int vacancyId, std::string firmName, Date issuedOn, int positionIndex) {
        vacancyId_ = vacancyId;
        firmName_ = firmName;
        issuedOn_ = issuedOn;
        positionIndex_ = positionIndex;
    }
    // Возвращает номер вакансии, на которую выдано направление.
    int getVacancyId() const {
        return vacancyId_;
    }
    // Возвращает дату выдачи направления.
    Date getIssuedOn() const {
        return issuedOn_;
    }
    // Проверяет, ожидает ли направление результата.
    bool isPending() const {
        return outcome_ == ReferralOutcome::Pending;
    }
    // Записывет результат направления. При отказе записывет его причину.
    void setOutcome(ReferralOutcome outcome, std::string refusalReason = "") {
        outcome_ = outcome;
        refusalReason_ = refusalReason;
    }
    // Читает одну запись о направлении и создаёт из неё объект.
    static Referral read(std::istream& input) {
        // Читаем поля в том порядке, в котором они записаны в файле.
        int vacancyId = 0;
        std::string firmName;
        std::string dateText;
        int positionIndex = 0;
        int outcomeCode = 0;
        std::string refusalReason;

        // позволяет прочитать название или причину с пробелами.
        input >> vacancyId
              >> std::quoted(firmName)
              >> dateText
              >> positionIndex
              >> outcomeCode
              >> std::quoted(refusalReason);

        require(bool(input), "неполная запись о направлении");

        // Проверяем сведения о вакансии и индекс должности.
        require(vacancyId > 0, "некорректный номер вакансии");
        require(!firmName.empty(), "отсутствует название фирмы");
        require(
            isValidCatalogIndex(positionIndex, positionCount),
            "некорректный индекс должности"
        );

        // Проверяем числовой код, затем переводим его в значение перечисления.
        const int firstOutcome = static_cast<int>(ReferralOutcome::Pending);
        const int lastOutcome = static_cast<int>(ReferralOutcome::Cancelled);
        require(
            outcomeCode >= firstOutcome && outcomeCode <= lastOutcome,
            "некорректный код результата направления, код должен быть не меньше 0 и не больше 3"
        );

        const ReferralOutcome outcome = static_cast<ReferralOutcome>(outcomeCode);

        // При отказе причина обязательна. В остальных случаях строка пустая.
        const bool wasRefused = outcome == ReferralOutcome::Refused;
        const bool hasReason = !refusalReason.empty();
        require(wasRefused == hasReason, "причина не соответствует результату направления");

        // Преобразуем текст в дату, создаём направление и записываем результат.
        const Date issuedOn = readDate(dateText);
        Referral referral(vacancyId, firmName, issuedOn, positionIndex);
        referral.setOutcome(outcome, refusalReason);

        return referral;
    }

    // Записывает поля этого направления в выходной поток.
    void save(std::ostream& output) const {
        // Записываем номер вакансии и название фирмы.
        output << vacancyId_ << ' ' << std::quoted(firmName_) << ' ';

        // Записываем дату выдачи и индекс предложенной должности.
        output << formatDate(issuedOn_) << ' ' << positionIndex_ << ' ';

        // Записываем код результата и причину отказа, затем завершаем строку.
        output << static_cast<int>(outcome_) << ' '
               << std::quoted(refusalReason_) << '\n';
    }

private:
    int vacancyId_;        // Номер вакансии, на которую направили соискателя.
    std::string firmName_; // Название фирмы на момент выдачи направления.
    Date issuedOn_;        // Дата выдачи направления.
    int positionIndex_;    // Индекс предложенной должности в справочнике.

    // Сразу после выдачи направление ожидает результата.
    ReferralOutcome outcome_ = ReferralOutcome::Pending;
    std::string refusalReason_;
};

// Одна карточка соискателя со статусом учёта и историей направлений.
class Unemployed : public Person {
public:
    // Возвращает справочник уровней образования.
    // Метод static, потому что он возвращает один общий справочник.
    static const std::array<std::string, 3>& getEducationCatalog() {
        return educationNames;
    }
    // Возвращает справочник профессий.
    static const std::array<std::string, 3>& getProfessionCatalog() {
        return professionNames;
    }
    // Возвращает справочник должностей.
    static const std::array<std::string, positionCount>& getPositionCatalog() {
        return positionNames;
    }
    // Возвращает индекс профессии, к которой относится должность.
    static std::size_t getProfessionIndexForPosition(int position) {
        return positionProfessions[position];
    }
    // Возвращает номер карточки соискателя.
    int getId() const {
        return id_;
    }
    // Возвращает индекс образования соискателя.
    int getEducationIndex() const {
        return educationIndex_;
    }
    // Возвращает стаж на последней должности в месяцах.
    int getLastPositionMonths() const {
        return lastPositionMonths_;
    }
    // Возвращает общий стаж соискателя в месяцах.
    int getTotalExperienceMonths() const {
        return totalExperienceMonths_;
    }
    // Возвращает дату постановки соискателя на учёт.
    Date getRegisteredOn() const {
        return registeredOn_;
    }
    // Проверяет, состоит ли соискатель на учёте.
    bool isActive() const {
        return status_ == RegistrationStatus::Active;
    }
    // Возвращает название желаемой должности.
    const std::string& getDesiredPositionName() const {
        return positionNames[desiredPositionIndex_];
    }
    // Возвращает историю направлений соискателя.
    const std::vector<Referral>& getReferrals() const {
        return referrals_;
    }
    // Добавляет направление в карточку соискателя.
    void addReferral(const Referral& referral) {
        referrals_.push_back(referral);
    }
    // Ищет незавершённое направление соискателя на указанную вакансию.
    Referral* findPendingReferral(int vacancyId) {
        for (Referral& referral : referrals_) {
            if (referral.getVacancyId() == vacancyId && referral.isPending()) {
                return &referral;
            }
        }
        return nullptr;
    }
    // Отменяет незавершённое направление соискателя на указанную вакансию.
    void cancelReferral(int vacancyId) {
        Referral* referral = findPendingReferral(vacancyId);
        if (referral) {
            referral->setOutcome(ReferralOutcome::Cancelled);
        }
    }
    // Снимает соискателя с учёта и отменяет его незавершённые направления.
    void deregister() {
        // После снятия с учёта сохраняем карточку и завершаем оставшиеся направления.
        status_ = RegistrationStatus::Deregistered;
        for (Referral& referral : referrals_) {
            if (referral.isPending()) {
                referral.setOutcome(ReferralOutcome::Cancelled);
            }
        }
    }
    // Читает запись о соискателе и возвращает заполненную карточку.
    static Unemployed read(std::istream& input) {
        // Порядок полей в read и save совпадает с форматом текстового файла.
        // std::quoted позволяет хранить в одной записи названия и причины отказа с пробелами.
        int id = 0;
        int sex = 0;
        int age = 0;
        int status = 0;
        std::string surname;
        std::string date;

        input >> id >> std::quoted(surname) >> sex >> age;

        require(
            bool(input),
            "не удалось прочитать номер, фамилию, пол и возраст соискателя"
        );

        require(
            id > 0 && !surname.empty() && (sex == 1 || sex == 2) && age > 0,
            "некорректные сведения о соискателе"
        );

        // Сначала создаём карточку с данными базового класса Person.
        Unemployed card(surname, static_cast<Sex>(sex), age);
        card.id_ = id;

        // Затем читаем сведения об образовании, должности и стаже.
        input >> card.educationIndex_ >> card.professionIndex_
              >> card.lastPositionIndex_ >> card.lastPositionMonths_
              >> card.totalExperienceMonths_ >> date >> card.desiredSalaryRubles_
              >> card.desiredPositionIndex_ >> status;

        require(bool(input), "неполная карточка соискателя");

        // Проверяем индексы перед обращением к справочникам.
        require(isValidCatalogIndex(card.educationIndex_, educationNames.size()) &&
                isValidCatalogIndex(card.professionIndex_, professionNames.size()) &&
                isValidCatalogIndex(card.lastPositionIndex_, positionNames.size()) &&
                isValidCatalogIndex(card.desiredPositionIndex_, positionNames.size()),
                "индекс в справочнике соискателя вне допустимых границ");
        require(card.lastPositionMonths_ >= 0 &&
                card.totalExperienceMonths_ >= card.lastPositionMonths_ &&
                card.desiredSalaryRubles_ >= 0 && (status == 0 || status == 1),
                "некорректный стаж, зарплата или статус соискателя");
        card.registeredOn_ = readDate(date);
        card.status_ = static_cast<RegistrationStatus>(status);
        return card;
    }
    // Записывает данные карточки соискателя в выходной поток.
    void save(std::ostream& output) const {
        output << "applicant " << id_ << ' ' << std::quoted(getSurname()) << ' '
               << int(getSex()) << ' ' << getAge() << ' ' << educationIndex_ << ' '
               << professionIndex_ << ' ' << lastPositionIndex_ << ' ' << lastPositionMonths_
               << ' ' << totalExperienceMonths_ << ' ' << formatDate(registeredOn_)
               << ' ' << desiredSalaryRubles_ << ' ' << desiredPositionIndex_ << ' '
               << int(status_) << '\n';
    }

private:
    // Создаёт карточку соискателя с основными сведениями о человеке.
    Unemployed(const std::string& surname, Sex sex, int age) : Person(surname, sex, age) {}

    // Общие справочники. В карточках сохраняются индексы строк этих массивов.
    static const std::array<std::string, 3> educationNames;
    static const std::array<std::string, 3> professionNames;
    static const std::array<std::string, positionCount> positionNames;
    static const std::array<std::size_t, positionCount> positionProfessions;

    int id_ = 0;
    int educationIndex_ = 0;
    int professionIndex_ = 0;
    int lastPositionIndex_ = 0;
    int lastPositionMonths_ = 0;
    int totalExperienceMonths_ = 0;
    Date registeredOn_;
    int desiredSalaryRubles_ = 0;
    int desiredPositionIndex_ = 0;
    RegistrationStatus status_ = RegistrationStatus::Active;
    std::vector<Referral> referrals_;
};

const std::array<std::string, 3> Unemployed::educationNames{
    "Среднее", "Среднее профессиональное", "Высшее"
};
const std::array<std::string, 3> Unemployed::professionNames{
    "Слесарь", "Оператор", "Электрик"
};
const std::array<std::string, positionCount> Unemployed::positionNames{
    "Слесарь", "Оператор", "Электрик", "Оператор станков"
};
// Оператор и оператор станков относятся к одной специальности в рейтинге.
const std::array<std::size_t, positionCount> Unemployed::positionProfessions{0, 1, 2, 1};

// Одна вакансия работодателя и требования к соискателю.
class VacancyEntry {
public:
    // Возвращает номер вакансии.
    int getId() const {
        return id_;
    }
    // Возвращает название фирмы, открывшей вакансию.
    const std::string& getFirmName() const {
        return firmName_;
    }
    // Возвращает индекс вакантной должности в справочнике.
    int getPositionIndex() const {
        return positionIndex_;
    }
    // Возвращает название вакантной должности.
    const std::string& getPositionName() const {
        return Unemployed::getPositionCatalog()[positionIndex_];
    }
    // Возвращает дату открытия вакансии.
    Date getOpenedOn() const {
        return openedOn_;
    }
    // Проверяет, открыта ли вакансия.
    bool isOpen() const {
        return status_ == VacancyStatus::Open;
    }
    // Устанавливает статус вакансии.
    void setStatus(VacancyStatus status) {
        status_ = status;
    }
    // Проверяет, соответствует ли соискатель требованиям вакансии.
    bool isApplicantSuitable(const Unemployed& applicant) const {
        const bool suitableSex = requiredSex_ == Sex::Any || applicant.getSex() == requiredSex_;
        const bool suitableAge = applicant.getAge() >= minAge_ && applicant.getAge() <= maxAge_;
        const bool suitableEducation = applicant.getEducationIndex() == requiredEducationIndex_;
        const bool sufficientExperience =
            applicant.getTotalExperienceMonths() >= minExperienceMonths_ &&
            applicant.getLastPositionMonths() >= minLastPositionMonths_;
        return suitableSex && suitableAge && suitableEducation && sufficientExperience;
    }
    // Читает запись о вакансии и возвращает заполненный объект.
    static VacancyEntry read(std::istream& input) {
        VacancyEntry entry;
        int sex = 0;
        int status = 0;
        std::string date;

        // В записи сначала идут сведения о вакансии, затем требования к кандидату.
        input >> entry.id_ >> std::quoted(entry.firmName_)
              >> entry.positionIndex_ >> entry.salaryRubles_ >> sex
              >> entry.minAge_ >> entry.maxAge_ >> entry.requiredEducationIndex_
              >> entry.minExperienceMonths_ >> entry.minLastPositionMonths_ >> date >> status;
        require(bool(input), "неполная запись о вакансии");

        const bool validAgeRange = entry.minAge_ >= 0 && entry.maxAge_ >= entry.minAge_;
        const bool validExperience = entry.minExperienceMonths_ >= 0 && entry.minLastPositionMonths_ >= 0;
        const bool validPosition = isValidCatalogIndex(
            entry.positionIndex_,
            Unemployed::getPositionCatalog().size()
        );
        const bool validEducation = isValidCatalogIndex(
            entry.requiredEducationIndex_,
            Unemployed::getEducationCatalog().size()
        );
        require(
            entry.id_ > 0 && !entry.firmName_.empty() && entry.salaryRubles_ >= 0 &&
                sex >= 0 && sex <= 2 && (status == 0 || status == 1) &&
                validAgeRange && validExperience && validPosition && validEducation,
                "некорректные сведения о вакансии");

        entry.requiredSex_ = static_cast<Sex>(sex);
        entry.openedOn_ = readDate(date);
        entry.status_ = static_cast<VacancyStatus>(status);

        return entry;
    }

    // Записывает сведения о вакансии в выходной поток.
    void save(std::ostream& output) const {
        output << "vacancy " << id_ << ' ' << std::quoted(firmName_) << ' ' << positionIndex_
               << ' ' << salaryRubles_ << ' ' << int(requiredSex_) << ' ' << minAge_ << ' '
               << maxAge_ << ' ' << requiredEducationIndex_ << ' ' << minExperienceMonths_
               << ' ' << minLastPositionMonths_ << ' ' << formatDate(openedOn_) << ' '
               << int(status_) << '\n';
    }

private:
    // Создаёт пустую запись для загрузки вакансии из файла.
    VacancyEntry() = default;

    int id_ = 0;
    std::string firmName_;
    int positionIndex_ = 0;
    int salaryRubles_ = 0;
    Sex requiredSex_ = Sex::Any;
    int minAge_ = 0;
    int maxAge_ = 0;
    int requiredEducationIndex_ = 0;
    int minExperienceMonths_ = 0;
    int minLastPositionMonths_ = 0;
    Date openedOn_;
    VacancyStatus status_ = VacancyStatus::Open;
};

// База вакансий. Закрытые записи сохраняются, а remove удаляет запись целиком.
class Vacancy {
public:
    // Добавляет новую вакансию в базу.
    void add(const VacancyEntry& entry) {
        require(!find(entry.getId()), "номер вакансии уже используется");
        entries_.push_back(entry);
    }
    // Ищет вакансию по её номеру.
    const VacancyEntry* find(int id) const {
        for (const VacancyEntry& entry : entries_) {
            if (entry.getId() == id) {
                return &entry;
            }
        }
        return nullptr;
    }
    // Удаляет вакансию из базы по её номеру.
    bool remove(int id) {
        for (std::size_t index = 0; index < entries_.size(); ++index) {
            if (entries_[index].getId() == id) {
                entries_.erase(entries_.begin() + index);
                return true;
            }
        }
        return false;
    }
    // Закрывает открытую вакансию по её номеру.
    bool close(int id) {
        for (VacancyEntry& entry : entries_) {
            if (entry.getId() == id && entry.isOpen()) {
                entry.setStatus(VacancyStatus::Closed);
                return true;
            }
        }
        return false;
    }
    // Возвращает список записей базы вакансий.
    const std::vector<VacancyEntry>& getEntries() const {
        return entries_;
    }
private:
    // Все вакансии в базе, включая закрытые.
    std::vector<VacancyEntry> entries_;
};

// Строка рейтинга востребованности специальностей.
struct ProfessionDemand {
    std::string name;
    int openVacancies = 0;
};

// Проверяет, больше ли открытых вакансий у первой специальности.
bool isMoreDemanded(const ProfessionDemand& first, const ProfessionDemand& second) {
    return first.openVacancies > second.openVacancies;
}

// Проверяет, меньше ли открытых вакансий у первой специальности.
bool isLessDemanded(const ProfessionDemand& first, const ProfessionDemand& second) {
    return first.openVacancies < second.openVacancies;
}

// Выводит специальности в порядке их востребованности.
void printRanking(std::ostream& output, const char* title,
                  std::vector<ProfessionDemand> ranking, bool mostDemandedFirst) {
    if (mostDemandedFirst) { // сначала наиболее востребованные true/false
        std::stable_sort(ranking.begin(), ranking.end(), isMoreDemanded);
    } else {
        std::stable_sort(ranking.begin(), ranking.end(), isLessDemanded);
    }

    output << '\n' << title << '\n';
    for (const ProfessionDemand& profession : ranking) {
        output << "  " << profession.name << " — " << profession.openVacancies << '\n';
    }
}

// Выводит список вакансий и срок, в течение которого каждая вакансия открыта.
void printVacancies(std::ostream& output, const char* title,
                    const std::vector<const VacancyEntry*>& vacancies, Date reportDate) {
    output << '\n' << title << '\n';

    if (vacancies.empty()) {
        output << "  нет таких вакансий\n";
        return;
    }

    for (const VacancyEntry* vacancy : vacancies) {
        const Date openedOn = vacancy->getOpenedOn();
        const int openDays = countDaysBetween(openedOn, reportDate);

        output << "  №" << vacancy->getId()
               << ", " << vacancy->getPositionName()
               << ", «" << vacancy->getFirmName() << "»"
               << ", открыта " << formatDate(openedOn)
               << " (" << openDays << " дн.)\n";
    }
}

// Биржа связывает карточки соискателей с вакансиями и применяет правила учёта.
class EmploymentExchange {
public:
    // Добавляет карточку соискателя в очередь по дате постановки на учёт.
    void registerApplicant(const Unemployed& applicant) {
        require(!findApplicant(applicant.getId()), "номер карточки соискателя уже используется");
        // Вставляем после всех более ранних карточек и карточек с той же датой.
        std::vector<Unemployed>::iterator position = applicants_.begin();
        // Пропускаем карточки с более ранней или такой же датой.
        while (position != applicants_.end() && position->getRegisteredOn() <= applicant.getRegisteredOn()) {
            ++position;
        }
        // Вставляем карточку перед первой записью с более поздней датой.
        applicants_.insert(position, applicant);
    }
    // Ищет карточку соискателя по её номеру.
    Unemployed* findApplicant(int id) {
        for (Unemployed& applicant : applicants_) {
            if (applicant.getId() == id) {
                return &applicant;
            }
        }
        return nullptr;
    }
    // Удаляет карточку соискателя по её номеру.
    bool removeApplicant(int id) {
        for (std::size_t index = 0; index < applicants_.size(); ++index) {
            if (applicants_[index].getId() == id) {
                applicants_.erase(applicants_.begin() + index);
                return true;
            }
        }
        return false;
    }
    // Снимает соискателя с учёта по номеру карточки.
    bool deregisterApplicant(int id) {
        Unemployed* applicant = findApplicant(id);
        if (!applicant || !applicant->isActive()) {
            return false;
        }
        applicant->deregister();
        return true;
    }
    // Регистрирует новую вакансию на бирже.
    void addVacancy(const VacancyEntry& entry) {
        vacancies_.add(entry);
    }
    // Ищет вакансию в базе по её номеру.
    const VacancyEntry* findVacancy(int id) const {
        return vacancies_.find(id);
    }
    // Удаляет вакансию и отменяет незавершённые направления на неё.
    bool removeVacancy(int id) {
        if (!vacancies_.remove(id)) {
            return false;
        }
        // Отменяем только незавершённые направления на удалённую вакансию.
        for (Unemployed& applicant : applicants_) {
            applicant.cancelReferral(id);
        }
        return true;
    }
    // Возвращает карточки соискателей для генерации операций.
    const std::vector<Unemployed>& getApplicants() const {
        return applicants_;
    }
    // Возвращает записи базы вакансий для генерации операций.
    const std::vector<VacancyEntry>& getVacancies() const {
        return vacancies_.getEntries();
    }
    // Выдаёт соискателю направление на вакансию, если выполнены условия.
    bool issueReferral(int applicantId, int vacancyId, Date on) {
        Unemployed* applicant = findApplicant(applicantId);
        const VacancyEntry* vacancy = findVacancy(vacancyId);

        if (!applicant || !vacancy) {
            return false;
        }
        if (!applicant->isActive() || !vacancy->isOpen()) {
            return false;
        }
        if (applicant->getRegisteredOn() > on || vacancy->getOpenedOn() > on) {
            return false;
        }
        // По одной вакансии у соискателя может быть одно направление в ожидании результата.
        if (!vacancy->isApplicantSuitable(*applicant) || applicant->findPendingReferral(vacancyId)) {
            return false;
        }
        applicant->addReferral(
            Referral(vacancyId, vacancy->getFirmName(), on, vacancy->getPositionIndex()));

        return true;
    }
    // Записывает отказ соискателя от вакансии и его причину.
    bool refuse(int applicantId, int vacancyId, const std::string& reason) {
        Unemployed* applicant = findApplicant(applicantId);
        if (!applicant) {
            return false;
        }
        Referral* referral = applicant->findPendingReferral(vacancyId);
        if (!referral || reason.empty()) {
            return false;
        }
        referral->setOutcome(ReferralOutcome::Refused, reason);
        return true;
    }
    // Оформляет трудоустройство, снимает соискателя с учёта и закрывает вакансию.
    bool hire(int applicantId, int vacancyId) {
        Unemployed* applicant = findApplicant(applicantId);
        if (!applicant || !applicant->isActive()) {
            return false;
        }
        Referral* referral = applicant->findPendingReferral(vacancyId);
        if (!referral || !vacancies_.close(vacancyId)) {
            return false;
        }
        // После закрытия вакансии засчитываем трудоустройство только выбранному соискателю.
        referral->setOutcome(ReferralOutcome::Hired);
        applicant->deregister();
        for (Unemployed& other : applicants_) {
            other.cancelReferral(vacancyId);
        }
        return true;
    }
    // Добавляет сохранённое направление в карточку соискателя.
    void restoreReferral(int applicantId, const Referral& referral) {
        Unemployed* applicant = findApplicant(applicantId);
        require(applicant && applicant->getRegisteredOn() <= referral.getIssuedOn(),
                "направление не связано с действительной карточкой соискателя");
        // Завершённые направления можно восстановить и после удаления вакансии.
        if (referral.isPending()) {
            const VacancyEntry* vacancy = findVacancy(referral.getVacancyId());
            require(applicant->isActive() && vacancy && vacancy->isOpen() &&
                    vacancy->getOpenedOn() <= referral.getIssuedOn() &&
                    !applicant->findPendingReferral(referral.getVacancyId()),
                    "направление без результата должно относиться к открытой вакансии");
        }
        applicant->addReferral(referral);
    }
    // Выводит рейтинги специальностей, списки вакантных мест и очередь на заданную дату.
    void printReports(Date reportDate, std::ostream& output) const {
        // Добавляем в рейтинг весь справочник, чтобы учесть специальности без вакансий.
        std::vector<ProfessionDemand> ranking;
        for (const std::string& name : Unemployed::getProfessionCatalog()) {
            ranking.push_back({name, 0});
        }

        std::vector<const VacancyEntry*> openVacancies;
        for (const VacancyEntry& vacancy : vacancies_.getEntries()) {
            if (!vacancy.isOpen() || vacancy.getOpenedOn() > reportDate) {
                continue;
            }
            const std::size_t professionIndex = Unemployed::getProfessionIndexForPosition(vacancy.getPositionIndex());
            ++ranking[professionIndex].openVacancies;
            openVacancies.push_back(&vacancy);
        }

        output << "\nОтчёты по состоянию на " << formatDate(reportDate) << '\n';
        printRanking(output, "Наиболее востребованные специальности", ranking, true);
        printRanking(output, "Наименее востребованные специальности", ranking, false);

        // Сначала показываем более старые вакансии. Одна запись может попасть в оба отчёта.
        std::stable_sort(openVacancies.begin(), openVacancies.end(), [](const VacancyEntry* first, const VacancyEntry* second) {
            return first->getOpenedOn() < second->getOpenedOn();
        });
        std::vector<const VacancyEntry*> olderThanWeek;
        std::vector<const VacancyEntry*> olderThanMonth;
        for (const VacancyEntry* vacancy : openVacancies) {
            const Date opened = vacancy->getOpenedOn();
            if (countDaysBetween(opened, reportDate) > 7) {
                olderThanWeek.push_back(vacancy);
            }
            if (reportDate > oneMonthAfter(opened)) {
                olderThanMonth.push_back(vacancy);
            }
        }
        printVacancies(output, "Вакансии, открытые более семи дней",
                                         olderThanWeek, reportDate);
        printVacancies(output, "Вакансии, открытые более календарного месяца",
                                         olderThanMonth, reportDate);

        output << "\nСоискатели на учёте\n";
        for (const Unemployed& applicant : applicants_) {
            if (applicant.isActive() && applicant.getRegisteredOn() <= reportDate) {
                output << "  №" << applicant.getId() << ' ' << applicant.getSurname()
                       << ", направлений: " << applicant.getReferrals().size() << '\n';
            }
        }
    }

    // Записывает карточки, вакансии и историю направлений в выходной поток.
    void save(std::ostream& output) const {
        for (const Unemployed& applicant : applicants_) {
            applicant.save(output);
        }
        for (const VacancyEntry& vacancy : vacancies_.getEntries()) {
            vacancy.save(output);
        }
        for (const Unemployed& applicant : applicants_) {
            for (const Referral& referral : applicant.getReferrals()) {
                output << "referral " << applicant.getId() << ' ';
                referral.save(output);
            }
        }
    }

private:
    std::vector<Unemployed> applicants_;
    Vacancy vacancies_;
};

// Загрузка исходного состояния и сохранение результатов.

// Читает следующую строку данных и возвращает false в конце файла.
// Пустые строки и комментарии с # пропускаем.
bool readNextRecord(std::istream& file, std::istringstream& record, std::size_t& lineNumber) {
    std::string line;
    while (std::getline(file, line)) {
        ++lineNumber;
        record.str(line);
        record.clear();
        record >> std::ws;
        if (!record.eof() && record.peek() != '#') {
            return true;
        }
    }

    require(!file.bad(), "ошибка чтения входного файла");
    return false;
}

// Создаёт сообщение об ошибке с именем файла и номером строки.
std::runtime_error recordError(const fs::path& path, std::size_t lineNumber,
                               const std::exception& error) {
    return std::runtime_error(path.string() + ':' + std::to_string(lineNumber) +
                              " — " + error.what());
}

// Проверяет, закончилась ли запись, допуская пробелы в конце.
bool isEndOfRecord(std::istream& record) {
    record >> std::ws;
    return record.eof();
}

// Загружает из файла соискателей, вакансии и историю направлений.
EmploymentExchange loadState(const fs::path& path) {
    EmploymentExchange exchange;
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть " + path.string());
    }
    std::size_t lineNumber = 0;
    std::istringstream record;

    while (readNextRecord(file, record, lineNumber)) {
        try {
            std::string kind;
            record >> kind;
            if (kind == "applicant") {
                exchange.registerApplicant(Unemployed::read(record));
            } else if (kind == "vacancy") {
                exchange.addVacancy(VacancyEntry::read(record));
            } else if (kind == "referral") {
                // Направление читается после записей, на которые оно ссылается.
                int applicantId = 0;
                require(bool(record >> applicantId), "В записи о направлении нужен номер соискателя");
                exchange.restoreReferral(applicantId, Referral::read(record));
            } else {
                throw std::runtime_error("Неизвестный тип записи: " + kind);
            }
            require(isEndOfRecord(record), "Лишние данные в конце записи");
        } catch (const std::exception& error) {
            throw recordError(path, lineNumber, error);
        }
    }
    return exchange;
}

// Сохраняет итоговое состояние биржи в файл.
void saveState(const EmploymentExchange& exchange, const fs::path& path) {
    // Сначала создаём новый файл рядом с результатом, затем заменяем результат одной операцией.
    // Уникальная папка не даёт одновременно запущенным экземплярам смешать данные.
    const long long timestamp = std::chrono::steady_clock::now().time_since_epoch().count();
    fs::path staging = path;
    staging += ".tmp-" + std::to_string(timestamp);
    require(fs::create_directory(staging), "Не удалось подготовить временную папку для сохранения");

    const fs::path temporaryFile = staging / "state.txt";
    try {
        std::ofstream file(temporaryFile);
        require(bool(file), "Не удалось открыть файл результатов");
        file << "# Состояние биржи труда. Направления следуют за карточками и вакансиями.\n";
        exchange.save(file);
        file.close();
        require(bool(file), "Не удалось записать результаты");
        fs::rename(temporaryFile, path);
    } catch (...) {
        std::error_code ignored;
        fs::remove(temporaryFile, ignored);
        fs::remove(staging, ignored);
        throw;
    }
    std::error_code ignored;
    fs::remove(staging, ignored);
}

// Симуляция рабочих дней по расписанию.

// Модельное время хранится в секундах от начала календарных суток.
constexpr int openingTime = 9 * 60 * 60;
constexpr int closingTime = 18 * 60 * 60;

// Читает время операции и возвращает число секунд от начала суток.
int readTime(const std::string& text) {
    require(
        text.size() == 8 && text[2] == ':' && text[5] == ':',
        "время должно быть в формате ЧЧ:ММ:СС"
    );

    const int hour = readDigits(text.substr(0, 2));
    const int minute = readDigits(text.substr(3, 2));
    const int second = readDigits(text.substr(6, 2));

    require(
        hour < 24 && minute < 60 && second < 60,
        "некорректное время операции"
    );

    const int seconds = hour * 3600 + minute * 60 + second;
    require(seconds >= openingTime && seconds < closingTime, "операция указана вне рабочего дня");
    return seconds;
}

struct Event {
    Date day;
    int secondOfDay;
    std::string action;
    std::size_t sourceLine;
};

// Загружает сценарий и возвращает события в порядке их выполнения.
std::vector<Event> loadScenario(const fs::path& path) {
    std::vector<Event> events;
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("Не удалось открыть " + path.string());
    }
    std::size_t lineNumber = 0;
    std::istringstream record;

    while (readNextRecord(file, record, lineNumber)) {
        try {
            std::string day;
            std::string time;
            std::string action;
            require(bool(record >> day >> time), "В записи о событии нужны дата и время");
            std::getline(record >> std::ws, action);
            require(!action.empty(), "В записи о событии нужна операция");
            events.push_back({readDate(day), readTime(time),
                              action, lineNumber});
        } catch (const std::exception& error) {
            throw recordError(path, lineNumber, error);
        }
    }
    require(!events.empty(), "Сценарий должен содержать хотя бы одно событие");

    // События, назначенные на одну секунду, выполняются в порядке строк файла.
    std::stable_sort(events.begin(), events.end(), [](const Event& first, const Event& second) {
        if (first.day != second.day) {
            return first.day < second.day;
        }
        return first.secondOfDay < second.secondOfDay;
    });
    return events;
}

// Формирует описание соискателя для чека.
std::string applicantLabel(const Unemployed* applicant, int id) {
    const std::string number = std::to_string(id);
    return applicant ? applicant->getSurname() + " (карточка №" + number + ')' :
                       "соискатель №" + number;
}

// Формирует описание вакансии для чека.
std::string vacancyLabel(const VacancyEntry* vacancy, int id) {
    std::string label = "вакансия №" + std::to_string(id);
    if (vacancy) {
        label += " «" + vacancy->getPositionName() + "» в фирме «" + vacancy->getFirmName() + "»";
    }
    return label;
}

// Выполняет одну операцию биржи и возвращает текст для чека.
std::string executeEvent(EmploymentExchange& exchange, Date today, std::istream& input) {
    std::string operation;
    input >> operation;

    // Новая карточка и новая вакансия записаны в сценарии целиком.
    if (operation == "register") {
        const Unemployed card = Unemployed::read(input);
        require(card.isActive() && card.getRegisteredOn() == today,
                "Карточка должна быть активной и датированной днём регистрации");
        const std::string name = applicantLabel(&card, card.getId());
        const std::string position = card.getDesiredPositionName();
        exchange.registerApplicant(card);
        return "Постановка на учёт — " + name + ", желаемая должность «" + position + "»";
    }
    if (operation == "add_vacancy") {
        const VacancyEntry vacancy = VacancyEntry::read(input);
        require(vacancy.isOpen() && vacancy.getOpenedOn() == today,
                "Вакансия должна быть открытой и датированной днём регистрации");
        const std::string description = vacancyLabel(&vacancy, vacancy.getId());
        exchange.addVacancy(vacancy);
        return "Регистрация вакансии — " + description;
    }

    // Для действий с существующими записями сценарий передаёт их номера.
    int id = 0;
    require(bool(input >> id), "Для операции нужен номер записи");
    if (operation == "remove_vacancy") {
        const std::string description = vacancyLabel(exchange.findVacancy(id), id);
        const bool removed = exchange.removeVacancy(id);
        return (removed ? "Удаление записи — " : "Вакансия не найдена — ") + description;
    }
    const std::string applicant = applicantLabel(exchange.findApplicant(id), id);
    if (operation == "remove_applicant") {
        const bool removed = exchange.removeApplicant(id);
        return (removed ? "Удаление карточки — " : "Карточка не найдена — ") + applicant;
    }
    if (operation == "deregister") {
        const bool deregistered = exchange.deregisterApplicant(id);
        return (deregistered ? "Снятие с учёта — " : "Снятие с учёта не выполнено — ") + applicant;
    }

    int vacancyId = 0;
    require(bool(input >> vacancyId), "Для операции нужен номер вакансии");
    const std::string details = applicant + ", " + vacancyLabel(exchange.findVacancy(vacancyId), vacancyId);
    if (operation == "refer") {
        const bool issued = exchange.issueReferral(id, vacancyId, today);
        return (issued ? "Выдача направления — " : "Направление не выдано — ") + details;
    }
    if (operation == "refuse") {
        std::string reason;
        require(bool(input >> std::quoted(reason)) && !reason.empty(), "Нужна причина отказа");
        if (exchange.refuse(id, vacancyId, reason)) {
            return "Отказ от вакансии — " + details + ". Причина: " + reason;
        }
        return "Отказ не зарегистрирован — " + details;
    }
    if (operation == "hire") {
        if (exchange.hire(id, vacancyId)) {
            return "Трудоустройство — " + details + ". Соискатель снят с учёта, вакансия закрыта";
        }
        return "Трудоустройство не зарегистрировано — " + details;
    }
    throw std::runtime_error("Неизвестная операция: " + operation);
}
// Выводит чек с датой, временем и результатом операции.
void printReceipt(Date day, int time, const std::string& operation) {
    std::cout << formatDate(day) << ' ' << std::setfill('0') << std::setw(2) << time / 3600
              << ':' << std::setw(2) << time / 60 % 60 << ':' << std::setw(2) << time % 60
              << std::setfill(' ') << " | " << operation << '\n';
}
// Выполняет событие из расписания и печатает чек.
void runEvent(EmploymentExchange& exchange, const Event& event, const fs::path& source) {
    std::istringstream action(event.action);
    try {
        const std::string receipt = executeEvent(exchange, event.day, action);
        require(isEndOfRecord(action), "Лишние данные в конце операции");
        printReceipt(event.day, event.secondOfDay, receipt);
    } catch (const std::exception& error) {
        throw recordError(source, event.sourceLine, error);
    }
}
// Моделирует рабочие дни биржи по расписанию.
void runScenario(EmploymentExchange& exchange, const std::vector<Event>& events,
                        const fs::path& source) {
    std::size_t next = 0;
    while (next < events.size()) {
        const Date day = events[next].day;
        printReceipt(day, openingTime, "Открытие биржи труда");
        // За одну модельную секунду может произойти несколько событий.
        // Секунды без операций проходят без вывода чеков.
        for (int second = openingTime; second < closingTime; ++second) {
            while (next < events.size() && events[next].day == day &&
                   events[next].secondOfDay == second) {
                runEvent(exchange, events[next], source);
                ++next;
            }
        }
        printReceipt(day, closingTime, "Закрытие биржи труда");
    }
}

// Возвращает случайное целое число от min до max включительно.
int randomNumber(std::mt19937& generator, int min, int max) {
    std::uniform_int_distribution<int> distribution(min, max);
    return distribution(generator);
}

// Возвращает случайный индекс непустого списка.
std::size_t randomIndex(std::mt19937& generator, std::size_t size) {
    std::uniform_int_distribution<std::size_t> distribution(0, size - 1);
    return distribution(generator);
}

// Формирует операцию постановки на учёт со случайными данными соискателя.
std::string generateApplicantAction(std::mt19937& generator, int id, Date day) {
    const std::array<std::string, 8> surnames{
        "Бондаренко", "Бойко", "Гринь", "Дорошенко", "Ким", "Кравченко",
        "Сидоренко", "Шевченко"
    };
    const int age = randomNumber(generator, 20, 60);
    const int position = randomNumber(generator, 0, positionCount - 1);
    const int education = static_cast<int>(
        randomIndex(generator, Unemployed::getEducationCatalog().size()));
    const int totalExperience = randomNumber(generator, 0, std::min(240, (age - 18) * 12));
    const int lastPositionMonths = randomNumber(generator, 0, std::min(72, totalExperience));
    const int salary = randomNumber(generator, 45, 95) * 1000;

    std::ostringstream action;
    action << "register " << id << ' ' << std::quoted(surnames[randomIndex(generator, surnames.size())])
           << ' ' << randomNumber(generator, 1, 2) << ' ' << age << ' ' << education
           << ' ' << Unemployed::getProfessionIndexForPosition(position) << ' ' << position
           << ' ' << lastPositionMonths << ' ' << totalExperience << ' ' << formatDate(day)
           << ' ' << salary << ' ' << position << " 0";
    return action.str();
}

// Формирует случайные данные новой вакансии в формате входной записи.
std::string generateVacancyRecord(std::mt19937& generator, int id, Date day) {
    const std::array<std::string, 6> firms{
        "Механика", "Ремсервис", "Промтех", "Спектр", "Энергия", "Вектор"
    };
    const int position = randomNumber(generator, 0, positionCount - 1);
    const int education = static_cast<int>(
        randomIndex(generator, Unemployed::getEducationCatalog().size()));
    const int salary = randomNumber(generator, 45, 100) * 1000;
    const int totalExperience = randomNumber(generator, 0, 48);
    const int lastPositionMonths = randomNumber(generator, 0, std::min(12, totalExperience));

    std::ostringstream record;
    record << id << ' ' << std::quoted(firms[randomIndex(generator, firms.size())])
           << ' ' << position << ' ' << salary << " 0 18 65 " << education
           << ' ' << totalExperience << ' ' << lastPositionMonths << ' ' << formatDate(day) << " 0";
    return record.str();
}

struct ReferralTarget {
    int applicantId;
    int vacancyId;
};

// Выбирает соискателя и подходящую ему вакансию для выдачи направления.
std::string generateReferralAction(const EmploymentExchange& exchange, std::mt19937& generator) {
    std::vector<ReferralTarget> targets;
    for (const Unemployed& applicant : exchange.getApplicants()) {
        if (!applicant.isActive()) {
            continue;
        }
        for (const VacancyEntry& vacancy : exchange.getVacancies()) {
            if (!vacancy.isOpen() || vacancy.getPositionName() != applicant.getDesiredPositionName() ||
                !vacancy.isApplicantSuitable(applicant)) {
                continue;
            }

            const int vacancyId = vacancy.getId();
            const std::vector<Referral>& referrals = applicant.getReferrals();
            const bool alreadyPending = std::any_of(
                referrals.begin(), referrals.end(), [vacancyId](const Referral& referral) {
                    return referral.isPending() && referral.getVacancyId() == vacancyId;
                });
            if (!alreadyPending) {
                targets.push_back({applicant.getId(), vacancyId});
            }
        }
    }

    if (targets.empty()) {
        return "";
    }
    const ReferralTarget target = targets[randomIndex(generator, targets.size())];
    return "refer " + std::to_string(target.applicantId) + ' ' + std::to_string(target.vacancyId);
}

// Выбирает незавершённое направление и определяет его результат.
std::string generateOutcomeAction(const EmploymentExchange& exchange, std::mt19937& generator) {
    std::vector<ReferralTarget> targets;
    for (const Unemployed& applicant : exchange.getApplicants()) {
        for (const Referral& referral : applicant.getReferrals()) {
            if (referral.isPending()) {
                targets.push_back({applicant.getId(), referral.getVacancyId()});
            }
        }
    }

    if (targets.empty()) {
        return "";
    }
    const ReferralTarget target = targets[randomIndex(generator, targets.size())];
    const std::string ids = std::to_string(target.applicantId) + ' ' + std::to_string(target.vacancyId);
    if (randomNumber(generator, 1, 100) <= 65) {
        return "hire " + ids;
    }

    const std::array<std::string, 3> reasons{
        "Не подошли условия работы", "Соискатель выбрал другое предложение",
        "Соискатель изменил планы"
    };
    std::ostringstream action;
    action << "refuse " << ids << ' ' << std::quoted(reasons[randomIndex(generator, reasons.size())]);
    return action.str();
}

// Выбирает действующую запись для удаления или снятия с учёта.
std::string generateRemovalAction(const EmploymentExchange& exchange, std::mt19937& generator) {
    std::vector<std::string> actions;
    for (const Unemployed& applicant : exchange.getApplicants()) {
        if (applicant.isActive()) {
            const std::string id = std::to_string(applicant.getId());
            actions.push_back("deregister " + id);
            if (applicant.getReferrals().empty()) {
                actions.push_back("remove_applicant " + id);
            }
        }
    }
    for (const VacancyEntry& vacancy : exchange.getVacancies()) {
        if (vacancy.isOpen()) {
            actions.push_back("remove_vacancy " + std::to_string(vacancy.getId()));
        }
    }
    if (actions.empty()) {
        return "";
    }
    return actions[randomIndex(generator, actions.size())];
}

// Генерирует операцию с учётом текущего состояния биржи.
std::string generateAction(const EmploymentExchange& exchange, std::mt19937& generator,
                           Date day, int& nextApplicantId, int& nextVacancyId) {
    const int choice = randomNumber(generator, 1, 100);
    std::string action;
    if (choice >= 49 && choice <= 77) {
        action = generateReferralAction(exchange, generator);
    } else if (choice >= 78 && choice <= 96) {
        action = generateOutcomeAction(exchange, generator);
    } else if (choice > 96) {
        action = generateRemovalAction(exchange, generator);
    }
    if (!action.empty()) {
        return action;
    }

    // Если подходящих записей для выбранной операции нет, принимаем новую карточку или вакансию.
    const int arrival = choice <= 48 ? choice : randomNumber(generator, 1, 48);
    if (arrival <= 24) {
        return generateApplicantAction(generator, nextApplicantId++, day);
    }
    return "add_vacancy " + generateVacancyRecord(generator, nextVacancyId++, day);
}

// Моделирует 30 рабочих дней со случайным числом операций в случайные секунды.
Date runRandomSimulation(EmploymentExchange& exchange) {
    using namespace std::chrono;
    std::mt19937 generator{std::random_device{}()};
    const sys_days firstDay{year{2026} / November / 1};
    const int dayCount = 30;
    int nextApplicantId = 1;
    int nextVacancyId = 201;

    // На момент открытия биржи в базе уже есть вакансии из предыдущих недель.
    // Это позволяет показать отчёт по вакансиям, открытым более календарного месяца.
    for (int index = 0; index < 5; ++index) {
        const Date openedOn{firstDay - days{randomNumber(generator, 14, 45)}};
        std::istringstream record(generateVacancyRecord(generator, nextVacancyId++, openedOn));
        exchange.addVacancy(VacancyEntry::read(record));
    }

    std::cout << "Автоматическая симуляция работы биржи за " << dayCount << " дней\n";
    for (int dayIndex = 0; dayIndex < dayCount; ++dayIndex) {
        const Date day{firstDay + days{dayIndex}};
        const int eventCount = randomNumber(generator, 6, 12);
        std::vector<int> eventTimes;
        for (int event = 0; event < eventCount; ++event) {
            eventTimes.push_back(randomNumber(generator, openingTime + 1, closingTime - 1));
        }
        std::sort(eventTimes.begin(), eventTimes.end());

        std::cout << "\nДень " << dayIndex + 1 << " из " << dayCount
                  << " — " << formatDate(day) << '\n';
        printReceipt(day, openingTime, "Открытие биржи труда");
        std::size_t nextEvent = 0;
        for (int second = openingTime; second < closingTime; ++second) {
            while (nextEvent < eventTimes.size() && eventTimes[nextEvent] == second) {
                const std::string action = generateAction(exchange, generator, day,
                                                          nextApplicantId, nextVacancyId);
                std::istringstream input(action);
                printReceipt(day, second, executeEvent(exchange, day, input));
                ++nextEvent;
            }
        }
        printReceipt(day, closingTime, "Закрытие биржи труда");
    }

    return Date{firstDay + days{dayCount - 1}};
}

// Запускает симуляцию, выводит отчёты и сохраняет результаты.
int main(int argc, char* argv[]) {
    try {
        require(
            argc == 1 || argc == 4,
            "неправильно переданы аргументы запуска, пример: ./employment_exchange [исходные_данные сценарий файл_результатов]"
        );

        EmploymentExchange exchange;
        fs::path resultPath = "result.txt";
        Date reportDate;

        if (argc == 1) {
            reportDate = runRandomSimulation(exchange);
        } else {
            // Аргументы позволяют повторить проверочный запуск с готовым сценарием.
            const fs::path initialPath = argv[1];
            const fs::path scenarioPath = argv[2];
            resultPath = argv[3];

            // Приводим путь к единому виду. Например, ./result.txt и result.txt
            // будут считаться одним путём, даже если файл ещё не создан.
            const fs::path outputPath = fs::weakly_canonical(resultPath);

            // Защищаем исходные данные и сценарий от перезаписи результатами.
            require(
                outputPath != fs::weakly_canonical(initialPath) &&
                outputPath != fs::weakly_canonical(scenarioPath),
                "для результатов нужен отдельный файл"
            );

            exchange = loadState(initialPath);
            const std::vector<Event> events = loadScenario(scenarioPath);
            runScenario(exchange, events, scenarioPath);
            reportDate = events.back().day;
        }

        // После последнего рабочего дня печатаем отчёты и сохраняем базу.
        exchange.printReports(reportDate, std::cout);
        saveState(exchange, resultPath);
        std::cout << "\nИтоговые данные сохранены в " << resultPath.string() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}

// clang++ -std=c++20 main.cpp -o employment_exchange && ./employment_exchange
