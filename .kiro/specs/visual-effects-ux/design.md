# Design Document — Visual Effects & UX Enhancements

## Overview

Дизайн визуальных эффектов, микро-взаимодействий и улучшений UX для SimpleChat. Включает glassmorphism, анимации, улучшения типографики и доступности.

## Architecture

```mermaid
graph TD
    A[StyleEngine] -->|Visual Effects| B[GlassmorphismStyles]
    A -->|Animations| C[AnimationEngine]
    A -->|Typography| D[TypographyStyles]
    A -->|Accessibility| E[AccessibilityStyles]
    
    B --> F[FloatingMenu]
    B --> G[Tooltips]
    B --> H[Modals]
    
    C --> I[ButtonAnimations]
    C --> J[MessageAnimations]
    C --> K[LoadingStates]
    C --> L[StatusAnimations]
    
    D --> M[FontSmoothing]
    D --> N[TextHierarchy]
    
    E --> O[FocusManagement]
    E --> P[ReducedMotion]
    E --> Q[HighContrast]
```

---

## 1. Visual Effects & Depth

### 1.1 Glassmorphism Colors

```cpp
struct GlassmorphismPalette {
    // Light Theme
    static constexpr const char* GLASS_FLOATING_LIGHT = "rgba(255, 255, 255, 0.95)";
    static constexpr const char* GLASS_TOOLTIP_LIGHT = "rgba(255, 255, 255, 0.90)";
    static constexpr const char* GLASS_MODAL_LIGHT = "rgba(250, 251, 252, 0.85)";
    
    // Dark Theme
    static constexpr const char* GLASS_FLOATING_DARK = "rgba(31, 31, 31, 0.95)";
    static constexpr const char* GLASS_TOOLTIP_DARK = "rgba(26, 26, 26, 0.90)";
    static constexpr const char* GLASS_MODAL_DARK = "rgba(18, 18, 18, 0.85)";
    
    // Blur values
    static constexpr int BLUR_FLOATING = 10;
    static constexpr int BLUR_TOOLTIP = 8;
    static constexpr int BLUR_MODAL = 12;
};
```

### 1.2 Neumorphism Shadows

```cpp
struct NeumorphismShadows {
    // Light Theme
    static constexpr const char* INNER_SHADOW_LIGHT = "inset 0 1px 2px rgba(255, 255, 255, 0.3)";
    static constexpr const char* OUTER_SHADOW_LIGHT = "0 4px 12px rgba(0, 0, 0, 0.08)";
    
    // Dark Theme
    static constexpr const char* INNER_SHADOW_DARK = "inset 0 1px 2px rgba(0, 0, 0, 0.3)";
    static constexpr const char* OUTER_SHADOW_DARK = "0 4px 12px rgba(0, 0, 0, 0.2)";
};
```

### 1.3 Z-Index Layering System

```cpp
struct ZIndexLayers {
    static constexpr int BASE = 0;           // Main content
    static constexpr int CARDS = 10;         // Message bubbles, contact items
    static constexpr int FLOATING = 100;     // Floating menu, tooltips
    static constexpr int MODALS = 1000;      // Dialog boxes, settings
    static constexpr int NOTIFICATIONS = 10000; // Toasts, alerts
};
```

---

## 2. Micro-Interactions & Animations

### 2.1 Animation Timing

```cpp
struct AnimationTiming {
    // Durations (ms)
    static constexpr int RIPPLE_DURATION = 600;
    static constexpr int BOUNCE_DURATION = 200;
    static constexpr int MESSAGE_ENTRANCE = 300;
    static constexpr int TYPING_DOT_DELAY = 200;
    static constexpr int REACTION_DURATION = 1000;
    static constexpr int SKELETON_DURATION = 1500;
    static constexpr int PROGRESS_DURATION = 2500;
    static constexpr int STATUS_TRANSITION = 300;
    static constexpr int TYPING_PULSE = 500;
    static constexpr int SUCCESS_BOUNCE = 300;
    static constexpr int ERROR_SHAKE = 600;
    static constexpr int TOAST_ENTRY = 300;
    static constexpr int TOAST_VISIBLE = 4000;
    static constexpr int TOAST_EXIT = 300;
    static constexpr int TOOLTIP_APPEAR = 300;
    static constexpr int TOOLTIP_FADE = 150;
    static constexpr int LONG_PRESS = 500;
    static constexpr int TOUCH_FEEDBACK = 200;
    
    // Easing functions
    static constexpr const char* EASE_OUT = "ease-out";
    static constexpr const char* EASE_IN_OUT = "ease-in-out";
    static constexpr const char* SPRING = "cubic-bezier(0.34, 1.56, 0.64, 1)";
};
```

