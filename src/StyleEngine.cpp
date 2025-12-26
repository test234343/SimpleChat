#include "StyleEngine.h"

/**
 * @file StyleEngine.cpp
 * @brief Telegram-style CSS generator implementation
 */

// === COLOR GETTERS ===

QString StyleEngine::primaryBackground(bool isDark) {
    return isDark ? ThemePalette::DARK_PRIMARY_BG : ThemePalette::LIGHT_PRIMARY_BG;
}

QString StyleEngine::secondaryBackground(bool isDark) {
    return isDark ? ThemePalette::DARK_SECONDARY_BG : ThemePalette::LIGHT_SECONDARY_BG;
}

QString StyleEngine::surfaceColor(bool isDark) {
    return isDark ? ThemePalette::DARK_SURFACE : ThemePalette::LIGHT_SURFACE;
}

QString StyleEngine::surfaceInputColor(bool isDark) {
    return isDark ? ThemePalette::DARK_SURFACE : ThemePalette::LIGHT_SURFACE_INPUT;
}

QString StyleEngine::borderColor(bool isDark) {
    return isDark ? ThemePalette::DARK_BORDER : ThemePalette::LIGHT_BORDER;
}

QString StyleEngine::primaryText(bool isDark) {
    return isDark ? ThemePalette::DARK_TEXT_PRIMARY : ThemePalette::LIGHT_TEXT_PRIMARY;
}

QString StyleEngine::secondaryText(bool isDark) {
    return isDark ? ThemePalette::DARK_TEXT_SECONDARY : ThemePalette::LIGHT_TEXT_SECONDARY;
}

QString StyleEngine::hoverColor(bool isDark) {
    return isDark ? ThemePalette::DARK_HOVER : ThemePalette::LIGHT_HOVER;
}

QString StyleEngine::selectedColor(bool isDark) {
    return isDark ? ThemePalette::DARK_SELECTED : ThemePalette::LIGHT_SELECTED;
}

QString StyleEngine::outgoingMessageColor(bool isDark) {
    return isDark ? ThemePalette::MSG_OUTGOING_DARK : ThemePalette::MSG_OUTGOING_LIGHT;
}

QString StyleEngine::incomingMessageColor(bool isDark) {
    return isDark ? ThemePalette::MSG_INCOMING_DARK : ThemePalette::MSG_INCOMING_LIGHT;
}

// === COMPONENT STYLESHEETS ===

QString StyleEngine::mainWindowStyle(bool isDark) {
    return QString(
        "QMainWindow { background-color: %1; }"
    ).arg(primaryBackground(isDark));
}

QString StyleEngine::contactPanelStyle(bool isDark) {
    QString bg = secondaryBackground(isDark);
    QString text = primaryText(isDark);
    QString textSec = secondaryText(isDark);
    QString hover = hoverColor(isDark);
    QString selected = selectedColor(isDark);
    QString border = borderColor(isDark);
    
    return QString(R"(
        QWidget#contactPanel {
            background-color: %1;
        }
        QListWidget {
            background-color: %1;
            border: none;
            outline: none;
        }
        QListWidget::item {
            background-color: transparent;
            border-radius: 0px;
            padding: 0px;
            margin: 0px;
        }
        QListWidget::item:hover {
            background-color: %4;
        }
        QListWidget::item:selected {
            background-color: %5;
        }
    )").arg(bg, text, textSec, hover, selected, border);
}

QString StyleEngine::messageAreaStyle(bool isDark) {
    QString bg = primaryBackground(isDark);
    QString text = primaryText(isDark);
    
    return QString(R"(
        QTextBrowser {
            background-color: %1;
            color: %2;
            border: none;
            padding: 8px;
            font-family: %3;
            font-size: %4px;
        }
    )").arg(bg, text, Typography::FONT_FAMILY).arg(Typography::FONT_SIZE_BASE);
}

QString StyleEngine::inputAreaStyle(bool isDark) {
    QString bg = secondaryBackground(isDark);
    QString surface = surfaceColor(isDark);
    QString text = primaryText(isDark);
    QString textSec = secondaryText(isDark);
    QString border = borderColor(isDark);
    
    return QString(R"(
        QWidget#inputArea {
            background-color: %1;
            border-top: 1px solid %5;
        }
        QTextEdit {
            background-color: %2;
            color: %3;
            border: none;
            border-radius: 18px;
            padding: 8px 12px;
            font-family: %6;
            font-size: %7px;
        }
    )").arg(bg, surface, text, textSec, border, Typography::FONT_FAMILY).arg(Typography::FONT_SIZE_BASE);
}

QString StyleEngine::buttonStyle(bool isDark, bool isPrimary) {
    Q_UNUSED(isDark);
    
    if (isPrimary) {
        return QString(R"(
            QPushButton {
                background-color: %1;
                color: #FFFFFF;
                border: none;
                border-radius: 6px;
                padding: 8px 16px;
                font-weight: %2;
                font-size: %3px;
            }
            QPushButton:hover {
                background-color: %4;
            }
            QPushButton:pressed {
                background-color: %5;
            }
        )").arg(ThemePalette::ACCENT_PRIMARY)
           .arg(Typography::FONT_WEIGHT_MEDIUM)
           .arg(Typography::FONT_SIZE_BASE)
           .arg(ThemePalette::ACCENT_HOVER)
           .arg(ThemePalette::ACCENT_PRESSED);
    } else {
        QString textSec = secondaryText(isDark);
        QString hover = hoverColor(isDark);
        
        return QString(R"(
            QPushButton {
                background-color: transparent;
                color: %1;
                border: none;
                border-radius: 6px;
                padding: 8px 16px;
            }
            QPushButton:hover {
                background-color: %2;
            }
        )").arg(textSec, hover);
    }
}

