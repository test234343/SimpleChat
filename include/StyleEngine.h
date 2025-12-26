#ifndef STYLEENGINE_H
#define STYLEENGINE_H

// Undefine Windows ERROR macro if defined (conflicts with our constants)
#ifdef ERROR
#undef ERROR
#endif

#include <QString>

/**
 * @brief GlassmorphismPalette - Glassmorphism visual effects
 * 
 * Semi-transparent surfaces with backdrop blur for modern UI
 * Requirements: VE1.1-VE1.6
 */
struct GlassmorphismPalette {
    // Light Theme
    static constexpr const char* GLASS_FLOATING_LIGHT = "rgba(255, 255, 255, 0.95)";
    static constexpr const char* GLASS_TOOLTIP_LIGHT = "rgba(255, 255, 255, 0.90)";
    static constexpr const char* GLASS_MODAL_LIGHT = "rgba(250, 251, 252, 0.85)";
    
    // Dark Theme
    static constexpr const char* GLASS_FLOATING_DARK = "rgba(31, 31, 31, 0.95)";
    static constexpr const char* GLASS_TOOLTIP_DARK = "rgba(26, 26, 26, 0.90)";
    static constexpr const char* GLASS_MODAL_DARK = "rgba(18, 18, 18, 0.85)";
    
    // Blur values (px)
    static constexpr int BLUR_FLOATING = 10;
    static constexpr int BLUR_TOOLTIP = 8;
    static constexpr int BLUR_MODAL = 12;
};

/**
 * @brief NeumorphismShadows - Soft shadows for depth effect
 * 
 * Inner and outer shadows for neumorphism design
 * Requirements: VE2.1-VE2.4
 */
struct NeumorphismShadows {
    // Light Theme
    static constexpr const char* INNER_SHADOW_LIGHT = "inset 0 1px 2px rgba(255, 255, 255, 0.3)";
    static constexpr const char* OUTER_SHADOW_LIGHT = "0 4px 12px rgba(0, 0, 0, 0.08)";
    
    // Dark Theme
    static constexpr const char* INNER_SHADOW_DARK = "inset 0 1px 2px rgba(0, 0, 0, 0.3)";
    static constexpr const char* OUTER_SHADOW_DARK = "0 4px 12px rgba(0, 0, 0, 0.2)";
};

/**
 * @brief ZIndexLayers - Z-index layering system
 * 
 * Consistent z-index values for proper element stacking
 * Requirements: VE3.1-VE3.5
 */
struct ZIndexLayers {
    static constexpr int BASE = 0;              // Main content (Level 0)
    static constexpr int CARDS = 10;            // Message bubbles, contact items (Level 1)
    static constexpr int FLOATING = 100;        // Floating menu, tooltips (Level 2)
    static constexpr int MODALS = 1000;         // Dialog boxes, settings (Level 3)
    static constexpr int NOTIFICATIONS = 10000; // Toasts, alerts (Level 4)
};

/**
 * @brief ThemePalette - Telegram-style color palette
 * 
 * Dark theme inspired by Telegram Desktop dark mode
 * Light theme inspired by Telegram Desktop light mode
 */
struct ThemePalette {
    // === DARK THEME (Telegram Night Mode) ===
    static constexpr const char* DARK_PRIMARY_BG = "#17212B";      // Main background
    static constexpr const char* DARK_SECONDARY_BG = "#0E1621";    // Sidebar background
    static constexpr const char* DARK_SURFACE = "#1F2936";         // Cards, inputs
    static constexpr const char* DARK_BORDER = "#1F2936";          // Borders (subtle)
    static constexpr const char* DARK_TEXT_PRIMARY = "#FFFFFF";    // Primary text
    static constexpr const char* DARK_TEXT_SECONDARY = "#6C7883"; // Secondary text
    static constexpr const char* DARK_HOVER = "#202B36";           // Hover state
    static constexpr const char* DARK_SELECTED = "#2B5278";        // Selected item
    
