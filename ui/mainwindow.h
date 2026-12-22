#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "nutritiondiary.h"
#include "diarymanager.h"
#include "networkmanager.h"

#include <QMainWindow>
#include <QPointer>
#include <QTimer>
#include <QTime>
#include <QPropertyAnimation>
#include <QVariantAnimation>
#include <QHostAddress>

#include <QMenuBar>
#include <QStatusBar>
#include <QShortcut>
#include <QAction>
#include <QLabel>
#include <QMessageBox>
#include <QStandardPaths>

class QVBoxLayout;
class QHBoxLayout;
class QFormLayout;
class QLineEdit;
class QPushButton;
class QGroupBox;
class NormWidget;
class FileControlWidget;
class DiarySummaryWidget;
class MealsContainerWidget;
class DateSelectorWidget;
class NetworkDiscovery;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onAddMealClicked();
    void onDeleteClicked();
    void onSaveClicked();
    void onSettingsToggled();
    void onDailyTotalChanged(double total);
    void onNormStatusChanged(NutritionDiary::NormStatus status, double total);
    void onLoadCatalogClicked();
    void onDiscoverDevicesClicked();
    void onCatalogLoaded(const QList<DishInfo> &dishes);
    void onNetworkError(const QString &error);
    void onDeviceFound(const QString &deviceId, const QHostAddress &address);
    void onClearDayClicked();
    void onAboutClicked();

    void onExportJsonClicked();
    void onExportXmlClicked();
    void onImportJsonClicked();
    void onImportXmlClicked();

private:
    void setupUi();
    void setupMenuBar();
    void setupStatusBar();

    void animateSettingsPanel();
    void animateSaveButton();
    void animateDateTransition();

    // Меню и действия
    QMenuBar *m_menuBar;
    QAction *m_saveAction;
    QAction *m_addMealAction;
    QAction *m_deleteMealAction;
    QAction *m_clearDayAction;
    QAction *m_settingsAction;
    QAction *m_loadCatalogAction;
    QAction *m_discoverAction;

    // Статус-бар
    QStatusBar *m_statusBar;
    QLabel *m_dateLabel;
    QLabel *m_totalLabel;
    QLabel *m_saveStatusLabel;

    DiaryManager *m_diaryManager;
    QPointer<NutritionDiary> m_currentDiary;
    QDate m_currentDate;
    QTimer *m_autoSaveTimer;
    NetworkManager *m_networkManager;
    NetworkDiscovery *m_networkDiscovery;

    QPointer<QWidget> m_settingsGroup;
    QPointer<QFormLayout> m_settingsForm;
    QPointer<QLineEdit> m_userNameEdit;

    QPointer<QHBoxLayout> m_actionLayout;
    QPointer<QPushButton> m_addBtn;
    QPointer<QPushButton> m_deleteBtn;
    QPointer<QPushButton> m_saveBtn;
    QPointer<QPushButton> m_settingsBtn;
    QPointer<QPushButton> m_loadCatalogBtn;
    QPointer<QPushButton> m_discoverBtn;

    QPointer<DiarySummaryWidget> m_summaryWidget;
    QPointer<MealsContainerWidget> m_mealsWidget;
    QPointer<DateSelectorWidget> m_dateSelector;
    QPointer<NormWidget> m_normWidget;

    QPointer<QPropertyAnimation> m_settingsAnimation;
    QPointer<QVariantAnimation> m_totalAnimation;
    double m_displayedTotal;

    void onDateChanged(const QDate &date);
};

#endif
