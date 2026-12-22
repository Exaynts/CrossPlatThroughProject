#include "mainwindow.h"
#include "normwidget.h"
#include "diarysummarywidget.h"
#include "mealscontainerwidget.h"
#include "diarystorage.h"
#include "diarydatabase.h"
#include "diarymanager.h"
#include "dateselectorwidget.h"
#include "networkdiscovery.h"
#include "exportimport.h"

#include <QDebug>
#include <QWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QGroupBox>
#include <QLabel>
#include <QPushButton>
#include <QMessageBox>
#include <QScrollArea>
#include <QCloseEvent>
#include <QFileInfo>
#include <QTimer>
#include <QTime>
#include <QInputDialog>
#include <QDate>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QGraphicsOpacityEffect>
#include <QHostAddress>
#include <QStandardPaths>
#include <QFileDialog>

#define USE_SQLITE 1


MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_diaryManager(new DiaryManager(this))
    , m_settingsAnimation(nullptr)
    , m_totalAnimation(nullptr)
    , m_displayedTotal(0.0)
    , m_networkManager(new NetworkManager(this))
    , m_networkDiscovery(new NetworkDiscovery(this))
    , m_menuBar(nullptr)
    , m_saveAction(nullptr)
    , m_addMealAction(nullptr)
    , m_deleteMealAction(nullptr)
    , m_clearDayAction(nullptr)
    , m_settingsAction(nullptr)
    , m_loadCatalogAction(nullptr)
    , m_discoverAction(nullptr)
    , m_statusBar(nullptr)
    , m_dateLabel(nullptr)
    , m_totalLabel(nullptr)
    , m_saveStatusLabel(nullptr)
{
#if USE_SQLITE
    DiaryDatabase::migrateFromJsonIfEmpty(*m_diaryManager);
    DiaryDatabase::load(*m_diaryManager);
    qDebug() << "[INIT] Загружено из SQLite";
#else
    DiaryStorage::load(*m_diaryManager);
    qDebug() << "[INIT] Загружено из JSON";
#endif

    m_currentDiary = m_diaryManager->getDiary(QDate::currentDate());

    setupUi();
    setupMenuBar();      // ← обязательно
    setupStatusBar();    // ← обязательно

    connect(m_networkManager, &NetworkManager::catalogLoaded, this, &MainWindow::onCatalogLoaded);
    connect(m_networkManager, &NetworkManager::loadError, this, &MainWindow::onNetworkError);
    connect(m_networkDiscovery, &NetworkDiscovery::deviceFound, this, &MainWindow::onDeviceFound);

    connect(m_currentDiary, &NutritionDiary::dailyTotalChanged, this, &MainWindow::onDailyTotalChanged);
    connect(m_currentDiary, &NutritionDiary::normStatusChanged, this, &MainWindow::onNormStatusChanged);

    onDailyTotalChanged(m_currentDiary->dailyTotal());
    onNormStatusChanged(m_currentDiary->normStatus(), m_currentDiary->dailyTotal());

    m_autoSaveTimer = new QTimer(this);
    m_autoSaveTimer->setInterval(60000);
    connect(m_autoSaveTimer, &QTimer::timeout, this, [this] {
#if USE_SQLITE
        if (DiaryDatabase::save(*m_diaryManager)) {
            qDebug() << "[AUTO-SAVE] SQLite" << QTime::currentTime().toString("hh:mm:ss");
            if (m_saveStatusLabel)
                m_saveStatusLabel->setText(tr("Сохранено в ") + QTime::currentTime().toString("HH:mm"));
        }
#else
        if (DiaryStorage::save(*m_diaryManager)) {
            qDebug() << "[AUTO-SAVE] JSON" << QTime::currentTime().toString("hh:mm:ss");
            if (m_saveStatusLabel)
                m_saveStatusLabel->setText(tr("Сохранено в ") + QTime::currentTime().toString("HH:mm"));
        }
#endif
    });
    m_autoSaveTimer->start();
    m_dateSelector->setHighlightedDates(m_diaryManager->datesWithRecords());

    qDebug() << "[INIT] Окно создано. Текущая дата:" << QDate::currentDate().toString("dd-MM-yyyy");
}

MainWindow::~MainWindow()
{
    qDebug() << "[DESTROY] MainWindow";
}

