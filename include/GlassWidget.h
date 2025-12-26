#ifndef GLASSWIDGET_H
#define GLASSWIDGET_H

#include <QWidget>
#include <QPixmap>
#include <QTimer>
#include <QColor>

/**
 * @brief GlassWidget - Widget with real glassmorphism blur effect
 * 
 * This widget captures the background behind it and applies a blur effect,
 * creating a true glassmorphism appearance in Qt Widgets.
 * 
 * The blur effect can be enabled/disabled via setBlurEnabled().
 * When disabled, it falls back to a semi-transparent solid background.
 * 
 * Requirements: VE1.1-VE1.2
 * 
 * Usage:
 *   GlassWidget* glass = new GlassWidget(parent);
 *   glass->setBlurRadius(10);
 *   glass->setBackgroundColor(QColor(255, 255, 255, 240));
 *   glass->setBorderRadius(32);
 *   // Add child widgets to glass
 */
class GlassWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY(bool blurEnabled READ isBlurEnabled WRITE setBlurEnabled)
    Q_PROPERTY(int blurRadius READ blurRadius WRITE setBlurRadius)
    Q_PROPERTY(QColor backgroundColor READ backgroundColor WRITE setBackgroundColor)
    Q_PROPERTY(int borderRadius READ borderRadius WRITE setBorderRadius)

public:
    explicit GlassWidget(QWidget* parent = nullptr);
    ~GlassWidget();

    /**
     * @brief Enable or disable the blur effect
     * @param enabled True to enable blur, false for solid semi-transparent background
     * 
     * When disabled, the widget uses a solid semi-transparent background
     * which is more performant but less visually impressive.
     */
    void setBlurEnabled(bool enabled);
    bool isBlurEnabled() const { return m_blurEnabled; }

    /**
     * @brief Set the blur radius in pixels
     * @param radius Blur radius (default: 10, range: 1-50)
     */
    void setBlurRadius(int radius);
    int blurRadius() const { return m_blurRadius; }

    /**
     * @brief Set the background color (with alpha for transparency)
     * @param color Background color with alpha channel
     */
    void setBackgroundColor(const QColor& color);
    QColor backgroundColor() const { return m_backgroundColor; }

    /**
     * @brief Set the border radius for rounded corners
     * @param radius Border radius in pixels
     */
    void setBorderRadius(int radius);
    int borderRadius() const { return m_borderRadius; }

    /**
     * @brief Set the border color
     * @param color Border color
     */
    void setBorderColor(const QColor& color);
    QColor borderColor() const { return m_borderColor; }

    /**
     * @brief Set the border width
     * @param width Border width in pixels
     */
    void setBorderWidth(int width);
    int borderWidth() const { return m_borderWidth; }

    /**
     * @brief Force update of the blurred background
     * Call this if the background has changed significantly
     */
    void updateBlurredBackground();

protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void moveEvent(QMoveEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onUpdateTimer();

private:
    void captureBackground();
    QPixmap applyBlur(const QPixmap& source, int radius);
    
    bool m_blurEnabled;
    int m_blurRadius;
    QColor m_backgroundColor;
    int m_borderRadius;
    QColor m_borderColor;
    int m_borderWidth;
    
    QPixmap m_blurredBackground;
    QTimer* m_updateTimer;
    bool m_needsUpdate;
};

#endif // GLASSWIDGET_H