QString StyleEngine::inputFieldStyle(bool isDark) {
    QString surface = surfaceColor(isDark);
    QString text = primaryText(isDark);
    QString textSec = secondaryText(isDark);
    
    return QString(R"(
        QLineEdit {
            background-color: %1;
            color: %2;
            border: none;
            border-radius: 18px;
            padding: 8px 14px;
            font-size: %4px;
        }
        QLineEdit::placeholder {
            color: %3;
        }
        QLineEdit:focus {
            background-color: %1;
        }
    )").arg(surface, text, textSec).arg(Typography::FONT_SIZE_BASE);
}

QString StyleEngine::scrollBarStyle(bool isDark) {
    QString handle = isDark ? "#3D4D5C" : "#C4C4C4";
    QString handleHover = isDark ? "#4D5D6C" : "#A0A0A0";
    
    return QString(R"(
        QScrollBar:vertical {
            background-color: transparent;
            width: 6px;
            margin: 0;
        }
        QScrollBar::handle:vertical {
            background-color: %1;
            border-radius: 3px;
            min-height: 30px;
        }
        QScrollBar::handle:vertical:hover {
            background-color: %2;
        }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical {
            height: 0px;
        }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {
            background: transparent;
        }
    )").arg(handle, handleHover);
}

QString StyleEngine::loginWindowStyle(bool isDark) {
    QString bg = primaryBackground(isDark);
    QString surface = surfaceColor(isDark);
    QString text = primaryText(isDark);
    QString textSec = secondaryText(isDark);
    
    return QString(R"(
        QDialog {
            background-color: %1;
        }
        QLabel {
            color: %3;
            font-family: %5;
        }
        QLineEdit {
            background-color: %2;
            color: %3;
            border: none;
            border-radius: 10px;
            padding: 12px 16px;
            font-size: %6px;
        }
        QLineEdit::placeholder {
            color: %4;
        }
    )").arg(bg, surface, text, textSec, Typography::FONT_FAMILY).arg(Typography::FONT_SIZE_BASE);
}

QString StyleEngine::settingsWindowStyle(bool isDark) {
    return loginWindowStyle(isDark);
}

// === INPUT AREA SPECIFIC ===

QString StyleEngine::inputAreaContainerStyle(bool isDark) {
    QString bg = primaryBackground(isDark);
    QString border = borderColor(isDark);
    
    return QString(R"(
        QWidget {
            background-color: %1;
            border-top: 1px solid %2;
        }
    )").arg(bg, border);
}

QString StyleEngine::messageInputStyle(bool isDark) {
    QString surface = surfaceColor(isDark);
    QString text = primaryText(isDark);
    QString textSec = secondaryText(isDark);
    
    return QString(R"(
        QTextEdit {
            background-color: %1;
            color: %2;
            border: none;
            border-radius: 18px;
            padding: 10px 14px;
            font-family: %4;
            font-size: %5px;
            selection-background-color: %6;
        }
        QTextEdit::placeholder {
            color: %3;
        }
    )").arg(surface, text, textSec, Typography::FONT_FAMILY)
       .arg(Typography::FONT_SIZE_BASE)
       .arg(ThemePalette::ACCENT_PRIMARY);
}

QString StyleEngine::inputAreaIconButtonStyle(bool isDark) {
    QString textSec = secondaryText(isDark);
    QString hover = hoverColor(isDark);
    
    return QString(R"(
        QPushButton {
            background-color: transparent;
            color: %1;
            border: none;
            border-radius: 20px;
            font-size: 18px;
        }
        QPushButton:hover {
            background-color: %2;
        }
    )").arg(textSec, hover);
}

QString StyleEngine::sendButtonStyle(bool isDark) {
    Q_UNUSED(isDark);
    
    return QString(R"(
        QPushButton {
            background-color: %1;
            color: #FFFFFF;
            border: none;
            border-radius: 20px;
            font-size: 16px;
            font-weight: 500;
        }
        QPushButton:hover {
            background-color: %2;
        }
        QPushButton:pressed {
            background-color: %3;
        }
        QPushButton:disabled {
            background-color: #3D4D5C;
            color: #6C7883;
        }
    )").arg(ThemePalette::ACCENT_PRIMARY, ThemePalette::ACCENT_HOVER, ThemePalette::ACCENT_PRESSED);
}

QString StyleEngine::voiceButtonStyle(bool isDark) {
    return inputAreaIconButtonStyle(isDark);
}

// === HELPERS ===

QString StyleEngine::transitionStyle(int durationMs) {
    return QString("transition: all %1ms ease-out;").arg(durationMs);
}

int StyleEngine::calculateInputHeight(int lineCount, int maxLines, int lineHeight, int padding) {
    int effectiveLines = qMin(lineCount, maxLines);
    return (effectiveLines * lineHeight) + padding;
}

// === GLASSMORPHISM STYLES ===
// Requirements: VE1.1-VE1.7
// NOTE: Qt QSS does NOT support CSS backdrop-filter property.
// These styles are provided for documentation and potential web/QML use.
// For Qt Widgets, glassmorphism effect is simulated using:
// 1. Semi-transparent background colors (rgba with alpha)
// 2. QGraphicsDropShadowEffect for depth
// 3. Border for definition

