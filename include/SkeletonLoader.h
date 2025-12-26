#ifndef SKELETONLOADER_H
#define SKELETONLOADER_H

#include <QWidget>
#include <QTimer>
#include <QLinearGradient>
#include "StyleEngine.h"

/**
 * @brief SkeletonLoader - Loading placeholder with shimmer effect
 * 
 * A widget that displays a skeleton loading placeholder with a shimmer
 * animation effect. Used to indicate content is loading.
 * Requirements: MI3.1-MI3.3
 */
class SkeletonLoader : public QWidget {
    Q_OBJECT
    Q_PROPERTY(qreal shimmerPosition READ shimmerPosition WRITE setShimmerPosition)
    
public:
    /**
     * @brief Shape types for skeleton elements
     */
    enum class Shape {
        Rectangle,  // Standard rectangular shape
        Circle,     // Circular shape (for avatars)
        RoundedRect // Rounded rectangle (for text lines)
    };
    
    /**
     * @brief Constructor
     * @param parent Parent widget
     */
    explicit SkeletonLoader(QWidget* parent = nullptr);
    
    /**
     * @brief Constructor with size
     * @param width Width of the skeleton
     * @param height Height of the skeleton
     * @param parent Parent widget
     */
    SkeletonLoader(int width, int height, QWidget* parent = nullptr);
    
    ~SkeletonLoader();
    
    /**
     * @brief Set the shape of the skeleton
     * @param shape Shape type (Rectangle, Circle, RoundedRect)
     */
    void setShape(Shape shape);
    Shape shape() const { return shape_; }
    
    /**
     * @brief Set the border radius for rounded shapes
     * @param radius Border radius in pixels
     */
    void setBorderRadius(int radius);
    int borderRadius() const { return borderRadius_; }
    
    /**
     * @brief Set dark theme mode
     * @param isDark Whether dark theme is active
     */
    void setDarkTheme(bool isDark);
    bool isDarkTheme() const { return isDark_; }
    
    /**
     * @brief Start the shimmer animation
     */
    void startAnimation();
    
    /**
     * @brief Stop the shimmer animation
     */
    void stopAnimation();
    
    /**
     * @brief Check if animation is running
     * @return true if animation is active
     */
    bool isAnimating() const { return isAnimating_; }
    
    // Property accessors for animation
    qreal shimmerPosition() const { return shimmerPosition_; }
    void setShimmerPosition(qreal position);
    
protected:
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
    
private:
    void init();
    void updateColors();
    
    Shape shape_;
    int borderRadius_;
    bool isDark_;
    bool isAnimating_;
    
    qreal shimmerPosition_;  // 0.0 to 1.0
    QTimer* animationTimer_;
    
    QColor baseColor_;
    QColor highlightColor_;
};

/**
 * @brief SkeletonGroup - A group of skeleton loaders for complex layouts
 * 
 * Helper class to create common skeleton patterns like message bubbles,
 * contact list items, etc.
 */
class SkeletonGroup : public QWidget {
    Q_OBJECT
    
public:
    /**
     * @brief Preset skeleton patterns
     */
    enum class Pattern {
        MessageBubble,   // Avatar + text lines
        ContactItem,     // Avatar + name + status
        TextBlock,       // Multiple text lines
        Card             // Card with title and content
    };
    
    explicit SkeletonGroup(Pattern pattern, QWidget* parent = nullptr);
    ~SkeletonGroup();
    
    void setDarkTheme(bool isDark);
    void startAnimation();
    void stopAnimation();
    
private:
    void createMessageBubblePattern();
    void createContactItemPattern();
    void createTextBlockPattern();
    void createCardPattern();
    
    Pattern pattern_;
    QList<SkeletonLoader*> skeletons_;
    bool isDark_;
};

#endif // SKELETONLOADER_H