void MainWindow::setupUi()
{
    setWindowTitle("Дневник питания");
    resize(600, 800);

    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    // Главный вертикальный Layout
    QVBoxLayout *mainLayout = new QVBoxLayout(central);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    // ВЕРХНЯЯ ПАНЕЛЬ
    QHBoxLayout *headerLayout = new QHBoxLayout();

    QLabel *title = new QLabel("Мой дневник питания", central);
    QFont f = title->font();
    f.setBold(true);
    f.setPointSize(16);
    title->setFont(f);
    headerLayout->addWidget(title);
    headerLayout->addStretch(); // Отодвигаем селектор даты вправо

    // Селектор даты
    m_dateSelector = new DateSelectorWidget(central);
    m_dateSelector->setDate(QDate::currentDate());
    // Подключаем сигнал смены даты (слот onDateChanged мы напишем отдельно)
    connect(m_dateSelector, &DateSelectorWidget::dateChanged, this, &MainWindow::onDateChanged);
    headerLayout->addWidget(m_dateSelector);

    mainLayout->addLayout(headerLayout);

    // ПАНЕЛЬ ДЕЙСТВИЙ (Кнопки)
    QHBoxLayout *actionLayout = new QHBoxLayout();

    QPushButton *addBtn = new QPushButton("Добавить", central);
    QPushButton *deleteBtn = new QPushButton("Удалить", central);
    m_saveBtn = new QPushButton("Сохранить", central);
    m_settingsBtn = new QPushButton("Настройки", central);

    actionLayout->addWidget(addBtn);
    actionLayout->addWidget(deleteBtn);
    actionLayout->addStretch(); // Прижимаем "Сохранить" и "Настройки" вправо
    actionLayout->addWidget(m_saveBtn);
    actionLayout->addWidget(m_settingsBtn);

    // СЕТЕВЫЕ КНОПКИ
    m_loadCatalogBtn = new QPushButton("📥 Загрузить справочник", central);
    m_discoverBtn = new QPushButton("🔍 Найти устройства", central);

    actionLayout->addStretch();
    actionLayout->addWidget(m_loadCatalogBtn);
    actionLayout->addWidget(m_discoverBtn);

    connect(m_loadCatalogBtn, &QPushButton::clicked, this, &MainWindow::onLoadCatalogClicked);
    connect(m_discoverBtn, &QPushButton::clicked, this, &MainWindow::onDiscoverDevicesClicked);

    mainLayout->addLayout(actionLayout);

    // ФОРМА НАСТРОЕК (Скрываемая)
    m_settingsGroup = new QGroupBox("Настройки профиля", central);
    m_settingsForm = new QFormLayout(m_settingsGroup);

    m_userNameEdit = new QLineEdit(m_settingsGroup);
    m_userNameEdit->setPlaceholderText("Введите ваше имя");
    m_userNameEdit->setText(m_diaryManager->userName());
    m_userNameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_settingsForm->addRow("Имя пользователя:", m_userNameEdit);

    // Нормы калорий (сохраняем указатель m_normWidget в классе!)
    m_normWidget = new NormWidget(static_cast<int>(m_currentDiary->minNorm()),
                                  static_cast<int>(m_currentDiary->maxNorm()), central);
    m_settingsForm->addRow("Нормы калорий:", m_normWidget);

    // Связываем нормы с ТЕКУЩИМ дневником
    connect(m_normWidget, &NormWidget::minNormChanged, m_currentDiary, &NutritionDiary::setMinNorm);
    connect(m_normWidget, &NormWidget::maxNormChanged, m_currentDiary, &NutritionDiary::setMaxNorm);
    connect(m_userNameEdit, &QLineEdit::textChanged, m_diaryManager, &DiaryManager::setUserName);

    mainLayout->addWidget(m_settingsGroup);
    m_settingsGroup->setVisible(false); // По умолчанию скрыто

    // КОНТЕЙНЕР ПРИЕМОВ ПИЩИ (Скроллируемая область)
    QScrollArea *scroll = new QScrollArea(central);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);

    m_mealsWidget = new MealsContainerWidget(m_currentDiary, scroll);
    scroll->setWidget(m_mealsWidget);
    // Даем скроллу политику Expanding, чтобы он забирал все свободное место по вертикали
    scroll->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    mainLayout->addWidget(scroll);

    // ПАНЕЛЬ ИТОГОВ (Под списком блюд)
    m_summaryWidget = new DiarySummaryWidget(central);
    mainLayout->addWidget(m_summaryWidget);

    // ПОДКЛЮЧЕНИЕ КНОПОК
    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddMealClicked);
    connect(deleteBtn, &QPushButton::clicked, this, &MainWindow::onDeleteClicked);
    connect(m_saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveClicked);
    connect(m_settingsBtn, &QPushButton::clicked, this, &MainWindow::onSettingsToggled);
}