QString StyleEngine::glassmorphismFloatingStyle(bool isDark) {
    // Get theme-appropriate colors from GlassmorphismPalette
    const char* bgColor = isDark 
        ? GlassmorphismPalette::GLASS_FLOATING_DARK 
        : GlassmorphismPalette::GLASS_FLOATING_LIGHT;
    
    // Blur value for floating elements (not supported in Qt QSS)
    int blurValue = GlassmorphismPalette::BLUR_FLOATING;
    
    // Fallback solid colors for browsers without backdrop-filter support
    // Using slightly more opaque versions for fallback
    const char* fallbackBg = isDark ? "#1F1F1F" : "#FFFFFF";
    
    // NOTE: backdrop-filter is CSS-only and won't work in Qt QSS
    // This style is kept for documentation and potential QML/web use
    return QString(R"(
        /* Glassmorphism floating style - Requirements: VE1.1-VE1.2, VE1.7 */
        /* WARNING: backdrop-filter is NOT supported in Qt QSS */
        background-color: %1;
        backdrop-filter: blur(%2px);
        -webkit-backdrop-filter: blur(%2px);
        
        /* Fallback for browsers without backdrop-filter support (VE1.7) */
        @supports not (backdrop-filter: blur(%2px)) {
            background-color: %3;
        }
    )").arg(bgColor).arg(blurValue).arg(fallbackBg);
}

QString StyleEngine::glassmorphismTooltipStyle(bool isDark) {
    // Get theme-appropriate colors from GlassmorphismPalette
    const char* bgColor = isDark 
        ? GlassmorphismPalette::GLASS_TOOLTIP_DARK 
        : GlassmorphismPalette::GLASS_TOOLTIP_LIGHT;
    
    // Blur value for tooltips
    int blurValue = GlassmorphismPalette::BLUR_TOOLTIP;
    
    return QString(R"(
        /* Glassmorphism tooltip style - Requirements: VE1.3-VE1.4 */
        background-color: %1;
        backdrop-filter: blur(%2px);
        -webkit-backdrop-filter: blur(%2px);
    )").arg(bgColor).arg(blurValue);
}

QString StyleEngine::glassmorphismModalStyle(bool isDark) {
    // Get theme-appropriate colors from GlassmorphismPalette
    const char* bgColor = isDark 
        ? GlassmorphismPalette::GLASS_MODAL_DARK 
        : GlassmorphismPalette::GLASS_MODAL_LIGHT;
    
    // Blur value for modals
    int blurValue = GlassmorphismPalette::BLUR_MODAL;
    
    return QString(R"(
        /* Glassmorphism modal style - Requirements: VE1.5-VE1.6 */
        background-color: %1;
        backdrop-filter: blur(%2px);
        -webkit-backdrop-filter: blur(%2px);
    )").arg(bgColor).arg(blurValue);
}

// === NEUMORPHISM SHADOW STYLES ===
// Requirements: VE2.1-VE2.7

QString StyleEngine::neumorphismInnerShadow(bool isDark) {
    // Get theme-appropriate inner shadow from NeumorphismShadows
    // Light theme: subtle white inner glow for depth
    // Dark theme: subtle dark inner shadow for depth
    const char* shadow = isDark 
        ? NeumorphismShadows::INNER_SHADOW_DARK 
        : NeumorphismShadows::INNER_SHADOW_LIGHT;
    
    return QString(R"(
        /* Neumorphism inner shadow - Requirements: VE2.1-VE2.2 */
        box-shadow: %1;
    )").arg(shadow);
}

QString StyleEngine::neumorphismOuterShadow(bool isDark) {
    // Get theme-appropriate outer shadow from NeumorphismShadows
    // Light theme: subtle shadow for card elevation
    // Dark theme: more pronounced shadow for visibility
    const char* shadow = isDark 
        ? NeumorphismShadows::OUTER_SHADOW_DARK 
        : NeumorphismShadows::OUTER_SHADOW_LIGHT;
    
    return QString(R"(
        /* Neumorphism outer shadow - Requirements: VE2.3-VE2.4 */
        box-shadow: %1;
    )").arg(shadow);
}

QString StyleEngine::cardElevationStyle(bool isDark, int level) {
    // Clamp level to valid range (0-3)
    level = qBound(0, level, 3);
    
    // Define shadow values for each elevation level
    // Level 0: Flat (no shadow)
    // Level 1: Low elevation (subtle shadow)
    // Level 2: Medium elevation (default card shadow)
    // Level 3: High elevation (hover/focus state)
    
    QString shadow;
    
    if (isDark) {
        // Dark theme shadows - more pronounced for visibility
        switch (level) {
            case 0:
                // Flat - no shadow
                shadow = "none";
                break;
            case 1:
                // Low elevation - subtle shadow
                shadow = "0 2px 4px rgba(0, 0, 0, 0.15)";
                break;
            case 2:
                // Medium elevation - default card shadow (matches OUTER_SHADOW_DARK)
                shadow = NeumorphismShadows::OUTER_SHADOW_DARK;
                break;
            case 3:
                // High elevation - hover/focus state
                shadow = "0 8px 24px rgba(0, 0, 0, 0.3)";
                break;
        }
    } else {
        // Light theme shadows - subtle and soft
        switch (level) {
            case 0:
                // Flat - no shadow
                shadow = "none";
                break;
            case 1:
                // Low elevation - subtle shadow
                shadow = "0 2px 4px rgba(0, 0, 0, 0.04)";
                break;
            case 2:
                // Medium elevation - default card shadow (matches OUTER_SHADOW_LIGHT)
                shadow = NeumorphismShadows::OUTER_SHADOW_LIGHT;
                break;
            case 3:
                // High elevation - hover/focus state
                shadow = "0 8px 24px rgba(0, 0, 0, 0.12)";
                break;
        }
    }
    
    return QString(R"(
        /* Card elevation level %1 - Requirements: VE2.5-VE2.7 */
        box-shadow: %2;
    )").arg(level).arg(shadow);
}