### 2.2 Ripple Effect Colors

```cpp
struct RippleColors {
    static constexpr const char* RIPPLE_LIGHT = "rgba(29, 136, 229, 0.3)";
    static constexpr const char* RIPPLE_DARK = "rgba(93, 173, 226, 0.4)";
};
```

### 2.3 CSS Keyframes

```css
/* Bounce Animation */
@keyframes bounce {
    0%, 100% { transform: scale(1); }
    50% { transform: scale(1.05); }
}

/* Message Entrance */
@keyframes slideUpFadeIn {
    0% { 
        opacity: 0; 
        transform: translateY(20px); 
    }
    100% { 
        opacity: 1; 
        transform: translateY(0); 
    }
}

/* Typing Dots Wave */
@keyframes typingWave {
    0%, 100% { transform: scale(1); }
    50% { transform: scale(1.2); }
}

/* Skeleton Shimmer */
@keyframes shimmer {
    0% { background-position: -200% 0; }
    100% { background-position: 200% 0; }
}

/* Status Pulse */
@keyframes statusPulse {
    0%, 100% { transform: scale(1); }
    50% { transform: scale(1.15); }
}

/* Error Shake */
@keyframes shake {
    0%, 100% { transform: rotateZ(0deg); }
    25% { transform: rotateZ(-3deg); }
    75% { transform: rotateZ(3deg); }
}

/* Toast Slide In */
@keyframes slideInRight {
    0% { 
        opacity: 0; 
        transform: translateX(100%); 
    }
    100% { 
        opacity: 1; 
        transform: translateX(0); 
    }
}

/* Toast Slide Out */
@keyframes slideOutRight {
    0% { 
        opacity: 1; 
        transform: translateX(0); 
    }
    100% { 
        opacity: 0; 
        transform: translateX(100%); 
    }
}

/* Reaction Float Up */
@keyframes floatUp {
    0% { 
        opacity: 1; 
        transform: translateY(0); 
    }
    100% { 
        opacity: 0; 
        transform: translateY(-50px); 
    }
}
```

---

## 3. Color Psychology

### 3.1 Message Bubble Colors (Alternative)

```cpp
struct MessageColorsPsychology {
    // Outgoing - warm, friendly
    static constexpr const char* OUTGOING_LIGHT = "#D4E157";  // Soft yellow-green
    static constexpr const char* OUTGOING_DARK = "#7CB342";   // Muted green
    
    // Incoming - neutral, professional
    static constexpr const char* INCOMING_LIGHT = "#FFFFFF";  // White
    static constexpr const char* INCOMING_DARK = "#2A2A2A";   // Dark gray
};
```

### 3.2 Status Indicator Colors

```cpp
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
    
    // Indicator size
    static constexpr int INDICATOR_SIZE = 8;
};
```

### 3.3 Feedback Colors

```cpp
struct FeedbackColors {
    // Success
    static constexpr const char* SUCCESS_LIGHT = "#34A853";
    static constexpr const char* SUCCESS_DARK = "#66BB6A";
    
    // Error
    static constexpr const char* ERROR_LIGHT = "#EA4335";
    static constexpr const char* ERROR_DARK = "#EF5350";
    
    // Warning
    static constexpr const char* WARNING_LIGHT = "#FBBC04";
    static constexpr const char* WARNING_DARK = "#FFD54F";
    
    // Info
    static constexpr const char* INFO_LIGHT = "#1D88E5";
    static constexpr const char* INFO_DARK = "#5DADE2";
};
```