void MainWindow::setupMenuBar()
{
    m_menuBar = menuBar();

    // ═══════════════════════════════════════════════════════════════
    // ФАЙЛ
    // ═══════════════════════════════════════════════════════════════
    QMenu *fileMenu = m_menuBar->addMenu(tr("Файл"));

    m_saveAction = fileMenu->addAction(tr("Сохранить"), this, &MainWindow::onSaveClicked);
    m_saveAction->setShortcut(QKeySequence::Save);
    m_saveAction->setShortcutContext(Qt::ApplicationShortcut);
    m_saveAction->setToolTip(tr("Сохранить данные в базу (Ctrl+S)"));

    fileMenu->addSeparator();

    fileMenu->addAction(tr("Экспорт в JSON..."), this, &MainWindow::onExportJsonClicked);
    fileMenu->addAction(tr("Экспорт в XML..."), this, &MainWindow::onExportXmlClicked);

    fileMenu->addSeparator();

    fileMenu->addAction(tr("Импорт из JSON..."), this, &MainWindow::onImportJsonClicked);
    fileMenu->addAction(tr("Импорт из XML..."), this, &MainWindow::onImportXmlClicked);

    fileMenu->addSeparator();

    QAction *quitAction = fileMenu->addAction(tr("Выход"), this, &QWidget::close);
    quitAction->setShortcut(QKeySequence::Quit);
    quitAction->setShortcutContext(Qt::ApplicationShortcut);

    // ═══════════════════════════════════════════════════════════════
    // ПРАВКА
    // ═══════════════════════════════════════════════════════════════
    QMenu *editMenu = m_menuBar->addMenu(tr("Правка"));

    m_addMealAction = editMenu->addAction(tr("Добавить приём пищи"), this, &MainWindow::onAddMealClicked);
    m_addMealAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+N")));
    m_addMealAction->setShortcutContext(Qt::ApplicationShortcut);
    m_addMealAction->setToolTip(tr("Создать новый приём пищи (Ctrl+N)"));

    m_deleteMealAction = editMenu->addAction(tr("Удалить приём пищи"), this, &MainWindow::onDeleteClicked);
    m_deleteMealAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+D")));
    m_deleteMealAction->setShortcutContext(Qt::ApplicationShortcut);
    m_deleteMealAction->setToolTip(tr("Удалить выбранный приём пищи (Ctrl+D)"));

    editMenu->addSeparator();

    m_clearDayAction = editMenu->addAction(tr("Очистить день"), this, &MainWindow::onClearDayClicked);
    m_clearDayAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+Shift+Del")));
    m_clearDayAction->setShortcutContext(Qt::ApplicationShortcut);
    m_clearDayAction->setToolTip(tr("Удалить все блюда за текущий день (Ctrl+Shift+Del)"));

    // ═══════════════════════════════════════════════════════════════
    // ВИД
    // ═══════════════════════════════════════════════════════════════
    QMenu *viewMenu = m_menuBar->addMenu(tr("Вид"));

    m_settingsAction = viewMenu->addAction(tr("Панель настроек"), this, &MainWindow::onSettingsToggled);
    m_settingsAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+,")));
    m_settingsAction->setShortcutContext(Qt::ApplicationShortcut);
    m_settingsAction->setCheckable(true);
    m_settingsAction->setToolTip(tr("Показать/скрыть панель настроек (Ctrl+,)"));

    viewMenu->addSeparator();

    m_loadCatalogAction = viewMenu->addAction(tr("Загрузить справочник блюд"), this, &MainWindow::onLoadCatalogClicked);
    m_loadCatalogAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+L")));
    m_loadCatalogAction->setShortcutContext(Qt::ApplicationShortcut);
    m_loadCatalogAction->setToolTip(tr("Загрузить справочник популярных блюд по HTTP (Ctrl+L)"));

    m_discoverAction = viewMenu->addAction(tr("Найти устройства в сети"), this, &MainWindow::onDiscoverDevicesClicked);
    m_discoverAction->setShortcut(QKeySequence(QStringLiteral("Ctrl+U")));
    m_discoverAction->setShortcutContext(Qt::ApplicationShortcut);
    m_discoverAction->setToolTip(tr("Отправить UDP-broadcast для поиска устройств (Ctrl+U)"));

    // ═══════════════════════════════════════════════════════════════
    // СПРАВКА
    // ═══════════════════════════════════════════════════════════════
    QMenu *helpMenu = m_menuBar->addMenu(tr("Справка"));
    QAction *aboutAction = helpMenu->addAction(tr("О программе"), this, &MainWindow::onAboutClicked);
    Q_UNUSED(aboutAction);
}