// === CONTEXT MENU STYLES ===
// Requirements: CM1.1-CM1.9

QString StyleEngine::contextMenuStyle(bool isDark) {
    // Get theme-appropriate values from ContextMenuStyle struct
    const char* bgColor = isDark 
        ? ContextMenuStyle::BG_DARK 
        : ContextMenuStyle::BG_LIGHT;
    
    const char* borderColor = isDark 
        ? ContextMenuStyle::BORDER_DARK 
        : ContextMenuStyle::BORDER_LIGHT;
    
    const char* shadowValue = isDark 
        ? ContextMenuStyle::SHADOW_DARK 
        : ContextMenuStyle::SHADOW_LIGHT;
    
    int borderRadius = ContextMenuStyle::BORDER_RADIUS;
    
    // Use glassmorphism blur for backdrop effect
    int blurValue = GlassmorphismPalette::BLUR_FLOATING;
    
    // Fallback solid colors for browsers without backdrop-filter support
    const char* fallbackBg = isDark ? "#1F1F1F" : "#FFFFFF";
    
    return QString(R"(
        /* Context menu style - Requirements: CM1.1-CM1.9 */
        QMenu {
            background-color: %1;
            backdrop-filter: blur(%5px);
            -webkit-backdrop-filter: blur(%5px);
            border: 1px solid %2;
            border-radius: %4px;
            box-shadow: %3;
            padding: 4px 0px;
        }
        
        /* Fallback for browsers without backdrop-filter support */
        @supports not (backdrop-filter: blur(%5px)) {
            QMenu {
                background-color: %6;
            }
        }
    )").arg(bgColor).arg(borderColor).arg(shadowValue).arg(borderRadius).arg(blurValue).arg(fallbackBg);
}

QString StyleEngine::contextMenuItemStyle(bool isDark) {
    // Get theme-appropriate hover colors from ContextMenuStyle struct
    const char* hoverBg = isDark 
        ? ContextMenuStyle::HOVER_DARK 
        : ContextMenuStyle::HOVER_LIGHT;
    
    // Get text colors for menu items
    QString textColor = primaryText(isDark);
    QString textSecondary = secondaryText(isDark);
    
    return QString(R"(
        /* Context menu item style - Requirements: CM1.8-CM1.9 */
        QMenu::item {
            color: %1;
            padding: 8px 16px;
            margin: 2px 4px;
            border-radius: 6px;
        }
        
        QMenu::item:hover {
            background-color: %2;
        }
        
        QMenu::item:selected {
            background-color: %2;
        }
        
        QMenu::item:disabled {
            color: %3;
        }
        
        QMenu::separator {
            height: 1px;
            background-color: %4;
            margin: 4px 8px;
        }
    )").arg(textColor).arg(hoverBg).arg(textSecondary).arg(borderColor(isDark));
}

// === TOOLTIP STYLES ===
// Requirements: CM2.1-CM2.6

QString StyleEngine::tooltipStyle(bool isDark) {
    // Get theme-appropriate values from TooltipStyle struct
    // Tooltips use inverted colors for maximum contrast:
    // - Light theme: dark background with white text (CM2.1)
    // - Dark theme: light background with dark text (CM2.2)
    const char* bgColor = isDark 
        ? TooltipStyle::BG_DARK 
        : TooltipStyle::BG_LIGHT;
    
    const char* textColor = isDark 
        ? TooltipStyle::TEXT_DARK 
        : TooltipStyle::TEXT_LIGHT;
    
    // Padding and border radius from TooltipStyle constants (CM2.3, CM2.4)
    int paddingV = TooltipStyle::PADDING_V;   // 8px vertical
    int paddingH = TooltipStyle::PADDING_H;   // 12px horizontal
    int borderRadius = TooltipStyle::BORDER_RADIUS;  // 6px
    
    // Animation timings for appear/fade (CM2.5, CM2.6)
    // Note: These are defined in AnimationConfig but applied via CSS transitions
    // appearDelay = AnimationConfig::TOOLTIP_APPEAR (300ms)
    // fadeDuration = AnimationConfig::TOOLTIP_FADE (150ms)
    
    return QString(R"(
        /* Tooltip style - Requirements: CM2.1-CM2.6 */
        QToolTip {
            background-color: %1;
            color: %2;
            padding: %3px %4px;
            border-radius: %5px;
            border: none;
            font-family: %6;
            font-size: %7px;
        }
    )").arg(bgColor)
       .arg(textColor)
       .arg(paddingV)
       .arg(paddingH)
       .arg(borderRadius)
       .arg(Typography::FONT_FAMILY)
       .arg(Typography::FONT_SIZE_SM);
}