---

## 4. Typography Enhancements

### 4.1 Font Smoothing

```cpp
struct FontSmoothing {
    static constexpr const char* WEBKIT_SMOOTHING = "-webkit-font-smoothing: antialiased";
    static constexpr const char* MOZ_SMOOTHING = "-moz-osx-font-smoothing: grayscale";
    static constexpr const char* TEXT_RENDERING = "text-rendering: optimizeLegibility";
    
    // Dark theme adjustments
    static constexpr double DARK_LETTER_SPACING_ADJUST = 0.3;  // px
    static constexpr double DARK_LINE_HEIGHT = 1.6;
    static constexpr int DARK_FONT_WEIGHT_MIN = 400;
    static constexpr int DARK_FONT_WEIGHT_MAX = 500;
};
```

### 4.2 Text Hierarchy

```cpp
struct TextHierarchy {
    // Heading
    static constexpr int HEADING_SIZE = 28;
    static constexpr int HEADING_WEIGHT = 600;
    static constexpr double HEADING_TRACKING = -0.5;  // px
    
    // Title
    static constexpr int TITLE_SIZE = 18;
    static constexpr int TITLE_WEIGHT = 600;
    static constexpr double TITLE_TRACKING = -0.3;  // px
    
    // Body
    static constexpr int BODY_SIZE = 14;
    static constexpr int BODY_WEIGHT = 400;
    static constexpr double BODY_TRACKING = 0;  // px
    
    // Label
    static constexpr int LABEL_SIZE = 12;
    static constexpr int LABEL_WEIGHT = 500;
    static constexpr double LABEL_TRACKING = 0.5;  // px
    
    // Small
    static constexpr int SMALL_SIZE = 11;
    static constexpr int SMALL_WEIGHT = 400;
    static constexpr double SMALL_TRACKING = 0.3;  // px
};
```

### 4.3 Link Glow Effect

```cpp
struct LinkGlow {
    static constexpr const char* GLOW_LIGHT = "text-shadow: 0 0 8px rgba(29, 136, 229, 0.2)";
    static constexpr const char* GLOW_DARK = "text-shadow: 0 0 8px rgba(93, 173, 226, 0.3)";
};
```

---

## 5. Gesture & Touch Interactions

### 5.1 Touch Targets

```cpp
struct TouchTargets {
    static constexpr int MIN_SIZE = 48;           // px (Apple iOS standard)
    static constexpr int MIN_GAP = 8;             // px between targets
    static constexpr int HIGH_CONTRAST_SIZE = 56; // px for accessibility
};
```

### 5.2 Swipe Gestures

```cpp
struct SwipeGestures {
    static constexpr int THRESHOLD = 50;  // px minimum movement
    
    // Message swipe actions
    static constexpr const char* SWIPE_RIGHT_ACTION = "reply";
    static constexpr const char* SWIPE_LEFT_ACTION = "delete";
    
    // Contact swipe actions
    static constexpr const char* CONTACT_SWIPE_RIGHT = "mute";
    static constexpr const char* CONTACT_SWIPE_LEFT = "delete";
};
```

---

## 6. Context Menu & Tooltips

### 6.1 Context Menu Styling

```cpp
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
    
    static constexpr int BORDER_RADIUS = 12;  // px
};
```

### 6.2 Tooltip Styling

```cpp
struct TooltipStyle {
    // Light Theme (inverted for contrast)
    static constexpr const char* BG_LIGHT = "rgba(32, 33, 36, 0.95)";
    static constexpr const char* TEXT_LIGHT = "#FFFFFF";
    
    // Dark Theme (inverted for contrast)
    static constexpr const char* BG_DARK = "rgba(255, 251, 254, 0.95)";
    static constexpr const char* TEXT_DARK = "#121212";
    
    static constexpr int PADDING_V = 8;   // px
    static constexpr int PADDING_H = 12;  // px
    static constexpr int BORDER_RADIUS = 6;  // px
};
```

---

## 7. Toast Notifications

### 7.1 Toast Styling