void MainWindow::onAddMealClicked()
{
    bool ok = false;
    QString name = QInputDialog::getText(this, "Новый приём пищи", "Название:",
                                         QLineEdit::Normal, "Приём пищи", &ok);
    if (ok && !name.isEmpty()) {
        qDebug() << "[LOG] Создан приём пищи:" << name;
        m_currentDiary->addMeal(name); // Используем ТЕКУЩИЙ день
    }
}

void MainWindow::onDeleteClicked()
{
    auto answer = QMessageBox::question(this, "Удалить", "Сбросить все данные за сегодняшний день?",
                                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer == QMessageBox::Yes) {
        qDebug() << "[LOG] Сброс текущего дня";
        m_currentDiary->resetDay();
    }
}

void MainWindow::animateSaveButton()
{
    if (!m_saveBtn) return;

    // Локальная анимация, указатель в поле НЕ сохраняем → DeleteWhenStopped безопасен.
    auto *anim = new QPropertyAnimation(m_saveBtn, "geometry", this);
    anim->setDuration(200);
    anim->setEasingCurve(QEasingCurve::InOutQuad);

    const QRect origRect = m_saveBtn->geometry();
    const QRect bigRect  = origRect.adjusted(-5, -5, 5, 5);

    anim->setKeyValueAt(0.0, origRect);
    anim->setKeyValueAt(0.5, bigRect);
    anim->setKeyValueAt(1.0, origRect);

    anim->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onSaveClicked()
{
#if USE_SQLITE
    if (DiaryDatabase::save(*m_diaryManager)) {
        animateSaveButton();

        if (m_saveStatusLabel) {
            m_saveStatusLabel->setText(tr("Сохранено в ") + QTime::currentTime().toString("HH:mm"));
        }

        if (m_statusBar) {
            m_statusBar->showMessage(tr("Данные сохранены в SQLite"), 3000);
        }

        qDebug() << "[SAVE] Данные сохранены в SQLite в" << QTime::currentTime().toString("hh:mm:ss");
    } else {
        QMessageBox::warning(this, tr("Ошибка сохранения"),
                             tr("Не удалось сохранить данные в SQLite.\n\nПроверьте права доступа к папке:\n%1")
                                 .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
    }
#else
    if (DiaryStorage::save(*m_diaryManager)) {
        animateSaveButton();

        if (m_saveStatusLabel) {
            m_saveStatusLabel->setText(tr("Сохранено в ") + QTime::currentTime().toString("HH:mm"));
        }

        if (m_statusBar) {
            m_statusBar->showMessage(tr("Данные сохранены в JSON"), 3000);
        }

        qDebug() << "[SAVE] Данные сохранены в JSON в" << QTime::currentTime().toString("hh:mm:ss");
    } else {
        QMessageBox::warning(this, tr("Ошибка сохранения"),
                             tr("Не удалось сохранить данные в JSON.\n\nПроверьте права доступа к папке:\n%1")
                                 .arg(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)));
    }
#endif
}

void MainWindow::onDailyTotalChanged(double total)
{
    // Создаём анимацию один раз и переиспользуем её.
    if (!m_totalAnimation) {
        m_totalAnimation = new QVariantAnimation(this);
        m_totalAnimation->setDuration(400);
        m_totalAnimation->setEasingCurve(QEasingCurve::OutCubic);

        connect(m_totalAnimation, &QVariantAnimation::valueChanged, this,
                [this](const QVariant &value) {
                    m_displayedTotal = value.toDouble();
                    if (m_summaryWidget)
                        m_summaryWidget->updateTotal(m_displayedTotal);
                });
    }

    // Если предыдущая проигрывание ещё идёт — останавливаем (без удаления!).
    if (m_totalAnimation->state() == QAbstractAnimation::Running)
        m_totalAnimation->stop();

    m_totalAnimation->setStartValue(m_displayedTotal);
    m_totalAnimation->setEndValue(total);
    m_totalAnimation->start();

    // Обновляем статус-бар
    if (m_totalLabel) {
        QString statusText = tr("Всего: %1 ккал").arg(total, 0, 'f', 1);
        if (m_currentDiary) {
            if (total < m_currentDiary->minNorm())
                statusText += tr(" (недобор)");
            else if (total > m_currentDiary->maxNorm())
                statusText += tr(" (перебор)");
            else
                statusText += tr(" (норма)");
        }
        m_totalLabel->setText(statusText);
    }
}

void MainWindow::onNormStatusChanged(NutritionDiary::NormStatus status, double total)
{
    m_summaryWidget->updateStatus(status, total, m_currentDiary->minNorm(), m_currentDiary->maxNorm());
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (m_autoSaveTimer->isActive()) {
        m_autoSaveTimer->stop();
    }
    // Сохраняем всю историю перед выходом
#if USE_SQLITE
    DiaryDatabase::save(*m_diaryManager);
    qDebug() << "[APP] История сохранена в SQLite перед закрытием";
#else
    DiaryStorage::save(*m_diaryManager);
    qDebug() << "[APP] История сохранена в JSON перед закрытием";
#endif
    event->accept();
}

void MainWindow::animateDateTransition()
{
    if (!m_mealsWidget) return;

    // setGraphicsEffect забирает владение и удаляет предыдущий эффект сам.
    auto *effect = new QGraphicsOpacityEffect(m_mealsWidget);
    m_mealsWidget->setGraphicsEffect(effect);

    auto *fadeIn = new QPropertyAnimation(effect, "opacity", this);
    fadeIn->setDuration(300);
    fadeIn->setStartValue(0.0);
    fadeIn->setEndValue(1.0);
    fadeIn->setEasingCurve(QEasingCurve::InOutCubic);
    fadeIn->start(QAbstractAnimation::DeleteWhenStopped);
}

void MainWindow::onDateChanged(const QDate &date)
{
    if (m_currentDiary) {
        disconnect(m_currentDiary, nullptr, this, nullptr);
    }

    m_currentDiary = m_diaryManager->getDiary(date);
    m_mealsWidget->setDiary(m_currentDiary);

    connect(m_currentDiary, &NutritionDiary::dailyTotalChanged, this, &MainWindow::onDailyTotalChanged);
    connect(m_currentDiary, &NutritionDiary::normStatusChanged, this, &MainWindow::onNormStatusChanged);

    onDailyTotalChanged(m_currentDiary->dailyTotal());
    onNormStatusChanged(m_currentDiary->normStatus(), m_currentDiary->dailyTotal());

    m_dateSelector->setHighlightedDates(m_diaryManager->datesWithRecords());

    animateDateTransition();

    // Обновляем статус-бар
    if (m_dateLabel) {
        m_dateLabel->setText(tr("Дата: ") + date.toString("dd.MM.yyyy"));
    }
}

void MainWindow::animateSettingsPanel()
{
    if (!m_settingsGroup) return;

    if (!m_settingsAnimation) {
        m_settingsAnimation = new QPropertyAnimation(m_settingsGroup, "maximumHeight", this);
        m_settingsAnimation->setDuration(300);
        m_settingsAnimation->setEasingCurve(QEasingCurve::InOutCubic);
    }

    if (m_settingsAnimation->state() == QAbstractAnimation::Running)
        m_settingsAnimation->stop();

    if (m_settingsGroup->isVisible()) {
        // Сворачиваем
        m_settingsAnimation->setStartValue(m_settingsGroup->height());
        m_settingsAnimation->setEndValue(0);
        connect(m_settingsAnimation, &QPropertyAnimation::finished, this, [this] {
            m_settingsGroup->setVisible(false);
            if (m_settingsBtn) m_settingsBtn->setText("Настройки");
        }, Qt::SingleShotConnection);
    } else {
        // Разворачиваем
        m_settingsGroup->setVisible(true);
        m_settingsGroup->setMaximumHeight(0);
        m_settingsAnimation->setStartValue(0);
        m_settingsAnimation->setEndValue(220);
        connect(m_settingsAnimation, &QPropertyAnimation::finished, this, [this] {
            m_settingsGroup->setMaximumHeight(QWIDGETSIZE_MAX);
            if (m_settingsBtn) m_settingsBtn->setText("Скрыть настройки");
        }, Qt::SingleShotConnection);
    }

    m_settingsAnimation->start();
}

void MainWindow::onSettingsToggled()
{
    animateSettingsPanel();
}

//void MainWindow::onSettingsToggled()
//{
//    bool isVisible = m_settingsGroup->isVisible();
//    m_settingsGroup->setVisible(!isVisible);
//    m_settingsBtn->setText(isVisible ? "Настройки" : "Скрыть настройки");
//}

void MainWindow::onLoadCatalogClicked()
{
    // Пример URL: GitHub Raw или любой HTTP-сервер с JSON
    // Формат JSON: [{"name": "Борщ", "calories": 120}, {"name": "Каша", "calories": 250}]
    QString url = QInputDialog::getText(this, "Загрузка справочника",
                                        "URL справочника блюд (JSON):",
                                        QLineEdit::Normal,
                                        "https://raw.githubusercontent.com/Exaynts/CrossPlatThroughProject/main/data/dishes_catalog.json");
    if (!url.isEmpty()) {
        m_loadCatalogBtn->setEnabled(false);
        m_loadCatalogBtn->setText("Загрузка...");
        m_networkManager->loadDishesCatalog(url);
    }
}

void MainWindow::onCatalogLoaded(const QList<DishInfo> &dishes)
{
    m_loadCatalogBtn->setEnabled(true);
    m_loadCatalogBtn->setText("📥 Загрузить справочник");

    if (dishes.isEmpty()) {
        QMessageBox::information(this, "Справочник", "Справочник пуст или не удалось распарсить данные.");
        return;
    }

    // Показываем список загруженных блюд
    QString text = QString("Загружено %1 блюд:\n\n").arg(dishes.size());
    for (const DishInfo &dish : dishes) {
        text += QString("• %1 — %2 ккал\n").arg(dish.name).arg(dish.calories);
    }

    QMessageBox::information(this, "Справочник блюд загружен", text);
    qDebug() << "[NETWORK] Справочник загружен:" << dishes.size() << "блюд";
}

void MainWindow::onNetworkError(const QString &error)
{
    m_loadCatalogBtn->setEnabled(true);
    m_loadCatalogBtn->setText("📥 Загрузить справочник");
    QMessageBox::warning(this, "Ошибка сети", "Не удалось загрузить справочник:\n" + error);
}

void MainWindow::onDiscoverDevicesClicked()
{
    m_discoverBtn->setEnabled(false);
    m_discoverBtn->setText("Поиск...");
    m_networkDiscovery->discoverDevices();

    // Через 3 секунды возвращаем кнопку в исходное состояние
    QTimer::singleShot(3000, this, [this] {
        m_discoverBtn->setEnabled(true);
        m_discoverBtn->setText("🔍 Найти устройства");
    });

    QMessageBox::information(this, "Поиск устройств",
                             "Отправлен broadcast-запрос в локальную сеть.\n"
                             "Ожидаем ответы от других устройств с приложением...");
}

void MainWindow::onDeviceFound(const QString &deviceId, const QHostAddress &address)
{
    QMessageBox::information(this, "Устройство найдено",
                             QString("ID: %1\nАдрес: %2").arg(deviceId).arg(address.toString()));
    qDebug() << "[NETWORK] Устройство:" << deviceId << "по адресу" << address.toString();
}

void MainWindow::setupStatusBar()
{
    m_statusBar = statusBar();
    m_statusBar->showMessage(tr("Готово"));

    // Левая секция: дата
    m_dateLabel = new QLabel(this);
    m_dateLabel->setText(tr("Дата: ") + QDate::currentDate().toString("dd.MM.yyyy"));
    m_statusBar->addPermanentWidget(m_dateLabel, 1);

    // Центральная секция: калорийность
    m_totalLabel = new QLabel(this);
    m_totalLabel->setText(tr("Всего: 0 ккал"));
    m_statusBar->addPermanentWidget(m_totalLabel, 2);

    // Правая секция: статус сохранения
    m_saveStatusLabel = new QLabel(this);
    m_saveStatusLabel->setText(tr("Не сохранено"));
    m_statusBar->addPermanentWidget(m_saveStatusLabel, 1);
}

void MainWindow::onClearDayClicked()
{
    if (!m_currentDiary) return;

    auto answer = QMessageBox::question(this, tr("Очистка дня"),
                                        tr("Удалить все блюда и приёмы пищи за %1?").arg(
                                            QDate::currentDate().toString("dd.MM.yyyy")),
                                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);

    if (answer == QMessageBox::Yes) {
        m_currentDiary->resetDay();
        m_statusBar->showMessage(tr("День очищен"), 3000);
    }
}

void MainWindow::onAboutClicked()
{
    QMessageBox::about(this, tr("О программе QtNutritionDiary"),
                       tr("<h3>QtNutritionDiary v1.0</h3>"
                          "<p>Кроссплатформенное приложение для ведения дневника питания.</p>"
                          "<p>Разработано в рамках курса «Кроссплатформенное программирование».</p>"
                          "<p><b>Технологии:</b> Qt 6, C++17, CMake, SQLite, HTTP/UDP</p>"
                          "<p><b>Автор:</b> Козлов Е.А., группа ПИЖ-б-о-24</p>"
                          "<p><b>Репозиторий:</b> <a href='https://github.com/Exaynts/CrossPlatThroughProject'>GitHub</a></p>"));
}

void MainWindow::onExportJsonClicked()
{
    QString path = QFileDialog::getSaveFileName(this,
                                                tr("Экспорт в JSON"),
                                                QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                                                    .filePath("diary_export.json"),
                                                tr("JSON-файлы (*.json)"));
    if (path.isEmpty()) return;

    if (ExportImport::exportToJson(*m_diaryManager, path)) {
        if (m_statusBar)
            m_statusBar->showMessage(tr("Экспорт в JSON выполнен: ") + path, 5000);
    } else {
        QMessageBox::warning(this, tr("Ошибка экспорта"),
                             tr("Не удалось экспортировать данные в JSON."));
    }
}

void MainWindow::onExportXmlClicked()
{
    QString path = QFileDialog::getSaveFileName(this,
                                                tr("Экспорт в XML"),
                                                QDir(QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation))
                                                    .filePath("diary_export.xml"),
                                                tr("XML-файлы (*.xml)"));
    if (path.isEmpty()) return;

    if (ExportImport::exportToXml(*m_diaryManager, path)) {
        if (m_statusBar)
            m_statusBar->showMessage(tr("Экспорт в XML выполнен: ") + path, 5000);
    } else {
        QMessageBox::warning(this, tr("Ошибка экспорта"),
                             tr("Не удалось экспортировать данные в XML."));
    }
}