// === TOAST NOTIFICATION STYLES ===
// Requirements: NT1.1-NT1.10, NT2.1-NT2.4

QString StyleEngine::toastStyle(bool isDark, ToastType type) {
    // Position offset from screen edges (NT1.1)
    int positionOffset = ToastStyle::POSITION_OFFSET;  // 48px
    
    // Get theme-appropriate background and text colors
    // Light theme: dark background for high contrast (NT1.2)
    // Dark theme: light background for high contrast (NT1.3)
    const char* bgColor = isDark 
        ? ToastStyle::BG_DARK 
        : ToastStyle::BG_LIGHT;
    
    const char* textColor = isDark 
        ? ToastStyle::TEXT_DARK 
        : ToastStyle::TEXT_LIGHT;
    
    // Get border color based on toast type (NT1.7-NT1.10)
    const char* borderColor;
    switch (type) {
        case ToastType::Success:
            borderColor = ToastStyle::BORDER_SUCCESS;  // #66BB6A (NT1.7)
            break;
        case ToastType::Error:
            borderColor = ToastStyle::BORDER_ERROR;    // #EF5350 (NT1.8)
            break;
        case ToastType::Warning:
            borderColor = ToastStyle::BORDER_WARNING;  // #FFD54F (NT1.9)
            break;
        case ToastType::Info:
        default:
            borderColor = ToastStyle::BORDER_INFO;     // #5DADE2 (NT1.10)
            break;
    }
    
    // Border width for type indicator
    int borderWidth = ToastStyle::BORDER_WIDTH;  // 4px
    
    // Animation timings (NT1.4-NT1.6)
    int entryDuration = AnimationConfig::TOAST_ENTRY;    // 300ms (NT1.4)
    int visibleDuration = AnimationConfig::TOAST_VISIBLE; // 4000ms (NT1.5)
    int exitDuration = AnimationConfig::TOAST_EXIT;      // 300ms (NT1.6)
    
    // Z-index for notifications layer
    int zIndex = ZIndexLayers::NOTIFICATIONS;  // 10000
    
    return QString(R"(
        /* Toast notification style - Requirements: NT1.1-NT1.10 */
        /* Position: bottom-right corner, %1px from edges (NT1.1) */
        position: fixed;
        bottom: %1px;
        right: %1px;
        z-index: %7;
        
        /* High contrast background (NT1.2-NT1.3) */
        background-color: %2;
        color: %3;
        
        /* Left border indicator by type (NT1.7-NT1.10) */
        border-left: %5px solid %4;
        border-radius: 8px;
        
        /* Padding and typography */
        padding: 12px 16px;
        font-family: %8;
        font-size: %9px;
        
        /* Shadow for elevation */
        box-shadow: 0 4px 12px rgba(0, 0, 0, 0.15);
        
        /* Min/max width for readability */
        min-width: 280px;
        max-width: 400px;
        
        /* Animation timing reference (applied via QPropertyAnimation):
         * Entry: slideIn from right + fadeIn, %6ms (NT1.4)
         * Visible: %10ms (NT1.5)
         * Exit: slideOut to right + fadeOut, %11ms (NT1.6)
         */
    )").arg(positionOffset)
       .arg(bgColor)
       .arg(textColor)
       .arg(borderColor)
       .arg(borderWidth)
       .arg(entryDuration)
       .arg(zIndex)
       .arg(Typography::FONT_FAMILY)
       .arg(Typography::FONT_SIZE_BASE)
       .arg(visibleDuration)
       .arg(exitDuration);
}

QString StyleEngine::snackbarButtonStyle(bool isDark) {
    // Get theme-appropriate button color
    // Light theme toast has dark background, so use bright blue (NT2.1)
    // Dark theme toast has light background, so use darker blue (NT2.2)
    const char* buttonColor = isDark 
        ? SnackbarButton::COLOR_DARK   // #5DADE2 for dark theme toast (light bg)
        : SnackbarButton::COLOR_LIGHT; // #1D88E5 for light theme toast (dark bg)
    
    // Font weight for emphasis
    int fontWeight = SnackbarButton::FONT_WEIGHT;  // 600
    
    return QString(R"(
        /* Snackbar action button style - Requirements: NT2.1-NT2.4 */
        QPushButton {
            background-color: transparent;
            color: %1;
            border: none;
            padding: 4px 8px;
            font-weight: %2;
            font-size: %3px;
            text-transform: uppercase;
        }
        
        /* Hover: slight opacity change (NT2.3) */
        QPushButton:hover {
            opacity: 0.8;
            background-color: rgba(255, 255, 255, 0.1);
        }
        
        /* Pressed state */
        QPushButton:pressed {
            opacity: 0.6;
        }
    )").arg(buttonColor)
       .arg(fontWeight)
       .arg(Typography::FONT_SIZE_SM);
}

// === ACCESSIBILITY STYLES ===
// Requirements: AC1.1-AC1.4, AC2.1-AC2.4, AC3.1-AC3.4