    // === LIGHT THEME (Redesigned) ===
    static constexpr const char* LIGHT_PRIMARY_BG = "#FFFFFF";     // Чистый белый для области сообщений
    static constexpr const char* LIGHT_SECONDARY_BG = "#F7F7F8";   // Светло-серый для боковой панели
    static constexpr const char* LIGHT_SURFACE = "#FFFFFF";        // Белый для карточек
    static constexpr const char* LIGHT_SURFACE_INPUT = "#F0F0F0";  // Серый для полей ввода
    static constexpr const char* LIGHT_BORDER = "#E5E5E5";         // Границы
    static constexpr const char* LIGHT_TEXT_PRIMARY = "#1A1A1A";   // Основной текст (почти чёрный)
    static constexpr const char* LIGHT_TEXT_SECONDARY = "#8E8E93"; // Вторичный текст (серый)
    static constexpr const char* LIGHT_HOVER = "#EBEBEB";          // Hover состояние
    static constexpr const char* LIGHT_SELECTED = "#2AABEE20";     // Выделение (полупрозрачный акцент)

    // === TELEGRAM ACCENT COLORS ===
    static constexpr const char* ACCENT_PRIMARY = "#2AABEE";       // Telegram blue
    static constexpr const char* ACCENT_HOVER = "#229ED9";         // Darker blue
    static constexpr const char* ACCENT_PRESSED = "#1E8AC7";       // Even darker
    static constexpr const char* ACCENT_LIGHT = "#6EC9F7";         // Light blue
    
    // === MESSAGE BUBBLES ===
    static constexpr const char* MSG_OUTGOING_DARK = "#2B5278";    // Outgoing message (dark)
    static constexpr const char* MSG_INCOMING_DARK = "#182533";    // Incoming message (dark)
    static constexpr const char* MSG_OUTGOING_LIGHT = "#DCFFC8";   // Outgoing message (light) - зеленоватый (как Telegram)
    static constexpr const char* MSG_INCOMING_LIGHT = "#FFFFFF";   // Incoming message (light)
    
    // === STATUS COLORS ===
    static constexpr const char* SUCCESS = "#5DC452";              // Online, success
    static constexpr const char* ERROR_COLOR = "#E53935";          // Error, destructive
    static constexpr const char* WARNING = "#FFA726";              // Warning
    static constexpr const char* INFO = "#2AABEE";                 // Info (same as accent)
    static constexpr const char* ONLINE = "#5DC452";               // Online indicator
    static constexpr const char* OFFLINE = "#6C7883";              // Offline indicator
};

/**
 * @brief Typography - Telegram-style typography
 */
struct Typography {
    // Telegram uses system fonts
    static constexpr const char* FONT_FAMILY = "'Segoe UI', 'SF Pro Text', 'Roboto', sans-serif";
    
    // Font sizes (Telegram-like)
    static constexpr int FONT_SIZE_XS = 11;
    static constexpr int FONT_SIZE_SM = 12;
    static constexpr int FONT_SIZE_BASE = 13;    // Telegram uses smaller base
    static constexpr int FONT_SIZE_LG = 14;
    static constexpr int FONT_SIZE_XL = 15;
    static constexpr int FONT_SIZE_2XL = 17;
    static constexpr int FONT_SIZE_TITLE = 20;

    // Font weights
    static constexpr int FONT_WEIGHT_NORMAL = 400;
    static constexpr int FONT_WEIGHT_MEDIUM = 500;
    static constexpr int FONT_WEIGHT_SEMIBOLD = 600;
    static constexpr int FONT_WEIGHT_BOLD = 700;
};

/**
 * @brief AnimationConfig - Smooth Telegram-like animations
 * 
 * Extended with micro-interaction timings
 * Requirements: MI1-MI4
 */
struct AnimationConfig {
    // === EXISTING DURATIONS (ms) ===
    static constexpr int HOVER_DURATION = 100;           // Fast hover
    static constexpr int STATE_CHANGE_DURATION = 150;    // State changes
    static constexpr int THEME_TRANSITION_DURATION = 200;
    static constexpr int MESSAGE_APPEAR_DURATION = 150;

    // === MICRO-INTERACTION DURATIONS (ms) ===
    // Button interactions (MI1)
    static constexpr int RIPPLE_DURATION = 600;          // Ripple effect duration
    static constexpr int BOUNCE_DURATION = 200;          // Bounce animation for buttons
    
    // Message animations (MI2)
    static constexpr int MESSAGE_ENTRANCE = 300;         // Message slideUp + fadeIn
    static constexpr int TYPING_DOT_DELAY = 200;         // Delay between typing dots
    static constexpr int REACTION_DURATION = 1000;       // Reaction float up + fade out
    
    // Loading states (MI3)
    static constexpr int SKELETON_DURATION = 1500;       // Skeleton shimmer cycle
    static constexpr int PROGRESS_DURATION = 2500;       // Progress bar animation
    
