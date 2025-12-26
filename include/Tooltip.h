#ifndef TOOLTIP_H
#define TOOLTIP_H

#include <QWidget>
#include <QLabel>
#include <QTimer>
#include <QPropertyAnimation>
#include <QGraphicsOpacityEffect>

/**
 * @brief Tooltip - Custom tooltip component with inverted colors for contrast
 * 
 * Features:
 * - Light theme: dark background for contrast (CM2.1)
 * - Dark theme: light background for contrast (CM2.2)
 * - Padding 8px 12px, border-radius 6px (CM2.3-CM2.4)
 * - Appear delay 300ms, fade 150ms (CM2.5-CM2.6)
 * 
 * Requirements: CM2.1-CM2.6
 */
class Tooltip : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(qreal opacity READ opacity WRITE setOpacity NOTIFY opacityChanged)

public:
    /**
     * @brief Constructor
     * @param parent Parent widget
     */
    explicit Tooltip(QWidget* parent = nullptr);
    ~Tooltip();

    /**
     * @brief Show tooltip with text at specified position
     * @param text Tooltip text
     * @param globalPos Global position to show tooltip
     * @param isDark Whether dark theme is active
     */
    void showTooltip(const QString& text, const QPoint& globalPos, bool isDark = true);
    
    /**
     * @brief Hide tooltip with fade animation
     */
    void hideTooltip();
    
    /**
     * @brief Set appear delay in milliseconds
     * @param delay Delay in ms (default: 300ms per CM2.5)
     */
    void setAppearDelay(int delay);
    
    /**
     * @brief Get current appear delay
     * @return Delay in milliseconds
     */
    int appearDelay() const { return m_appearDelay; }
    
    /**
     * @brief Set fade duration in milliseconds
     * @param duration Duration in ms (default: 150ms per CM2.6)
     */
    void setFadeDuration(int duration);
    
    /**
     * @brief Get current fade duration
     * @return Duration in milliseconds
     */
    int fadeDuration() const { return m_fadeDuration; }
    
    /**
     * @brief Get current opacity
     * @return Opacity value (0.0 - 1.0)
     */
    qreal opacity() const { return m_opacity; }
    
    /**
     * @brief Set opacity (used by animation)
     * @param opacity Opacity value
     */
    void setOpacity(qreal opacity);

    /**
     * @brief Install tooltip on a widget
     * @param widget Widget to add tooltip to
     * @param text Tooltip text
     * @param isDark Whether dark theme is active
     */
    static void install(QWidget* widget, const QString& text, bool isDark = true);

signals:
    void opacityChanged(qreal opacity);
    void shown();
    void hidden();

protected:
    void paintEvent(QPaintEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private slots:
    void onAppearDelayTimeout();

private:
    void applyStyle(bool isDark);
    void positionTooltip(const QPoint& globalPos);

private:
    QLabel* m_label;
    QTimer* m_appearTimer;
    QPropertyAnimation* m_fadeAnimation;
    QGraphicsOpacityEffect* m_opacityEffect;
    
    QString m_pendingText;
    QPoint m_pendingPos;
    
    int m_appearDelay;
    int m_fadeDuration;
    qreal m_opacity;
    bool m_isVisible;
    bool m_pendingIsDark;
};

#endif // TOOLTIP_H
