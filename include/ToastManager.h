#ifndef TOASTMANAGER_H
#define TOASTMANAGER_H

#include <QObject>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>
#include <QPaintEvent>
#include <QList>
#include "StyleEngine.h"

/**
 * @brief ToastWidget - Individual toast notification widget
 * 
 * Represents a single toast notification with message, type indicator,
 * and optional action button.
 * Requirements: NT1.1-NT1.10
 */
class ToastWidget : public QWidget {
    Q_OBJECT
    
public:
    explicit ToastWidget(const QString& message, ToastType type, 
                        const QString& actionText = QString(),
                        QWidget* parent = nullptr);
    ~ToastWidget();
    
    ToastType type() const { return type_; }
    
    void show();
    void hide();
    void setDarkTheme(bool isDark);
    
signals:
    void actionClicked();
    void closed();
    
protected:
    void paintEvent(QPaintEvent* event) override;
    
private slots:
    void onActionClicked();
    void onAutoHide();
    void onAnimationFinished();
    
private:
    void setupUI();
    void applyStyle();
    void startEntryAnimation();
    void startExitAnimation();
    
    ToastType type_;
    QString message_;
    QString actionText_;
    
    QLabel* messageLabel_;
    QPushButton* actionButton_;
    QPushButton* closeButton_;
    
    QTimer* autoHideTimer_;
    QPropertyAnimation* slideAnimation_;
    QGraphicsOpacityEffect* opacityEffect_;
    
    bool isDark_;
    bool isClosing_;
};

/**
 * @brief ToastManager - Manages toast notifications
 * 
 * Singleton class that manages the display and lifecycle of toast notifications.
 * Handles positioning, stacking, and animations.
 * Requirements: NT1.1-NT1.10, NT2.1-NT2.4
 */
class ToastManager : public QObject {
    Q_OBJECT
    
public:
    static ToastManager* instance();
    
    /**
     * @brief Show a toast notification
     * @param message The message to display
     * @param type Toast type (Success, Error, Warning, Info)
     * @param actionText Optional action button text
     * @param parent Parent widget for positioning
     */
    void showToast(const QString& message, ToastType type,
                   const QString& actionText = QString(),
                   QWidget* parent = nullptr);
    
    /**
     * @brief Convenience methods for different toast types
     */
    void showSuccess(const QString& message, QWidget* parent = nullptr);
    void showError(const QString& message, QWidget* parent = nullptr);
    void showWarning(const QString& message, QWidget* parent = nullptr);
    void showInfo(const QString& message, QWidget* parent = nullptr);
    
    /**
     * @brief Hide all active toasts
     */
    void hideAll();
    
    /**
     * @brief Set the theme for toasts
     * @param isDark Whether dark theme is active
     */
    void setDarkTheme(bool isDark);
    
signals:
    void toastActionClicked(ToastType type);
    
private slots:
    void onToastClosed();
    void repositionToasts();
    
private:
    explicit ToastManager(QObject* parent = nullptr);
    ~ToastManager();
    
    static ToastManager* instance_;
    
    QList<ToastWidget*> activeToasts_;
    QWidget* parentWidget_;
    bool isDark_;
    
    int calculateToastY(int index) const;
};

#endif // TOASTMANAGER_H