    // Status animations (MI4)
    static constexpr int STATUS_TRANSITION = 300;        // Status color transition
    static constexpr int TYPING_PULSE = 500;             // Typing indicator pulse
    
    // Feedback animations
    static constexpr int SUCCESS_BOUNCE = 300;           // Success checkmark bounce
    static constexpr int ERROR_SHAKE = 600;              // Error shake animation
    
    // Toast notifications
    static constexpr int TOAST_ENTRY = 300;              // Toast slide in
    static constexpr int TOAST_VISIBLE = 4000;           // Toast visible duration
    static constexpr int TOAST_EXIT = 300;               // Toast slide out
    
    // Tooltips
    static constexpr int TOOLTIP_APPEAR = 300;           // Tooltip appear delay
    static constexpr int TOOLTIP_FADE = 150;             // Tooltip fade duration
    
    // Touch/gesture interactions
    static constexpr int LONG_PRESS = 500;               // Long press detection
    static constexpr int TOUCH_FEEDBACK = 200;           // Touch visual feedback

    // === EASING FUNCTIONS ===
    static constexpr const char* EASE_OUT = "ease-out";
    static constexpr const char* EASE_IN = "ease-in";
    static constexpr const char* EASE_IN_OUT = "ease-in-out";
    static constexpr const char* SPRING = "cubic-bezier(0.34, 1.56, 0.64, 1)";  // Spring/bounce easing
};

/**
 * @brief RippleColors - Ripple effect colors for button interactions
 * 
 * Theme-aware ripple colors for click feedback
 * Requirements: MI1.3-MI1.4
 */
struct RippleColors {
    static constexpr const char* RIPPLE_LIGHT = "rgba(29, 136, 229, 0.3)";   // Light theme ripple
    static constexpr const char* RIPPLE_DARK = "rgba(93, 173, 226, 0.4)";    // Dark theme ripple
};

/**
 * @brief StatusColors - Status indicator colors with color psychology
 * 
 * Theme-aware colors for user status indicators:
 * - Online (green): available, positive
 * - Away (yellow): caution, not immediately available
 * - Offline (gray): unavailable, neutral
 * - Do Not Disturb (red): stop, urgent
 * Requirements: CP2.1-CP2.5
 */
struct StatusColors {
    // Online - green = available, positive
    static constexpr const char* ONLINE_LIGHT = "#34A853";
    static constexpr const char* ONLINE_DARK = "#66BB6A";
    
    // Away - yellow = caution, not immediately available
    static constexpr const char* AWAY_LIGHT = "#FBBC04";
    static constexpr const char* AWAY_DARK = "#FFD54F";
    
    // Offline - gray = unavailable, neutral
    static constexpr const char* OFFLINE_LIGHT = "#9AA0A6";
    static constexpr const char* OFFLINE_DARK = "#808080";
    
    // Do Not Disturb - red = stop, urgent
    static constexpr const char* DND_LIGHT = "#EA4335";
    static constexpr const char* DND_DARK = "#EF5350";
    
    // Indicator size (px)
    static constexpr int INDICATOR_SIZE = 8;
};

/**
 * @brief FeedbackColors - Colors for success, error, warning, and info states
 * 
 * Theme-aware colors for user feedback:
 * - Success (green): positive outcome, completion
 * - Error (red): failure, requires attention
 * - Warning (yellow): caution, potential issue
 * - Info (blue): informational, neutral
 * Requirements: CP3.1-CP3.6
 */
struct FeedbackColors {
    // Success - green = positive outcome
    static constexpr const char* SUCCESS_LIGHT = "#34A853";
    static constexpr const char* SUCCESS_DARK = "#66BB6A";
    
    // Error - red = failure, requires attention
    static constexpr const char* ERROR_LIGHT = "#EA4335";
    static constexpr const char* ERROR_DARK = "#EF5350";
    
    // Warning - yellow = caution, potential issue
    static constexpr const char* WARNING_LIGHT = "#FBBC04";
    static constexpr const char* WARNING_DARK = "#FFD54F";
    
    // Info - blue = informational, neutral
    static constexpr const char* INFO_LIGHT = "#1D88E5";
    static constexpr const char* INFO_DARK = "#5DADE2";
};

/**
 * @brief FontSmoothing - Font rendering optimization settings
 * 
 * CSS properties for crisp, readable text rendering across platforms.
 * Dark theme adjustments for improved readability on dark backgrounds.
 * Requirements: TY1.1-TY1.6
 */