void MainWindow::onImportJsonClicked()
{
    QString path = QFileDialog::getOpenFileName(this,
                                                tr("Импорт из JSON"),
                                                QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                tr("JSON-файлы (*.json)"));
    if (path.isEmpty()) return;

    auto answer = QMessageBox::question(this, tr("Подтверждение импорта"),
                                        tr("Импорт заменит все текущие данные.\nПродолжить?"),
                                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;

    if (ExportImport::importFromJson(*m_diaryManager, path)) {
        // Перезагружаем текущий день в UI
        onDateChanged(m_currentDiary ? m_currentDiary->date() : QDate::currentDate());
        m_dateSelector->setHighlightedDates(m_diaryManager->datesWithRecords());
        if (m_statusBar)
            m_statusBar->showMessage(tr("Импорт из JSON выполнен: ") + path, 5000);
    } else {
        QMessageBox::warning(this, tr("Ошибка импорта"),
                             tr("Не удалось импортировать данные из JSON."));
    }
}

void MainWindow::onImportXmlClicked()
{
    QString path = QFileDialog::getOpenFileName(this,
                                                tr("Импорт из XML"),
                                                QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation),
                                                tr("XML-файлы (*.xml)"));
    if (path.isEmpty()) return;

    auto answer = QMessageBox::question(this, tr("Подтверждение импорта"),
                                        tr("Импорт заменит все текущие данные.\nПродолжить?"),
                                        QMessageBox::Yes | QMessageBox::No, QMessageBox::No);
    if (answer != QMessageBox::Yes) return;

    if (ExportImport::importFromXml(*m_diaryManager, path)) {
        onDateChanged(m_currentDiary ? m_currentDiary->date() : QDate::currentDate());
        m_dateSelector->setHighlightedDates(m_diaryManager->datesWithRecords());
        if (m_statusBar)
            m_statusBar->showMessage(tr("Импорт из XML выполнен: ") + path, 5000);
    } else {
        QMessageBox::warning(this, tr("Ошибка импорта"),
                             tr("Не удалось импортировать данные из XML."));
    }
}