```cpp
struct ToastStyle {
    // Position
    static constexpr int POSITION_OFFSET = 48;  // px from edges
    
    // Light Theme (high contrast)
    static constexpr const char* BG_LIGHT = "#202124";
    static constexpr const char* TEXT_LIGHT = "#FFFFFF";
    
    // Dark Theme (high contrast)
    static constexpr const char* BG_DARK = "#FFFBFE";
    static constexpr const char* TEXT_DARK = "#121212";
    
    // Border colors by type
    static constexpr const char* BORDER_SUCCESS = "#66BB6A";
    static constexpr const char* BORDER_ERROR = "#EF5350";
    static constexpr const char* BORDER_WARNING = "#FFD54F";
    static constexpr const char* BORDER_INFO = "#5DADE2";
    
    static constexpr int BORDER_WIDTH = 4;  // px
};
```

### 7.2 Snackbar Button

```cpp
struct SnackbarButton {
    static constexpr const char* COLOR_LIGHT = "#1D88E5";
    static constexpr const char* COLOR_DARK = "#5DADE2";
    static constexpr int FONT_WEIGHT = 600;
};
```

---

## 8. Accessibility

### 8.1 Focus Indicators

```cpp
struct FocusIndicators {
    static constexpr const char* COLOR_LIGHT = "#1D88E5";
    static constexpr const char* COLOR_DARK = "#5DADE2";
    static constexpr int BORDER_WIDTH = 2;  // px
    static constexpr int OFFSET = 4;        // px
};
```

### 8.2 Reduced Motion CSS

```css
@media (prefers-reduced-motion: reduce) {
    * {
        animation-duration: 0.01ms !important;
        animation-iteration-count: 1 !important;
        transition-duration: 0.01ms !important;
    }
}
```

### 8.3 High Contrast Adjustments

```cpp
struct HighContrastMode {
    static constexpr int BORDER_THICKNESS = 2;  // px (normal 1px)
    static constexpr int TOUCH_TARGET_SIZE = 56;  // px (normal 48px)
};
```

---

## Correctness Properties

### Property 1: Glassmorphism Fallback
*For any* browser that doesn't support backdrop-filter, the system SHALL display a solid background without blur.

**Validates: Requirements VE1.7**

### Property 2: Z-Index Consistency
*For any* UI element, its z-index SHALL match the defined layering system (base=0, cards=10, floating=100, modals=1000, notifications=10000).

**Validates: Requirements VE3.1-VE3.5**

### Property 3: Animation Duration Consistency
*For any* animation, its duration SHALL match the specified timing in AnimationTiming struct.

**Validates: Requirements MI1-MI4**

### Property 4: Touch Target Size
*For any* interactive element, its touch target size SHALL be at least 48×48px (or 56×56px in high contrast mode).

**Validates: Requirements GT1.1, AC3.4**

### Property 5: Reduced Motion Support
*For any* user with prefers-reduced-motion: reduce, all animations SHALL have duration ≤ 0.01ms.

**Validates: Requirements AC2.1-AC2.4**

### Property 6: Focus Indicator Visibility
*For any* focusable element, a visible focus indicator SHALL be displayed when focused.

**Validates: Requirements AC1.1-AC1.4**

---

## Error Handling

1. **Backdrop-filter not supported**: Use solid background fallback
2. **Animation fails**: Element appears without animation
3. **Touch gesture not recognized**: Fall back to click/tap
4. **High contrast mode detection fails**: Use default styling

---

## Testing Strategy

### Unit Tests
- Verify all color constants have expected values
- Verify z-index values match layering system
- Verify animation durations match specifications
- Verify touch target sizes meet minimum requirements

### Property-Based Tests
- Test glassmorphism fallback behavior
- Test z-index consistency across components
- Test animation timing consistency
- Test reduced motion support
- Test focus indicator visibility

### Visual Tests
- Verify glassmorphism effects render correctly
- Verify animations are smooth
- Verify tooltips and context menus position correctly
- Verify toast notifications appear and disappear correctly

### Accessibility Tests
- Verify focus indicators are visible
- Verify reduced motion works
- Verify high contrast mode is supported
- Verify touch targets are adequate size