struct FontSmoothing {
    // Font smoothing CSS properties
    static constexpr const char* WEBKIT_SMOOTHING = "-webkit-font-smoothing: antialiased";
    static constexpr const char* MOZ_SMOOTHING = "-moz-osx-font-smoothing: grayscale";
    static constexpr const char* TEXT_RENDERING = "text-rendering: optimizeLegibility";
    
    // Dark theme adjustments for better readability
    static constexpr double DARK_LETTER_SPACING_ADJUST = 0.3;  // px - increased spacing for dark backgrounds
    static constexpr double DARK_LINE_HEIGHT = 1.6;            // Improved line height for dark theme
    static constexpr int DARK_FONT_WEIGHT_MIN = 400;           // Minimum font weight for dark theme
    static constexpr int DARK_FONT_WEIGHT_MAX = 500;           // Maximum font weight for dark theme
};

/**
 * @brief TextHierarchy - Text size and weight hierarchy
 * 
 * Consistent text styling for visual hierarchy:
 * - Heading: Large titles and headers
 * - Title: Section titles
 * - Body: Main content text
 * - Label: Form labels and captions
 * - Small: Fine print and metadata
 * Requirements: TY2.1-TY2.5
 */
struct TextHierarchy {
    // Heading - 28px, weight 600, tracking -0.5px
    static constexpr int HEADING_SIZE = 28;
    static constexpr int HEADING_WEIGHT = 600;
    static constexpr double HEADING_TRACKING = -0.5;  // px (letter-spacing)
    
    // Title - 18px, weight 600, tracking -0.3px
    static constexpr int TITLE_SIZE = 18;
    static constexpr int TITLE_WEIGHT = 600;
    static constexpr double TITLE_TRACKING = -0.3;  // px
    
    // Body - 14px, weight 400, tracking 0px
    static constexpr int BODY_SIZE = 14;
    static constexpr int BODY_WEIGHT = 400;
    static constexpr double BODY_TRACKING = 0.0;  // px
    
    // Label - 12px, weight 500, tracking 0.5px
    static constexpr int LABEL_SIZE = 12;
    static constexpr int LABEL_WEIGHT = 500;
    static constexpr double LABEL_TRACKING = 0.5;  // px
    
    // Small - 11px, weight 400, tracking 0.3px
    static constexpr int SMALL_SIZE = 11;
    static constexpr int SMALL_WEIGHT = 400;
    static constexpr double SMALL_TRACKING = 0.3;  // px
};

/**
 * @brief LinkGlow - Glow effect for links on hover
 * 
 * Theme-aware text-shadow for link hover states
 * Requirements: TY2.6
 */
struct LinkGlow {
    static constexpr const char* GLOW_LIGHT = "text-shadow: 0 0 8px rgba(29, 136, 229, 0.2)";
    static constexpr const char* GLOW_DARK = "text-shadow: 0 0 8px rgba(93, 173, 226, 0.3)";
};

/**
 * @brief TouchTargets - Minimum touch target sizes for accessibility
 * 
 * Ensures interactive elements are large enough for touch interaction.
 * Based on Apple iOS Human Interface Guidelines (48px minimum).
 * Requirements: GT1.1-GT1.3
 */
struct TouchTargets {
    static constexpr int MIN_SIZE = 48;            // Minimum touch target size (px) - Apple iOS standard
    static constexpr int MIN_GAP = 8;              // Minimum gap between touch targets (px)
    static constexpr int HIGH_CONTRAST_SIZE = 56;  // Increased size for high contrast/accessibility mode (px)
};

/**
 * @brief SwipeGestures - Swipe gesture configuration
 * 
 * Configuration for swipe-based interactions on messages and contacts.
 * Includes threshold for gesture recognition and action mappings.
 * Requirements: GT2.1-GT2.6
 */
struct SwipeGestures {
    static constexpr int THRESHOLD = 50;  // Minimum swipe distance to trigger action (px)
    
    // Message swipe actions
    static constexpr const char* SWIPE_RIGHT_ACTION = "reply";   // Swipe right on message = reply
    static constexpr const char* SWIPE_LEFT_ACTION = "delete";   // Swipe left on message = delete/archive
    