QString StyleEngine::focusIndicatorStyle(bool isDark) {
    // Get theme-appropriate focus color from FocusIndicators struct
    // Light theme: #1D88E5 blue (AC1.1)
    // Dark theme: #5DADE2 light blue (AC1.2)
    const char* focusColor = isDark 
        ? FocusIndicators::COLOR_DARK 
        : FocusIndicators::COLOR_LIGHT;
    
    // Focus indicator dimensions
    int borderWidth = FocusIndicators::BORDER_WIDTH;  // 2px (AC1.1-AC1.2)
    int offset = FocusIndicators::OFFSET;             // 4px offset from element edge
    
    return QString(R"(
        /* Focus indicator style - Requirements: AC1.1-AC1.4 */
        /* 2px solid border with 4px offset (AC1.1-AC1.2) */
        /* Never uses outline: none without replacement (AC1.3) */
        /* Logical focus order: left-to-right, top-to-bottom (AC1.4) */
        
        *:focus {
            outline: %2px solid %1;
            outline-offset: %3px;
        }
        
        /* Alternative focus style using box-shadow for elements that don't support outline-offset */
        *:focus-visible {
            outline: %2px solid %1;
            outline-offset: %3px;
            box-shadow: 0 0 0 %3px rgba(29, 136, 229, 0.2);
        }
        
        /* Ensure buttons and inputs have visible focus */
        QPushButton:focus,
        QLineEdit:focus,
        QTextEdit:focus,
        QComboBox:focus,
        QSpinBox:focus,
        QCheckBox:focus,
        QRadioButton:focus {
            border: %2px solid %1;
            outline: none;
        }
        
        /* List items focus */
        QListWidget::item:focus,
        QTreeWidget::item:focus,
        QTableWidget::item:focus {
            border: %2px solid %1;
        }
    )").arg(focusColor)
       .arg(borderWidth)
       .arg(offset);
}

QString StyleEngine::reducedMotionStyle() {
    // CSS for @media (prefers-reduced-motion: reduce)
    // Requirements: AC2.1-AC2.4
    
    return QString(R"(
        /* Reduced motion support - Requirements: AC2.1-AC2.4 */
        /* All animations have duration 0.01ms (AC2.1) */
        /* Animation iteration count is 1 (AC2.2) */
        /* Essential transitions preserved (color, size changes) (AC2.3) */
        /* Functionality works without motion (AC2.4) */
        
        @media (prefers-reduced-motion: reduce) {
            *,
            *::before,
            *::after {
                /* Disable all animations (AC2.1) */
                animation-duration: 0.01ms !important;
                animation-iteration-count: 1 !important;
                
                /* Disable transitions except essential ones (AC2.3) */
                transition-duration: 0.01ms !important;
            }
            
            /* Preserve essential transitions for usability (AC2.3) */
            /* Color changes are still allowed for feedback */
            *:hover,
            *:focus,
            *:active {
                transition-property: background-color, color, border-color, opacity !important;
                transition-duration: 0.01ms !important;
            }
        }
        
        /* Qt-specific reduced motion handling */
        /* Note: Qt animations should check QStyleHints::animationsEnabled() */
        /* This CSS provides fallback for web-based components */
    )");
}

QString StyleEngine::highContrastAdjustments() {
    // CSS for high contrast mode adjustments
    // Requirements: AC3.1-AC3.4
    
    // Get values from HighContrastMode struct
    int borderThickness = HighContrastMode::BORDER_THICKNESS;  // 2px (AC3.1)
    int touchTargetSize = HighContrastMode::TOUCH_TARGET_SIZE; // 56px (AC3.4)
    
    return QString(R"(
        /* High contrast mode adjustments - Requirements: AC3.1-AC3.4 */
        /* Border thickness increased to 2px (AC3.1) */
        /* Darker text colors for readability (AC3.2) */
        /* Increased shadow effects (AC3.3) */
        /* Touch targets increased to 56x56px (AC3.4) */
        
        @media (prefers-contrast: more), (-ms-high-contrast: active) {
            /* Increased border thickness (AC3.1) */
            *,
            QPushButton,
            QLineEdit,
            QTextEdit,
            QComboBox,
            QFrame {
                border-width: %1px !important;
            }
            
            /* Darker text colors for better readability (AC3.2) */
            * {
                color: #000000 !important;
            }
            
            /* Dark theme high contrast text */
            .dark-theme * {
                color: #FFFFFF !important;
            }
            
            /* Increased shadow effects for better visibility (AC3.3) */
            *[class*="card"],
            *[class*="panel"],
            *[class*="dialog"] {
                box-shadow: 0 4px 16px rgba(0, 0, 0, 0.3) !important;
            }
            
            /* Increased touch targets (AC3.4) */
            QPushButton,
            QToolButton,
            QCheckBox,
            QRadioButton {
                min-width: %2px !important;
                min-height: %2px !important;
            }
            
            /* Ensure icons and interactive elements meet minimum size */
            *[class*="icon"],
            *[class*="button"] {
                min-width: %2px !important;
                min-height: %2px !important;
            }
        }
        
        /* Windows High Contrast Mode specific */
        @media (-ms-high-contrast: active) {
            /* Use system colors for maximum compatibility */
            * {
                forced-color-adjust: none;
            }
            
            QPushButton {
                background-color: ButtonFace !important;
                color: ButtonText !important;
                border: %1px solid ButtonText !important;
            }
            
            QPushButton:hover {
                background-color: Highlight !important;
                color: HighlightText !important;
            }
            
            QLineEdit,
            QTextEdit {
                background-color: Window !important;
                color: WindowText !important;
                border: %1px solid WindowText !important;
            }
        }
    )").arg(borderThickness)
       .arg(touchTargetSize);
}

