#include "mealscontainerwidget.h"
#include "nutritiondiary.h"
#include "dishmodel.h"
#include "meal.h"
#include "mealwidget.h"
#include <QVBoxLayout>
#include <QPushButton>
#include <QInputDialog>
#include <QDebug>

MealsContainerWidget::MealsContainerWidget(NutritionDiary *diary, QWidget *parent)
    : QWidget(parent)
    , m_diary(diary)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    // Контейнер для самих виджетов приемов пищи
    m_mealsLayout = new QVBoxLayout();
    mainLayout->addLayout(m_mealsLayout);

    // Кнопка добавления
    QPushButton *addMealBtn = new QPushButton("+ Добавить приём пищи", this);
    connect(addMealBtn, &QPushButton::clicked, this, &MealsContainerWidget::onAddMealClicked);
    mainLayout->addWidget(addMealBtn);

    // Подписываемся на сигналы модели
    connect(m_diary, &NutritionDiary::mealAdded, this, &MealsContainerWidget::onMealAdded);
    connect(m_diary, &NutritionDiary::mealRemoved, this, &MealsContainerWidget::onMealRemoved);

    // Добавляем уже существующие приемы пищи (если они есть)
    for (Meal *meal : m_diary->meals()) {
        onMealAdded(meal);
    }
}

void MealsContainerWidget::onAddMealClicked()
{
    bool ok = false;
    QString name = QInputDialog::getText(this, "Новый приём пищи", "Название:",
                                         QLineEdit::Normal,
                                         QString("Приём пищи %1").arg(m_diary->mealCount() + 1), &ok);
    if (ok && !name.isEmpty()) {
        qDebug() << "[LOG] Пользователь создал новый приём пищи:" << name;
        m_diary->addMeal(name);
    }
}

void MealsContainerWidget::onMealAdded(Meal *meal)
{
    MealWidget *w = new MealWidget(meal, this);
    connect(w, &MealWidget::deleteMealRequested, this, &MealsContainerWidget::onDeleteMealRequested);

    DishModel *model = meal->model();

    // rowsInserted(parent, first, last) — сигнатура сигнала QAbstractItemModel
    connect(model, &QAbstractItemModel::rowsInserted, this,
            [meal, model](const QModelIndex &parent, int first, int last) {
                Q_UNUSED(parent);
                for (int i = first; i <= last; ++i) {
                    QModelIndex idx = model->index(i, 0);
                    QString name = model->data(idx, DishModel::NameRole).toString();
                    double cal   = model->data(idx, DishModel::CaloriesRole).toDouble();
                    qDebug() << "[LOG] Добавлено блюдо:" << name << "(" << cal << "ккал) в" << meal->name();
                }
            });

    connect(model, &QAbstractItemModel::rowsRemoved, this,
            [meal](const QModelIndex &parent, int first, int last) {
                Q_UNUSED(parent); Q_UNUSED(last);
                qDebug() << "[LOG] Удалено блюдо из" << meal->name() << "(строка:" << first << ")";
            });

    connect(model, &QAbstractItemModel::modelReset, this,
            [meal]() {
                qDebug() << "[LOG] Очищен приём пищи:" << meal->name();
            });

    m_mealWidgets.append(w);
    m_mealsLayout->addWidget(w);
}

void MealsContainerWidget::onMealRemoved(Meal *meal)
{
    for (int i = 0; i < m_mealWidgets.size(); ++i) {
        if (m_mealWidgets[i]->meal() == meal) {
            MealWidget *w = m_mealWidgets.takeAt(i);
            w->deleteLater();
            break;
        }
    }
}

void MealsContainerWidget::onDeleteMealRequested(MealWidget *widget)
{
    Meal *meal = widget->meal();
    qDebug() << "[LOG] Пользователь удалил приём пищи:" << meal->name();
    m_diary->removeMeal(meal); // Модель сама вызовет сигнал mealRemoved, и мы удалим виджет
}

void MealsContainerWidget::setDiary(NutritionDiary *newDiary)
{
    if (m_diary.data() == newDiary) return;

    // Отключаемся от СТАРОГО дневника, только если он ещё жив
    // (QPointer сам станет nullptr, если дневник уже удалён через clear()).
    if (m_diary) {
        disconnect(m_diary.data(), nullptr, this, nullptr);
    }

    // Очищаем старый интерфейс
    for (MealWidget *w : m_mealWidgets) {
        m_mealsLayout->removeWidget(w);
        w->deleteLater();
    }
    m_mealWidgets.clear();

    m_diary = newDiary;
    if (!m_diary) return;

    connect(m_diary.data(), &NutritionDiary::mealAdded, this, &MealsContainerWidget::onMealAdded);
    connect(m_diary.data(), &NutritionDiary::mealRemoved, this, &MealsContainerWidget::onMealRemoved);

    for (Meal *meal : m_diary->meals()) {
        onMealAdded(meal);
    }
}