    // Contact swipe actions
    static constexpr const char* CONTACT_SWIPE_RIGHT = "mute";   // Swipe right on contact = mute
    static constexpr const char* CONTACT_SWIPE_LEFT = "delete";  // Swipe left on contact = delete
};

/**
 * @brief ContextMenuStyle - Context menu styling
 * 
 * Theme-aware styling for context menus with glassmorphism effect.
 * Includes background, border, shadow, and hover states.
 * Requirements: CM1.1-CM1.9
 */
struct ContextMenuStyle {
    // Light Theme
    static constexpr const char* BG_LIGHT = "rgba(255, 255, 255, 0.98)";
    static constexpr const char* BORDER_LIGHT = "#E8EAED";
    static constexpr const char* SHADOW_LIGHT = "0 8px 24px rgba(0, 0, 0, 0.12)";
    static constexpr const char* HOVER_LIGHT = "#F3F3F3";
    
    // Dark Theme
    static constexpr const char* BG_DARK = "rgba(31, 31, 31, 0.98)";
    static constexpr const char* BORDER_DARK = "#303030";
    static constexpr const char* SHADOW_DARK = "0 8px 24px rgba(0, 0, 0, 0.4)";
    static constexpr const char* HOVER_DARK = "#2A2A2A";
    
    // Common styling
    static constexpr int BORDER_RADIUS = 12;  // px
};

/**
 * @brief TooltipStyle - Tooltip styling
 * 
 * Theme-aware styling for tooltips with inverted colors for contrast.
 * Light theme uses dark background, dark theme uses light background.
 * Requirements: CM2.1-CM2.6
 */
struct TooltipStyle {
    // Light Theme (inverted for contrast - dark background)
    static constexpr const char* BG_LIGHT = "rgba(32, 33, 36, 0.95)";
    static constexpr const char* TEXT_LIGHT = "#FFFFFF";
    
    // Dark Theme (inverted for contrast - light background)
    static constexpr const char* BG_DARK = "rgba(255, 251, 254, 0.95)";
    static constexpr const char* TEXT_DARK = "#121212";
    
    // Padding and border radius
    static constexpr int PADDING_V = 8;       // Vertical padding (px)
    static constexpr int PADDING_H = 12;      // Horizontal padding (px)
    static constexpr int BORDER_RADIUS = 6;   // Border radius (px)
};

/**
 * @brief ToastType - Enum for toast notification types
 * 
 * Used to determine the left border color of toast notifications.
 * Requirements: NT1.7-NT1.10
 */
enum class ToastType {
    Success,  // Green border - positive outcome
    Error,    // Red border - failure, requires attention
    Warning,  // Yellow border - caution, potential issue
    Info      // Blue border - informational, neutral
};

/**
 * @brief ToastStyle - Toast notification styling
 * 
 * Theme-aware styling for toast notifications positioned at bottom-right.
 * High contrast backgrounds with colored left border indicating type.
 * Requirements: NT1.1-NT1.10
 */
struct ToastStyle {
    // Position offset from screen edges (px)
    static constexpr int POSITION_OFFSET = 48;
    
    // Light Theme (high contrast - dark background for visibility)
    static constexpr const char* BG_LIGHT = "#202124";
    static constexpr const char* TEXT_LIGHT = "#FFFFFF";
    
    // Dark Theme (high contrast - light background for visibility)
    static constexpr const char* BG_DARK = "#FFFBFE";
    static constexpr const char* TEXT_DARK = "#121212";
    
    // Border colors by toast type (left border indicator)
    static constexpr const char* BORDER_SUCCESS = "#66BB6A";  // Green - success
    static constexpr const char* BORDER_ERROR = "#EF5350";    // Red - error
    static constexpr const char* BORDER_WARNING = "#FFD54F";  // Yellow - warning
    static constexpr const char* BORDER_INFO = "#5DADE2";     // Blue - info
    
    // Border width for type indicator (px)
    static constexpr int BORDER_WIDTH = 4;
};

/**
 * @brief SnackbarButton - Snackbar action button styling
 * 
 * Theme-aware styling for action buttons within toast/snackbar notifications.
 * Requirements: NT2.1-NT2.4
 */
struct SnackbarButton {
    // Button text colors
    static constexpr const char* COLOR_LIGHT = "#1D88E5";  // Blue for light theme toast (dark bg)
    static constexpr const char* COLOR_DARK = "#5DADE2";   // Light blue for dark theme toast (light bg)
    
    // Font weight for emphasis
    static constexpr int FONT_WEIGHT = 600;
};