// === TYPOGRAPHY STYLES ===
// Requirements: TY1.1-TY1.6, TY2.1-TY2.6

QString StyleEngine::fontSmoothingStyle() {
    // Font smoothing is handled natively by Qt's font rendering engine.
    // Qt doesn't support CSS properties like -webkit-font-smoothing, -moz-osx-font-smoothing, text-rendering.
    // These are web browser CSS properties that don't work in Qt's stylesheet system.
    // 
    // Requirements TY1.1-TY1.3 are satisfied by Qt's native font rendering:
    // - TY1.1: Qt uses platform-native font smoothing (equivalent to antialiased)
    // - TY1.2: Qt uses platform-native font smoothing on macOS (equivalent to grayscale)
    // - TY1.3: Qt uses optimized text rendering by default
    //
    // The FontSmoothing struct constants are kept for documentation purposes.
    
    return QString();  // Return empty - Qt handles font smoothing natively
}

QString StyleEngine::textHierarchyStyle(TextLevel level) {
    // Get text hierarchy values from TextHierarchy struct
    // Requirements: TY2.1-TY2.5
    
    int fontSize;
    int fontWeight;
    double letterSpacing;
    QString levelName;
    
    switch (level) {
        case TextLevel::Heading:
            // Heading: 28px, weight 600, tracking -0.5px (TY2.1)
            fontSize = TextHierarchy::HEADING_SIZE;
            fontWeight = TextHierarchy::HEADING_WEIGHT;
            letterSpacing = TextHierarchy::HEADING_TRACKING;
            levelName = "Heading";
            break;
            
        case TextLevel::Title:
            // Title: 18px, weight 600, tracking -0.3px (TY2.2)
            fontSize = TextHierarchy::TITLE_SIZE;
            fontWeight = TextHierarchy::TITLE_WEIGHT;
            letterSpacing = TextHierarchy::TITLE_TRACKING;
            levelName = "Title";
            break;
            
        case TextLevel::Body:
            // Body: 14px, weight 400, tracking 0px (TY2.3)
            fontSize = TextHierarchy::BODY_SIZE;
            fontWeight = TextHierarchy::BODY_WEIGHT;
            letterSpacing = TextHierarchy::BODY_TRACKING;
            levelName = "Body";
            break;
            
        case TextLevel::Label:
            // Label: 12px, weight 500, tracking 0.5px (TY2.4)
            fontSize = TextHierarchy::LABEL_SIZE;
            fontWeight = TextHierarchy::LABEL_WEIGHT;
            letterSpacing = TextHierarchy::LABEL_TRACKING;
            levelName = "Label";
            break;
            
        case TextLevel::Small:
        default:
            // Small: 11px, weight 400, tracking 0.3px (TY2.5)
            fontSize = TextHierarchy::SMALL_SIZE;
            fontWeight = TextHierarchy::SMALL_WEIGHT;
            letterSpacing = TextHierarchy::SMALL_TRACKING;
            levelName = "Small";
            break;
    }
    
    return QString(R"(
        /* Text hierarchy style: %4 - Requirements: TY2.1-TY2.5 */
        font-family: %5;
        font-size: %1px;
        font-weight: %2;
        letter-spacing: %3px;
    )").arg(fontSize)
       .arg(fontWeight)
       .arg(letterSpacing, 0, 'f', 1)
       .arg(levelName)
       .arg(Typography::FONT_FAMILY);
}

QString StyleEngine::linkHoverStyle(bool isDark) {
    // Get theme-appropriate glow effect from LinkGlow struct
    // Requirements: TY2.6
    
    const char* glowEffect = isDark 
        ? LinkGlow::GLOW_DARK   // text-shadow: 0 0 8px rgba(93, 173, 226, 0.3)
        : LinkGlow::GLOW_LIGHT; // text-shadow: 0 0 8px rgba(29, 136, 229, 0.2)
    
    // Get accent color for link styling
    const char* linkColor = ThemePalette::ACCENT_PRIMARY;  // #2AABEE
    const char* linkHoverColor = ThemePalette::ACCENT_HOVER;  // #229ED9
    
    return QString(R"(
        /* Link hover style with glow effect - Requirements: TY2.6 */
        a, .link {
            color: %1;
            text-decoration: none;
            transition: color %4ms ease-out, text-shadow %4ms ease-out;
        }
        
        a:hover, .link:hover {
            color: %2;
            %3;
        }
        
        a:active, .link:active {
            color: %5;
        }
    )").arg(linkColor)
       .arg(linkHoverColor)
       .arg(glowEffect)
       .arg(AnimationConfig::HOVER_DURATION)
       .arg(ThemePalette::ACCENT_PRESSED);
}


// === BUTTON ANIMATION STYLES ===
// Requirements: MI1.1-MI1.6