/**
 * @brief FocusIndicators - Focus indicator styling for keyboard navigation
 * 
 * Theme-aware focus indicators for accessibility.
 * Ensures visible focus states for keyboard users.
 * Requirements: AC1.1-AC1.4
 */
struct FocusIndicators {
    // Focus indicator colors
    static constexpr const char* COLOR_LIGHT = "#1D88E5";  // Blue for light theme
    static constexpr const char* COLOR_DARK = "#5DADE2";   // Light blue for dark theme
    
    // Focus indicator dimensions (px)
    static constexpr int BORDER_WIDTH = 2;  // Focus border width
    static constexpr int OFFSET = 4;        // Offset from element edge
};

/**
 * @brief HighContrastMode - High contrast mode adjustments
 * 
 * Accessibility adjustments for Windows High Contrast Mode.
 * Increases visibility of UI elements for users with visual impairments.
 * Requirements: AC3.1-AC3.4
 */
struct HighContrastMode {
    // Increased border thickness for better visibility (px)
    static constexpr int BORDER_THICKNESS = 2;  // Normal is 1px
    
    // Increased touch target size for easier interaction (px)
    static constexpr int TOUCH_TARGET_SIZE = 56;  // Normal is 48px
};

/**
 * @brief StyleEngine - Telegram-style CSS generator
 */
class StyleEngine {
public:
    // Color getters
    static QString primaryBackground(bool isDark);
    static QString secondaryBackground(bool isDark);
    static QString surfaceColor(bool isDark);
    static QString surfaceInputColor(bool isDark);
    static QString borderColor(bool isDark);
    static QString primaryText(bool isDark);
    static QString secondaryText(bool isDark);
    static QString hoverColor(bool isDark);
    static QString selectedColor(bool isDark);
    static QString outgoingMessageColor(bool isDark);
    static QString incomingMessageColor(bool isDark);

    // Component stylesheets
    static QString mainWindowStyle(bool isDark);
    static QString contactPanelStyle(bool isDark);
    static QString messageAreaStyle(bool isDark);
    static QString inputAreaStyle(bool isDark);
    static QString loginWindowStyle(bool isDark);
    static QString settingsWindowStyle(bool isDark);
    static QString buttonStyle(bool isDark, bool isPrimary = true);
    static QString inputFieldStyle(bool isDark);
    static QString scrollBarStyle(bool isDark);

    // Input area specific
    static QString inputAreaContainerStyle(bool isDark);
    static QString messageInputStyle(bool isDark);
    static QString inputAreaIconButtonStyle(bool isDark);
    static QString sendButtonStyle(bool isDark);
    static QString voiceButtonStyle(bool isDark);

    // Animation helpers
    static QString transitionStyle(int durationMs = 100);

    // Multi-line input height calculation
    static int calculateInputHeight(int lineCount, int maxLines = 4, int lineHeight = 20, int padding = 24);

    // === GLASSMORPHISM STYLES ===
    // Requirements: VE1.1-VE1.7
    
    /**
     * @brief Returns CSS for floating menu glassmorphism effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with backdrop-filter: blur(10px) and fallback
     * Requirements: VE1.1-VE1.2, VE1.7
     */
    static QString glassmorphismFloatingStyle(bool isDark);
    
    /**
     * @brief Returns CSS for tooltip glassmorphism effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with backdrop-filter: blur(8px)
     * Requirements: VE1.3-VE1.4
     */
    static QString glassmorphismTooltipStyle(bool isDark);
    
    /**
     * @brief Returns CSS for modal overlay glassmorphism effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with backdrop-filter: blur(12px)
     * Requirements: VE1.5-VE1.6
     */
    static QString glassmorphismModalStyle(bool isDark);

    // === NEUMORPHISM SHADOW STYLES ===
    // Requirements: VE2.1-VE2.7
    
    /**
     * @brief Returns inner shadow CSS for neumorphism depth effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with inset shadow
     * Requirements: VE2.1-VE2.2
     */
    static QString neumorphismInnerShadow(bool isDark);
    
    /**
     * @brief Returns outer shadow CSS for card elevation
     * @param isDark Whether dark theme is active
     * @return QString CSS with outer shadow
     * Requirements: VE2.3-VE2.4
     */
    static QString neumorphismOuterShadow(bool isDark);
    
    /**
     * @brief Returns CSS for different card elevation levels
     * @param isDark Whether dark theme is active
     * @param level Elevation level (0-3): 0=flat, 1=low, 2=medium, 3=high
     * @return QString CSS with appropriate shadow for elevation level
     * Requirements: VE2.5-VE2.7
     */
    static QString cardElevationStyle(bool isDark, int level);

    // === CONTEXT MENU STYLES ===
    // Requirements: CM1.1-CM1.9
    
    /**
     * @brief Returns CSS for context menu styling with glassmorphism effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with backdrop blur, border, shadow, and border-radius 12px
     * Requirements: CM1.1-CM1.9
     */
    static QString contextMenuStyle(bool isDark);
    
    /**
     * @brief Returns CSS for context menu item hover states
     * @param isDark Whether dark theme is active
     * @return QString CSS with hover background color
     * Requirements: CM1.8-CM1.9
     */
    static QString contextMenuItemStyle(bool isDark);

    // === TOOLTIP STYLES ===
    // Requirements: CM2.1-CM2.6
    
    /**
     * @brief Returns CSS for tooltip styling with inverted colors for contrast
     * @param isDark Whether dark theme is active
     * @return QString CSS with inverted background/text colors, padding 8px 12px, border-radius 6px
     * 
     * Light theme uses dark background for contrast (CM2.1)
     * Dark theme uses light background for contrast (CM2.2)
     * Requirements: CM2.1-CM2.6
     */
    static QString tooltipStyle(bool isDark);

    // === TOAST NOTIFICATION STYLES ===
    // Requirements: NT1.1-NT1.10, NT2.1-NT2.4
    
    /**
     * @brief Returns CSS for toast notification styling
     * @param isDark Whether dark theme is active
     * @param type Toast type (Success, Error, Warning, Info) for border color
     * @return QString CSS with position bottom-right (48px from edges), high-contrast background,
     *         and colored left border based on type
     * 
     * Position: bottom-right corner, 48px from edges (NT1.1)
     * Light theme: dark background #202124 with white text (NT1.2)
     * Dark theme: light background #FFFBFE with dark text #121212 (NT1.3)
     * Entry animation: slideIn from right + fadeIn, 300ms (NT1.4)
     * Visible duration: 4s (NT1.5)
     * Exit animation: slideOut to right + fadeOut, 300ms (NT1.6)
     * Border colors by type: Success=#66BB6A, Error=#EF5350, Warning=#FFD54F, Info=#5DADE2 (NT1.7-NT1.10)
     * Requirements: NT1.1-NT1.10
     */
    static QString toastStyle(bool isDark, ToastType type);
    
    /**
     * @brief Returns CSS for snackbar action button styling
     * @param isDark Whether dark theme is active
     * @return QString CSS with theme-appropriate button color and font weight 600
     * 
     * Light theme toast (dark bg): button color #1D88E5 (NT2.1)
     * Dark theme toast (light bg): button color #5DADE2 (NT2.2)
     * Hover: slight opacity change (NT2.3)
     * Click: execute action and close toast (NT2.4)
     * Requirements: NT2.1-NT2.4
     */
    static QString snackbarButtonStyle(bool isDark);

    // === ACCESSIBILITY STYLES ===
    // Requirements: AC1.1-AC1.4, AC2.1-AC2.4, AC3.1-AC3.4
    
    /**
     * @brief Returns CSS for focus indicator styling
     * @param isDark Whether dark theme is active
     * @return QString CSS with 2px solid border and 4px offset
     * 
     * Light theme: #1D88E5 focus color (AC1.1)
     * Dark theme: #5DADE2 focus color (AC1.2)
     * Never uses outline: none without replacement (AC1.3)
     * Logical focus order: left-to-right, top-to-bottom (AC1.4)
     * Requirements: AC1.1-AC1.4
     */
    static QString focusIndicatorStyle(bool isDark);
    
    /**
     * @brief Returns CSS for reduced motion support
     * @return QString CSS with @media (prefers-reduced-motion: reduce) rules
     * 
     * All animations have duration 0.01ms (AC2.1)
     * Animation iteration count is 1 (AC2.2)
     * Essential transitions preserved (color, size changes) (AC2.3)
     * Functionality works without motion (AC2.4)
     * Requirements: AC2.1-AC2.4
     */
    static QString reducedMotionStyle();
    