QString StyleEngine::primaryButtonWithBounceStyle(bool isDark) {
    Q_UNUSED(isDark);
    
    // Get animation timing from AnimationConfig
    int bounceDuration = AnimationConfig::BOUNCE_DURATION;  // 200ms (MI1.6)
    
    // Note: Qt stylesheets don't support CSS transforms directly.
    // This style provides the base button styling with transition hints.
    // Actual bounce animation is implemented via QPropertyAnimation in BounceButton class.
    
    return QString(R"(
        /* Primary button with bounce animation - Requirements: MI1.5-MI1.6 */
        /* Note: Bounce animation (scale 1 → 1.05 → 1) is implemented via QPropertyAnimation */
        /* Duration: %1ms (MI1.6) */
        
        QPushButton {
            background-color: %2;
            color: #FFFFFF;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: %3;
            font-size: %4px;
        }
        
        QPushButton:hover {
            background-color: %5;
            /* Bounce animation applied via QPropertyAnimation */
        }
        
        QPushButton:pressed {
            background-color: %6;
        }
        
        QPushButton:disabled {
            background-color: #3D4D5C;
            color: #6C7883;
        }
    )").arg(bounceDuration)
       .arg(ThemePalette::ACCENT_PRIMARY)
       .arg(Typography::FONT_WEIGHT_MEDIUM)
       .arg(Typography::FONT_SIZE_BASE)
       .arg(ThemePalette::ACCENT_HOVER)
       .arg(ThemePalette::ACCENT_PRESSED);
}

QString StyleEngine::rippleEffectStyle(bool isDark) {
    // Get ripple color based on theme (MI1.3-MI1.4)
    const char* rippleColor = isDark 
        ? RippleColors::RIPPLE_DARK   // rgba(93, 173, 226, 0.4) (MI1.4)
        : RippleColors::RIPPLE_LIGHT; // rgba(29, 136, 229, 0.3) (MI1.3)
    
    // Get animation timing from AnimationConfig
    int rippleDuration = AnimationConfig::RIPPLE_DURATION;  // 600ms (MI1.2)
    
    // Note: This CSS is for reference/documentation.
    // Actual ripple effect is implemented via QPainter in RippleEffect class.
    
    return QString(R"(
        /* Ripple effect style - Requirements: MI1.1-MI1.4 */
        /* Radial gradient from cursor position (MI1.1) */
        /* Duration: %1ms, ease-out (MI1.2) */
        /* Color: %2 */
        
        /* Note: Ripple effect is implemented via QPainter in RippleEffect class */
        /* This CSS provides styling hints for the ripple container */
        
        .ripple-container {
            position: absolute;
            top: 0;
            left: 0;
            right: 0;
            bottom: 0;
            overflow: hidden;
            pointer-events: none;
        }
        
        .ripple {
            position: absolute;
            border-radius: 50%%;
            background: radial-gradient(circle, %2 0%%, transparent 70%%);
            transform: scale(0);
            animation: ripple-animation %1ms ease-out forwards;
        }
        
        @keyframes ripple-animation {
            to {
                transform: scale(4);
                opacity: 0;
            }
        }
    )").arg(rippleDuration)
       .arg(rippleColor);
}


// === MESSAGE LIST STYLES ===
// Requirements: MS10.1-MS10.7

QString StyleEngine::messageListStyle(bool isDark) {
    // Theme-appropriate colors based on design document ThemeColors
    // Light theme: #FAFBFC background, rgba(29, 136, 229, 0.08) selection, rgba(0, 0, 0, 0.04) hover
    // Dark theme: #0E1621 background (Telegram dark), rgba(93, 173, 226, 0.12) selection, rgba(93, 173, 226, 0.04) hover
    
    QString bgColor = isDark ? "#0E1621" : "#FAFBFC";
    QString hoverBg = isDark ? "rgba(93, 173, 226, 0.04)" : "rgba(0, 0, 0, 0.04)";
    QString selectedBg = isDark ? "rgba(93, 173, 226, 0.12)" : "rgba(29, 136, 229, 0.08)";
    QString scrollHandleColor = isDark ? "#3D4D5C" : "#C4C4C4";
    QString scrollHandleHover = isDark ? "#4D5D6C" : "#A0A0A0";
    
    return QString(R"(
        /* Message list style - Requirements: MS10.1-MS10.7 */
        
        /* MS10.1: Theme-appropriate background color */
        /* MS10.2: No border, 8px vertical padding */
        QListWidget#messageList {
            background-color: %1;
            border: none;
            padding: 8px 0px;
        }
        
        /* MS10.3: Transparent item background */
        QListWidget#messageList::item {
            background-color: transparent;
            border: none;
            outline: none;
        }
        
        /* MS10.4: Subtle hover background */
        QListWidget#messageList::item:hover {
            background-color: %2;
        }
        
        /* MS10.5: Selection background without outline */
        QListWidget#messageList::item:selected {
            background-color: %3;
            outline: none;
        }
        
        /* MS10.6: Vertical scrollbar - 8px width with rounded handle */
        QListWidget#messageList QScrollBar:vertical {
            background-color: transparent;
            width: 8px;
            margin: 0;
        }
        
        QListWidget#messageList QScrollBar::handle:vertical {
            background-color: %4;
            border-radius: 4px;
            min-height: 30px;
        }
        
        QListWidget#messageList QScrollBar::handle:vertical:hover {
            background-color: %5;
        }
        
        QListWidget#messageList QScrollBar::add-line:vertical,
        QListWidget#messageList QScrollBar::sub-line:vertical {
            height: 0px;
        }
        
        QListWidget#messageList QScrollBar::add-page:vertical,
        QListWidget#messageList QScrollBar::sub-page:vertical {
            background: transparent;
        }
        
        /* MS10.7: Horizontal scrollbar hidden (height: 0px) */
        QListWidget#messageList QScrollBar:horizontal {
            height: 0px;
        }
    )").arg(bgColor, hoverBg, selectedBg, scrollHandleColor, scrollHandleHover);
}