    /**
     * @brief Returns CSS for high contrast mode adjustments
     * @return QString CSS with increased borders, darker text, larger shadows and touch targets
     * 
     * Border thickness increased to 2px (AC3.1)
     * Darker text colors for readability (AC3.2)
     * Increased shadow effects (AC3.3)
     * Touch targets increased to 56x56px (AC3.4)
     * Requirements: AC3.1-AC3.4
     */
    static QString highContrastAdjustments();

    // === TYPOGRAPHY STYLES ===
    // Requirements: TY1.1-TY1.6, TY2.1-TY2.6
    
    /**
     * @brief Returns CSS for font smoothing optimization
     * @return QString CSS with webkit-font-smoothing, moz-osx-font-smoothing, text-rendering
     * 
     * webkit-font-smoothing: antialiased (TY1.1)
     * moz-osx-font-smoothing: grayscale (TY1.2)
     * text-rendering: optimizeLegibility (TY1.3)
     * Requirements: TY1.1-TY1.3
     */
    static QString fontSmoothingStyle();
    
    /**
     * @brief Enum for text hierarchy levels
     */
    enum class TextLevel {
        Heading,  // 28px, weight 600, tracking -0.5px
        Title,    // 18px, weight 600, tracking -0.3px
        Body,     // 14px, weight 400, tracking 0px
        Label,    // 12px, weight 500, tracking 0.5px
        Small     // 11px, weight 400, tracking 0.3px
    };
    
    /**
     * @brief Returns CSS for text hierarchy styling
     * @param level Text hierarchy level (Heading, Title, Body, Label, Small)
     * @return QString CSS with appropriate font-size, font-weight, and letter-spacing
     * 
     * Heading: 28px, weight 600, tracking -0.5px (TY2.1)
     * Title: 18px, weight 600, tracking -0.3px (TY2.2)
     * Body: 14px, weight 400, tracking 0px (TY2.3)
     * Label: 12px, weight 500, tracking 0.5px (TY2.4)
     * Small: 11px, weight 400, tracking 0.3px (TY2.5)
     * Requirements: TY2.1-TY2.5
     */
    static QString textHierarchyStyle(TextLevel level);
    
    /**
     * @brief Returns CSS for link hover glow effect
     * @param isDark Whether dark theme is active
     * @return QString CSS with text-shadow glow effect
     * 
     * Light theme: text-shadow: 0 0 8px rgba(29, 136, 229, 0.2) (TY2.6)
     * Dark theme: text-shadow: 0 0 8px rgba(93, 173, 226, 0.3) (TY2.6)
     * Requirements: TY2.6
     */
    static QString linkHoverStyle(bool isDark);

    // === BUTTON ANIMATION STYLES ===
    // Requirements: MI1.1-MI1.6
    
    /**
     * @brief Returns CSS for primary button with bounce animation on hover
     * @param isDark Whether dark theme is active
     * @return QString CSS with transform scale animation
     * 
     * Hover: scale 1 → 1.05 → 1 (MI1.5)
     * Duration: 200ms (MI1.6)
     * Requirements: MI1.5-MI1.6
     */
    static QString primaryButtonWithBounceStyle(bool isDark);
    
    /**
     * @brief Returns CSS for ripple effect overlay
     * @param isDark Whether dark theme is active
     * @return QString CSS for ripple effect container
     * 
     * Light theme: rgba(29, 136, 229, 0.3) (MI1.3)
     * Dark theme: rgba(93, 173, 226, 0.4) (MI1.4)
     * Duration: 600ms, ease-out (MI1.2)
     * Requirements: MI1.1-MI1.4
     */
    static QString rippleEffectStyle(bool isDark);

    // === MESSAGE LIST STYLES ===
    // Requirements: MS10.1-MS10.7
    
    /**
     * @brief Returns QSS for message list widget styling
     * @param isDark Whether dark theme is active
     * @return QString QSS with background, items, scrollbar styling
     * 
     * Background: theme-appropriate color (MS10.1)
     * No border, 8px vertical padding (MS10.2)
     * Item: transparent background (MS10.3)
     * Item:hover: subtle hover background (MS10.4)
     * Item:selected: selection background without outline (MS10.5)
     * Vertical scrollbar: 8px width with rounded handle (MS10.6)
     * Horizontal scrollbar: hidden (height: 0px) (MS10.7)
     * Requirements: MS10.1-MS10.7
     */
    static QString messageListStyle(bool isDark);

private:
    StyleEngine() = default;
};

#endif // STYLEENGINE_H
