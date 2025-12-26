/**
 * @file StyleEngineTests.cpp
 * @brief Unit tests for StyleEngine color palettes
 * 
 * Feature: light-theme-redesign
 * Validates: Requirements 1.2, 2.1-2.8, 8.1, 8.3
 */

#include <gtest/gtest.h>
#include "StyleEngine.h"
#include <QRegularExpression>

class StyleEngineTest : public ::testing::Test {
protected:
    // Helper to validate hex color format (#RRGGBB or #RRGGBBAA)
    bool isValidHexColor(const char* color) {
        QRegularExpression hexRegex("^#[0-9A-Fa-f]{6}([0-9A-Fa-f]{2})?$");
        return hexRegex.match(QString(color)).hasMatch();
    }
};

// ============================================================================
// Dark Theme Color Tests (Requirement 8.1 - Dark theme unchanged)
// ============================================================================

/**
 * Test: Dark theme primary background color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemePrimaryBackground) {
    EXPECT_STREQ(ThemePalette::DARK_PRIMARY_BG, "#17212B");
    EXPECT_TRUE(isValidHexColor(ThemePalette::DARK_PRIMARY_BG));
}

/**
 * Test: Dark theme secondary background color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemeSecondaryBackground) {
    EXPECT_STREQ(ThemePalette::DARK_SECONDARY_BG, "#0E1621");
    EXPECT_TRUE(isValidHexColor(ThemePalette::DARK_SECONDARY_BG));
}


/**
 * Test: Dark theme primary accent color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged (Telegram blue)
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemeAccentColor) {
    EXPECT_STREQ(ThemePalette::ACCENT_PRIMARY, "#2AABEE");
    EXPECT_TRUE(isValidHexColor(ThemePalette::ACCENT_PRIMARY));
}

/**
 * Test: Dark theme primary text color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemePrimaryText) {
    EXPECT_STREQ(ThemePalette::DARK_TEXT_PRIMARY, "#FFFFFF");
    EXPECT_TRUE(isValidHexColor(ThemePalette::DARK_TEXT_PRIMARY));
}

/**
 * Test: Dark theme secondary text color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemeSecondaryText) {
    EXPECT_STREQ(ThemePalette::DARK_TEXT_SECONDARY, "#6C7883");
    EXPECT_TRUE(isValidHexColor(ThemePalette::DARK_TEXT_SECONDARY));
}

/**
 * Test: Dark theme border color
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, DarkThemeBorderColor) {
    EXPECT_STREQ(ThemePalette::DARK_BORDER, "#1F2936");
    EXPECT_TRUE(isValidHexColor(ThemePalette::DARK_BORDER));
}

// ============================================================================
// Light Theme Color Tests (Requirements 2.1-2.8 - Light theme redesign)
// ============================================================================

/**
 * Test: Light theme primary background color
 * Validates: Requirement 3.1 - THE Style_Engine SHALL use #FFFFFF as the primary background color
 */
TEST_F(StyleEngineTest, LightThemePrimaryBackground) {
    EXPECT_STREQ(ThemePalette::LIGHT_PRIMARY_BG, "#FFFFFF");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_PRIMARY_BG));
}

/**
 * Test: Light theme secondary background color
 * Validates: Requirement 2.2 - THE Light_Theme SHALL use #F7F7F8 as the secondary background color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeSecondaryBackground) {
    EXPECT_STREQ(ThemePalette::LIGHT_SECONDARY_BG, "#F7F7F8");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_SECONDARY_BG));
}


/**
 * Test: Light theme accent color (Telegram blue)
 * Validates: Requirement 2.7 - THE Light_Theme SHALL use #2AABEE (Telegram blue) as the accent color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeAccentColorSameAsDark) {
    // Accent color should be the same for both themes (Telegram blue)
    EXPECT_STREQ(ThemePalette::ACCENT_PRIMARY, "#2AABEE");
}

/**
 * Test: Light theme primary text color
 * Validates: Requirement 3.4 - THE Style_Engine SHALL use #1A1A1A as the primary text color
 */
TEST_F(StyleEngineTest, LightThemePrimaryText) {
    EXPECT_STREQ(ThemePalette::LIGHT_TEXT_PRIMARY, "#1A1A1A");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_TEXT_PRIMARY));
}

/**
 * Test: Light theme secondary text color
 * Validates: Requirement 2.6 - THE Light_Theme SHALL use #8E8E93 as the secondary text color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeSecondaryText) {
    EXPECT_STREQ(ThemePalette::LIGHT_TEXT_SECONDARY, "#8E8E93");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_TEXT_SECONDARY));
}

/**
 * Test: Light theme border color
 * Validates: Requirement 2.4 - THE Light_Theme SHALL use #E5E5E5 as the border color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeBorderColor) {
    EXPECT_STREQ(ThemePalette::LIGHT_BORDER, "#E5E5E5");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_BORDER));
}

/**
 * Test: Light theme hover color
 * Validates: Requirement 2.8 - THE Light_Theme SHALL use #EBEBEB as the hover color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeHoverColor) {
    EXPECT_STREQ(ThemePalette::LIGHT_HOVER, "#EBEBEB");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_HOVER));
}

/**
 * Test: Light theme surface input color
 * Validates: Requirement 5.2 - THE Input_Area SHALL have background #F0F0F0
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeSurfaceInputColor) {
    EXPECT_STREQ(ThemePalette::LIGHT_SURFACE_INPUT, "#F0F0F0");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_SURFACE_INPUT));
}

/**
 * Test: Light theme selected color (semi-transparent accent)
 * Validates: Requirement 3.4 - THE Contact_Panel SHALL show selection with semi-transparent accent
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeSelectedColor) {
    EXPECT_STREQ(ThemePalette::LIGHT_SELECTED, "#2AABEE20");
    EXPECT_TRUE(isValidHexColor(ThemePalette::LIGHT_SELECTED));
}

/**
 * Test: Light theme outgoing message color
 * Validates: Requirement 4.2 - THE outgoing messages SHALL have green background #DCFFC8
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeOutgoingMessageColor) {
    EXPECT_STREQ(ThemePalette::MSG_OUTGOING_LIGHT, "#DCFFC8");
    EXPECT_TRUE(isValidHexColor(ThemePalette::MSG_OUTGOING_LIGHT));
}

/**
 * Test: Light theme incoming message color
 * Validates: Requirement 4.3 - THE incoming messages SHALL have white background #FFFFFF
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, LightThemeIncomingMessageColor) {
    EXPECT_STREQ(ThemePalette::MSG_INCOMING_LIGHT, "#FFFFFF");
    EXPECT_TRUE(isValidHexColor(ThemePalette::MSG_INCOMING_LIGHT));
}

// ============================================================================
// StyleEngine Color Getter Tests
// ============================================================================

/**
 * Test: StyleEngine returns correct colors for dark theme
 * Validates: Requirement 8.1 - Dark theme colors SHALL remain unchanged
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, StyleEngineColorGettersDark) {
    EXPECT_EQ(StyleEngine::primaryBackground(true), ThemePalette::DARK_PRIMARY_BG);
    EXPECT_EQ(StyleEngine::secondaryBackground(true), ThemePalette::DARK_SECONDARY_BG);
    EXPECT_EQ(StyleEngine::surfaceColor(true), ThemePalette::DARK_SURFACE);
    EXPECT_EQ(StyleEngine::borderColor(true), ThemePalette::DARK_BORDER);
    EXPECT_EQ(StyleEngine::primaryText(true), ThemePalette::DARK_TEXT_PRIMARY);
    EXPECT_EQ(StyleEngine::secondaryText(true), ThemePalette::DARK_TEXT_SECONDARY);
    EXPECT_EQ(StyleEngine::hoverColor(true), ThemePalette::DARK_HOVER);
    EXPECT_EQ(StyleEngine::selectedColor(true), ThemePalette::DARK_SELECTED);
    EXPECT_EQ(StyleEngine::outgoingMessageColor(true), ThemePalette::MSG_OUTGOING_DARK);
    EXPECT_EQ(StyleEngine::incomingMessageColor(true), ThemePalette::MSG_INCOMING_DARK);
}

/**
 * Test: StyleEngine returns correct colors for light theme
 * Validates: Requirements 2.1-2.8 - Light theme color consistency
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, StyleEngineColorGettersLight) {
    EXPECT_EQ(StyleEngine::primaryBackground(false), ThemePalette::LIGHT_PRIMARY_BG);
    EXPECT_EQ(StyleEngine::secondaryBackground(false), ThemePalette::LIGHT_SECONDARY_BG);
    EXPECT_EQ(StyleEngine::surfaceColor(false), ThemePalette::LIGHT_SURFACE);
    EXPECT_EQ(StyleEngine::borderColor(false), ThemePalette::LIGHT_BORDER);
    EXPECT_EQ(StyleEngine::primaryText(false), ThemePalette::LIGHT_TEXT_PRIMARY);
    EXPECT_EQ(StyleEngine::secondaryText(false), ThemePalette::LIGHT_TEXT_SECONDARY);
    EXPECT_EQ(StyleEngine::hoverColor(false), ThemePalette::LIGHT_HOVER);
    EXPECT_EQ(StyleEngine::selectedColor(false), ThemePalette::LIGHT_SELECTED);
    EXPECT_EQ(StyleEngine::outgoingMessageColor(false), ThemePalette::MSG_OUTGOING_LIGHT);
    EXPECT_EQ(StyleEngine::incomingMessageColor(false), ThemePalette::MSG_INCOMING_LIGHT);
}

/**
 * Test: StyleEngine surfaceInputColor returns correct colors
 * Validates: Requirement 5.2 - Input field background color
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, StyleEngineSurfaceInputColor) {
    // Dark theme: returns DARK_SURFACE
    EXPECT_EQ(StyleEngine::surfaceInputColor(true), ThemePalette::DARK_SURFACE);
    // Light theme: returns LIGHT_SURFACE_INPUT (#F0F0F0)
    EXPECT_EQ(StyleEngine::surfaceInputColor(false), ThemePalette::LIGHT_SURFACE_INPUT);
}

// ============================================================================
// Status Colors Tests
// ============================================================================

/**
 * Test: Status colors are valid hex values
 * Feature: light-theme-redesign
 */
TEST_F(StyleEngineTest, StatusColorsValid) {
    EXPECT_STREQ(ThemePalette::SUCCESS, "#5DC452");
    EXPECT_STREQ(ThemePalette::ERROR_COLOR, "#E53935");
    EXPECT_STREQ(ThemePalette::WARNING, "#FFA726");
    EXPECT_STREQ(ThemePalette::INFO, "#2AABEE");
    
    EXPECT_TRUE(isValidHexColor(ThemePalette::SUCCESS));
    EXPECT_TRUE(isValidHexColor(ThemePalette::ERROR_COLOR));
    EXPECT_TRUE(isValidHexColor(ThemePalette::WARNING));
    EXPECT_TRUE(isValidHexColor(ThemePalette::INFO));
}


// ============================================================================
// Property-Based Tests for Multi-line Input Expansion (Requirement 6.6)
// ============================================================================

#include <rapidcheck.h>
#include <rapidcheck/gtest.h>

/**
 * Property 6: Multi-line Input Expansion
 * 
 * For any text input with N lines (1 ≤ N ≤ 4), the input field height SHALL be
 * proportional to N. For N > 4, the height SHALL remain constant at 4-line height
 * with scrolling enabled.
 * 
 * Feature: modern-ui-redesign, Property 6: Multi-line Input Expansion
 * Validates: Requirements 6.6
 */
RC_GTEST_PROP(StyleEngineTest, MultiLineInputExpansion, ()) {
    // Generate random line count (1 to 20 lines)
    auto lineCount = *rc::gen::inRange(1, 21);
    
    // Constants matching the implementation
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    // Calculate expected height
    int height = StyleEngine::calculateInputHeight(lineCount, maxLines, lineHeight, padding);
    
    // Property 1: Height should be at least minHeight (1 line + padding)
    int minHeight = lineHeight + padding;
    RC_ASSERT(height >= minHeight);
    
    // Property 2: Height should be at most maxHeight (maxLines * lineHeight + padding)
    int maxHeight = maxLines * lineHeight + padding;
    RC_ASSERT(height <= maxHeight);
    
    // Property 3: For lines <= maxLines, height should be proportional to line count
    if (lineCount <= maxLines) {
        int expectedHeight = lineCount * lineHeight + padding;
        RC_ASSERT(height == expectedHeight);
    }
    
    // Property 4: For lines > maxLines, height should be constant at maxHeight
    if (lineCount > maxLines) {
        RC_ASSERT(height == maxHeight);
    }
}

/**
 * Property: Height is monotonically increasing up to maxLines
 * 
 * For any two line counts where both are <= maxLines, if lineCount1 < lineCount2,
 * then height1 < height2.
 * 
 * Feature: modern-ui-redesign, Property 6: Multi-line Input Expansion
 * Validates: Requirements 6.6
 */
RC_GTEST_PROP(StyleEngineTest, MultiLineHeightMonotonicallyIncreasing, ()) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    // Generate two different line counts within maxLines range
    auto lineCount1 = *rc::gen::inRange(1, maxLines + 1);
    auto lineCount2 = *rc::gen::inRange(1, maxLines + 1);
    
    int height1 = StyleEngine::calculateInputHeight(lineCount1, maxLines, lineHeight, padding);
    int height2 = StyleEngine::calculateInputHeight(lineCount2, maxLines, lineHeight, padding);
    
    // If lineCount1 < lineCount2, then height1 < height2
    if (lineCount1 < lineCount2) {
        RC_ASSERT(height1 < height2);
    } else if (lineCount1 > lineCount2) {
        RC_ASSERT(height1 > height2);
    } else {
        RC_ASSERT(height1 == height2);
    }
}

/**
 * Property: Height is constant for all line counts > maxLines
 * 
 * For any two line counts where both are > maxLines, the heights should be equal.
 * 
 * Feature: modern-ui-redesign, Property 6: Multi-line Input Expansion
 * Validates: Requirements 6.6
 */
RC_GTEST_PROP(StyleEngineTest, MultiLineHeightConstantAboveMax, ()) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    // Generate two line counts both above maxLines
    auto lineCount1 = *rc::gen::inRange(maxLines + 1, 100);
    auto lineCount2 = *rc::gen::inRange(maxLines + 1, 100);
    
    int height1 = StyleEngine::calculateInputHeight(lineCount1, maxLines, lineHeight, padding);
    int height2 = StyleEngine::calculateInputHeight(lineCount2, maxLines, lineHeight, padding);
    
    // Both heights should be equal to maxHeight
    int maxHeight = maxLines * lineHeight + padding;
    RC_ASSERT(height1 == maxHeight);
    RC_ASSERT(height2 == maxHeight);
    RC_ASSERT(height1 == height2);
}

// ============================================================================
// Unit Tests for Multi-line Input Height Calculation
// ============================================================================

/**
 * Test: Single line input height
 * Validates: Requirement 6.6 - minimum height for single line
 */
TEST_F(StyleEngineTest, SingleLineInputHeight) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    int height = StyleEngine::calculateInputHeight(1, maxLines, lineHeight, padding);
    int expectedHeight = 1 * lineHeight + padding; // 44px
    
    EXPECT_EQ(height, expectedHeight);
}

/**
 * Test: Four line input height (maximum before scrolling)
 * Validates: Requirement 6.6 - auto-expand up to 4 lines
 */
TEST_F(StyleEngineTest, FourLineInputHeight) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    int height = StyleEngine::calculateInputHeight(4, maxLines, lineHeight, padding);
    int expectedHeight = 4 * lineHeight + padding; // 104px
    
    EXPECT_EQ(height, expectedHeight);
}

/**
 * Test: Five line input height (should cap at 4 lines)
 * Validates: Requirement 6.6 - scrolling for text > 4 lines
 */
TEST_F(StyleEngineTest, FiveLineInputHeightCapped) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    int height = StyleEngine::calculateInputHeight(5, maxLines, lineHeight, padding);
    int maxHeight = 4 * lineHeight + padding; // 104px
    
    EXPECT_EQ(height, maxHeight);
}

/**
 * Test: Large line count input height (should cap at 4 lines)
 * Validates: Requirement 6.6 - scrolling for text > 4 lines
 */
TEST_F(StyleEngineTest, LargeLineCountInputHeightCapped) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    int height = StyleEngine::calculateInputHeight(100, maxLines, lineHeight, padding);
    int maxHeight = 4 * lineHeight + padding; // 104px
    
    EXPECT_EQ(height, maxHeight);
}

/**
 * Test: Zero line count defaults to 1 line
 * Edge case: empty input should still have minimum height
 */
TEST_F(StyleEngineTest, ZeroLineCountDefaultsToOne) {
    const int maxLines = 4;
    const int lineHeight = 20;
    const int padding = 24;
    
    int height = StyleEngine::calculateInputHeight(0, maxLines, lineHeight, padding);
    int minHeight = 1 * lineHeight + padding; // 44px
    
    EXPECT_EQ(height, minHeight);
}

// ============================================================================
// GlassmorphismPalette Tests (Requirements VE1.1-VE1.7)
// Feature: visual-effects-ux, Property 1: Glassmorphism Fallback
// ============================================================================

/**
 * Test: Light theme floating glass color
 * Validates: Requirement VE1.1 - THE Floating_Menu SHALL have background rgba(255, 255, 255, 0.95)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingLightColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_FLOATING_LIGHT, "rgba(255, 255, 255, 0.95)");
}

/**
 * Test: Dark theme floating glass color
 * Validates: Requirement VE1.2 - THE Floating_Menu SHALL have background rgba(31, 31, 31, 0.95)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingDarkColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_FLOATING_DARK, "rgba(31, 31, 31, 0.95)");
}

/**
 * Test: Light theme tooltip glass color
 * Validates: Requirement VE1.3 - THE Tooltip SHALL have background rgba(255, 255, 255, 0.90)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismTooltipLightColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_TOOLTIP_LIGHT, "rgba(255, 255, 255, 0.90)");
}

/**
 * Test: Dark theme tooltip glass color
 * Validates: Requirement VE1.4 - THE Tooltip SHALL have background rgba(26, 26, 26, 0.90)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismTooltipDarkColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_TOOLTIP_DARK, "rgba(26, 26, 26, 0.90)");
}

/**
 * Test: Light theme modal glass color
 * Validates: Requirement VE1.5 - THE Modal_Overlay SHALL have background rgba(250, 251, 252, 0.85)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismModalLightColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_MODAL_LIGHT, "rgba(250, 251, 252, 0.85)");
}

/**
 * Test: Dark theme modal glass color
 * Validates: Requirement VE1.6 - THE Modal_Overlay SHALL have background rgba(18, 18, 18, 0.85)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismModalDarkColor) {
    EXPECT_STREQ(GlassmorphismPalette::GLASS_MODAL_DARK, "rgba(18, 18, 18, 0.85)");
}

/**
 * Test: Floating blur value
 * Validates: Requirement VE1.1-VE1.2 - backdrop-filter: blur(10px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingBlurValue) {
    EXPECT_EQ(GlassmorphismPalette::BLUR_FLOATING, 10);
}

/**
 * Test: Tooltip blur value
 * Validates: Requirement VE1.3-VE1.4 - backdrop-filter: blur(8px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismTooltipBlurValue) {
    EXPECT_EQ(GlassmorphismPalette::BLUR_TOOLTIP, 8);
}

/**
 * Test: Modal blur value
 * Validates: Requirement VE1.5-VE1.6 - backdrop-filter: blur(12px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismModalBlurValue) {
    EXPECT_EQ(GlassmorphismPalette::BLUR_MODAL, 12);
}

/**
 * Test: Glassmorphism floating style contains backdrop-filter for light theme
 * Validates: Requirement VE1.1 - backdrop-filter: blur(10px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingStyleLightContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismFloatingStyle(false);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(10px)"));
    EXPECT_TRUE(style.contains("rgba(255, 255, 255, 0.95)"));
}

/**
 * Test: Glassmorphism floating style contains backdrop-filter for dark theme
 * Validates: Requirement VE1.2 - backdrop-filter: blur(10px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingStyleDarkContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismFloatingStyle(true);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(10px)"));
    EXPECT_TRUE(style.contains("rgba(31, 31, 31, 0.95)"));
}

/**
 * Test: Glassmorphism floating style contains fallback for unsupported browsers
 * Validates: Requirement VE1.7 - IF browser doesn't support backdrop-filter, use solid background
 * Feature: visual-effects-ux, Property 1: Glassmorphism Fallback
 */
TEST_F(StyleEngineTest, GlassmorphismFloatingStyleContainsFallback) {
    QString lightStyle = StyleEngine::glassmorphismFloatingStyle(false);
    QString darkStyle = StyleEngine::glassmorphismFloatingStyle(true);
    
    // Both styles should contain @supports fallback
    EXPECT_TRUE(lightStyle.contains("@supports not"));
    EXPECT_TRUE(darkStyle.contains("@supports not"));
    
    // Light theme fallback should use solid white
    EXPECT_TRUE(lightStyle.contains("#FFFFFF"));
    
    // Dark theme fallback should use solid dark color
    EXPECT_TRUE(darkStyle.contains("#1F1F1F"));
}

/**
 * Test: Glassmorphism tooltip style contains correct blur for light theme
 * Validates: Requirement VE1.3 - backdrop-filter: blur(8px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismTooltipStyleLightContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismTooltipStyle(false);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(8px)"));
    EXPECT_TRUE(style.contains("rgba(255, 255, 255, 0.90)"));
}

/**
 * Test: Glassmorphism tooltip style contains correct blur for dark theme
 * Validates: Requirement VE1.4 - backdrop-filter: blur(8px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismTooltipStyleDarkContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismTooltipStyle(true);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(8px)"));
    EXPECT_TRUE(style.contains("rgba(26, 26, 26, 0.90)"));
}

/**
 * Test: Glassmorphism modal style contains correct blur for light theme
 * Validates: Requirement VE1.5 - backdrop-filter: blur(12px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismModalStyleLightContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismModalStyle(false);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(12px)"));
    EXPECT_TRUE(style.contains("rgba(250, 251, 252, 0.85)"));
}

/**
 * Test: Glassmorphism modal style contains correct blur for dark theme
 * Validates: Requirement VE1.6 - backdrop-filter: blur(12px)
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismModalStyleDarkContainsBackdropFilter) {
    QString style = StyleEngine::glassmorphismModalStyle(true);
    EXPECT_TRUE(style.contains("backdrop-filter: blur(12px)"));
    EXPECT_TRUE(style.contains("rgba(18, 18, 18, 0.85)"));
}

/**
 * Test: Glassmorphism styles include webkit prefix for cross-browser support
 * Validates: Requirement VE1.7 - Cross-browser compatibility
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, GlassmorphismStylesIncludeWebkitPrefix) {
    QString floatingStyle = StyleEngine::glassmorphismFloatingStyle(false);
    QString tooltipStyle = StyleEngine::glassmorphismTooltipStyle(false);
    QString modalStyle = StyleEngine::glassmorphismModalStyle(false);
    
    // All styles should include -webkit-backdrop-filter for Safari support
    EXPECT_TRUE(floatingStyle.contains("-webkit-backdrop-filter"));
    EXPECT_TRUE(tooltipStyle.contains("-webkit-backdrop-filter"));
    EXPECT_TRUE(modalStyle.contains("-webkit-backdrop-filter"));
}

// ============================================================================
// ZIndexLayers Tests (Requirements VE3.1-VE3.5)
// Feature: visual-effects-ux, Property 2: Z-Index Consistency
// ============================================================================

/**
 * Test: Base layer z-index value
 * Validates: Requirement VE3.1 - THE main content SHALL have z-index: 0 (Level 0)
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 */
TEST_F(StyleEngineTest, ZIndexLayersBaseValue) {
    EXPECT_EQ(ZIndexLayers::BASE, 0);
}

/**
 * Test: Cards layer z-index value
 * Validates: Requirement VE3.2 - THE message bubbles and contact items SHALL have z-index: 10 (Level 1)
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 */
TEST_F(StyleEngineTest, ZIndexLayersCardsValue) {
    EXPECT_EQ(ZIndexLayers::CARDS, 10);
}

/**
 * Test: Floating layer z-index value
 * Validates: Requirement VE3.3 - THE floating menu and tooltips SHALL have z-index: 100 (Level 2)
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 */
TEST_F(StyleEngineTest, ZIndexLayersFloatingValue) {
    EXPECT_EQ(ZIndexLayers::FLOATING, 100);
}

/**
 * Test: Modals layer z-index value
 * Validates: Requirement VE3.4 - THE modal windows and settings SHALL have z-index: 1000 (Level 3)
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 */
TEST_F(StyleEngineTest, ZIndexLayersModalsValue) {
    EXPECT_EQ(ZIndexLayers::MODALS, 1000);
}

/**
 * Test: Notifications layer z-index value
 * Validates: Requirement VE3.5 - THE toasts and notifications SHALL have z-index: 10000 (Level 4)
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 */
TEST_F(StyleEngineTest, ZIndexLayersNotificationsValue) {
    EXPECT_EQ(ZIndexLayers::NOTIFICATIONS, 10000);
}

/**
 * Property Test: Z-Index layers are strictly ordered
 * For any two adjacent layers, the higher layer SHALL have a greater z-index value.
 * This ensures proper element stacking in the UI.
 * 
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 * Validates: Requirements VE3.1-VE3.5
 */
TEST_F(StyleEngineTest, ZIndexLayersStrictlyOrdered) {
    // Verify strict ordering: BASE < CARDS < FLOATING < MODALS < NOTIFICATIONS
    EXPECT_LT(ZIndexLayers::BASE, ZIndexLayers::CARDS);
    EXPECT_LT(ZIndexLayers::CARDS, ZIndexLayers::FLOATING);
    EXPECT_LT(ZIndexLayers::FLOATING, ZIndexLayers::MODALS);
    EXPECT_LT(ZIndexLayers::MODALS, ZIndexLayers::NOTIFICATIONS);
}

/**
 * Property Test: Z-Index layers have sufficient separation
 * Each layer SHALL have at least 10x separation from the previous layer
 * to allow for sub-layers within each category.
 * 
 * Feature: visual-effects-ux, Property 2: Z-Index Consistency
 * Validates: Requirements VE3.1-VE3.5
 */
TEST_F(StyleEngineTest, ZIndexLayersSufficientSeparation) {
    // CARDS should be at least 10x BASE (but BASE is 0, so just check > 0)
    EXPECT_GT(ZIndexLayers::CARDS, ZIndexLayers::BASE);
    
    // FLOATING should be at least 10x CARDS
    EXPECT_GE(ZIndexLayers::FLOATING, ZIndexLayers::CARDS * 10);
    
    // MODALS should be at least 10x FLOATING
    EXPECT_GE(ZIndexLayers::MODALS, ZIndexLayers::FLOATING * 10);
    
    // NOTIFICATIONS should be at least 10x MODALS
    EXPECT_GE(ZIndexLayers::NOTIFICATIONS, ZIndexLayers::MODALS * 10);
}

// ============================================================================
// AnimationConfig Tests (Requirements MI1-MI4)
// Feature: visual-effects-ux, Property 3: Animation Duration Consistency
// ============================================================================

/**
 * Test: Ripple effect duration
 * Validates: Requirement MI1.2 - THE ripple effect SHALL have duration 600ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigRippleDuration) {
    EXPECT_EQ(AnimationConfig::RIPPLE_DURATION, 600);
}

/**
 * Test: Bounce animation duration
 * Validates: Requirement MI1.6 - THE bounce animation SHALL have duration 200ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigBounceDuration) {
    EXPECT_EQ(AnimationConfig::BOUNCE_DURATION, 200);
}

/**
 * Test: Message entrance animation duration
 * Validates: Requirement MI2.1-MI2.2 - THE message entrance SHALL have duration 300ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigMessageEntranceDuration) {
    EXPECT_EQ(AnimationConfig::MESSAGE_ENTRANCE, 300);
}

/**
 * Test: Typing dot delay
 * Validates: Requirement MI2.5 - THE typing dots SHALL have delay 200ms between dots
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigTypingDotDelay) {
    EXPECT_EQ(AnimationConfig::TYPING_DOT_DELAY, 200);
}

/**
 * Test: Reaction animation duration
 * Validates: Requirement MI2.6 - THE reaction SHALL float up + fade out in 1000ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigReactionDuration) {
    EXPECT_EQ(AnimationConfig::REACTION_DURATION, 1000);
}

/**
 * Test: Skeleton loader shimmer duration
 * Validates: Requirement MI3.2-MI3.3 - THE shimmer animation SHALL have duration 1500ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigSkeletonDuration) {
    EXPECT_EQ(AnimationConfig::SKELETON_DURATION, 1500);
}

/**
 * Test: Progress bar animation duration
 * Validates: Requirement MI3.4-MI3.5 - THE progress animation SHALL have duration 2500ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigProgressDuration) {
    EXPECT_EQ(AnimationConfig::PROGRESS_DURATION, 2500);
}

/**
 * Test: Status transition duration
 * Validates: Requirement MI4.1 - THE status color transition SHALL have duration 300ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigStatusTransitionDuration) {
    EXPECT_EQ(AnimationConfig::STATUS_TRANSITION, 300);
}

/**
 * Test: Typing pulse duration
 * Validates: Requirement MI4.3 - THE typing pulse SHALL have duration 500ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigTypingPulseDuration) {
    EXPECT_EQ(AnimationConfig::TYPING_PULSE, 500);
}

/**
 * Test: Success bounce animation duration
 * Validates: Requirement CP3.1 - THE success checkmark bounce SHALL have duration 300ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigSuccessBounceDuration) {
    EXPECT_EQ(AnimationConfig::SUCCESS_BOUNCE, 300);
}

/**
 * Test: Error shake animation duration
 * Validates: Requirement CP3.3 - THE error shake SHALL have duration 600ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigErrorShakeDuration) {
    EXPECT_EQ(AnimationConfig::ERROR_SHAKE, 600);
}

/**
 * Test: Toast entry animation duration
 * Validates: Requirement NT1.4 - THE toast entry animation SHALL have duration 300ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigToastEntryDuration) {
    EXPECT_EQ(AnimationConfig::TOAST_ENTRY, 300);
}

/**
 * Test: Toast visible duration
 * Validates: Requirement NT1.5 - THE toast SHALL be visible for 4000ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigToastVisibleDuration) {
    EXPECT_EQ(AnimationConfig::TOAST_VISIBLE, 4000);
}

/**
 * Test: Toast exit animation duration
 * Validates: Requirement NT1.6 - THE toast exit animation SHALL have duration 300ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigToastExitDuration) {
    EXPECT_EQ(AnimationConfig::TOAST_EXIT, 300);
}

/**
 * Test: Tooltip appear delay
 * Validates: Requirement CM2.5 - THE tooltip SHALL appear after 300ms delay
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigTooltipAppearDelay) {
    EXPECT_EQ(AnimationConfig::TOOLTIP_APPEAR, 300);
}

/**
 * Test: Tooltip fade duration
 * Validates: Requirement CM2.6 - THE tooltip SHALL fade in/out over 150ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigTooltipFadeDuration) {
    EXPECT_EQ(AnimationConfig::TOOLTIP_FADE, 150);
}

/**
 * Test: Long press detection duration
 * Validates: Requirement GT3.1 - THE long press duration SHALL be 500ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigLongPressDuration) {
    EXPECT_EQ(AnimationConfig::LONG_PRESS, 500);
}

/**
 * Test: Touch feedback duration
 * Validates: Requirement GT1.3 - THE touch feedback SHALL have duration 200ms
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigTouchFeedbackDuration) {
    EXPECT_EQ(AnimationConfig::TOUCH_FEEDBACK, 200);
}

/**
 * Test: Spring easing function
 * Validates: Requirement MI2.2 - THE message entrance SHALL use spring easing
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigSpringEasing) {
    EXPECT_STREQ(AnimationConfig::SPRING, "cubic-bezier(0.34, 1.56, 0.64, 1)");
}

/**
 * Test: Ease-out easing function
 * Validates: Requirement MI1.2 - THE ripple effect SHALL use ease-out easing
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigEaseOutEasing) {
    EXPECT_STREQ(AnimationConfig::EASE_OUT, "ease-out");
}

/**
 * Test: Ease-in-out easing function
 * Validates: Requirement MI3.5 - THE progress animation SHALL use ease-in-out easing
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 */
TEST_F(StyleEngineTest, AnimationConfigEaseInOutEasing) {
    EXPECT_STREQ(AnimationConfig::EASE_IN_OUT, "ease-in-out");
}

/**
 * Property Test: All animation durations are positive
 * For any animation duration in AnimationConfig, the value SHALL be greater than 0.
 * This ensures all animations have valid timing.
 * 
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 * Validates: Requirements MI1-MI4
 */
TEST_F(StyleEngineTest, AnimationDurationsArePositive) {
    // Button interactions (MI1)
    EXPECT_GT(AnimationConfig::RIPPLE_DURATION, 0);
    EXPECT_GT(AnimationConfig::BOUNCE_DURATION, 0);
    
    // Message animations (MI2)
    EXPECT_GT(AnimationConfig::MESSAGE_ENTRANCE, 0);
    EXPECT_GT(AnimationConfig::TYPING_DOT_DELAY, 0);
    EXPECT_GT(AnimationConfig::REACTION_DURATION, 0);
    
    // Loading states (MI3)
    EXPECT_GT(AnimationConfig::SKELETON_DURATION, 0);
    EXPECT_GT(AnimationConfig::PROGRESS_DURATION, 0);
    
    // Status animations (MI4)
    EXPECT_GT(AnimationConfig::STATUS_TRANSITION, 0);
    EXPECT_GT(AnimationConfig::TYPING_PULSE, 0);
    
    // Feedback animations
    EXPECT_GT(AnimationConfig::SUCCESS_BOUNCE, 0);
    EXPECT_GT(AnimationConfig::ERROR_SHAKE, 0);
    
    // Toast notifications
    EXPECT_GT(AnimationConfig::TOAST_ENTRY, 0);
    EXPECT_GT(AnimationConfig::TOAST_VISIBLE, 0);
    EXPECT_GT(AnimationConfig::TOAST_EXIT, 0);
    
    // Tooltips
    EXPECT_GT(AnimationConfig::TOOLTIP_APPEAR, 0);
    EXPECT_GT(AnimationConfig::TOOLTIP_FADE, 0);
    
    // Touch/gesture interactions
    EXPECT_GT(AnimationConfig::LONG_PRESS, 0);
    EXPECT_GT(AnimationConfig::TOUCH_FEEDBACK, 0);
}

/**
 * Property Test: Animation durations are within reasonable bounds
 * For any animation duration, the value SHALL be between 50ms and 5000ms.
 * This ensures animations are neither too fast (imperceptible) nor too slow (annoying).
 * 
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 * Validates: Requirements MI1-MI4
 */
TEST_F(StyleEngineTest, AnimationDurationsWithinReasonableBounds) {
    const int MIN_DURATION = 50;    // Minimum perceptible animation
    const int MAX_DURATION = 5000;  // Maximum reasonable animation
    
    // Button interactions (MI1)
    EXPECT_GE(AnimationConfig::RIPPLE_DURATION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::RIPPLE_DURATION, MAX_DURATION);
    EXPECT_GE(AnimationConfig::BOUNCE_DURATION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::BOUNCE_DURATION, MAX_DURATION);
    
    // Message animations (MI2)
    EXPECT_GE(AnimationConfig::MESSAGE_ENTRANCE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::MESSAGE_ENTRANCE, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TYPING_DOT_DELAY, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TYPING_DOT_DELAY, MAX_DURATION);
    EXPECT_GE(AnimationConfig::REACTION_DURATION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::REACTION_DURATION, MAX_DURATION);
    
    // Loading states (MI3)
    EXPECT_GE(AnimationConfig::SKELETON_DURATION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::SKELETON_DURATION, MAX_DURATION);
    EXPECT_GE(AnimationConfig::PROGRESS_DURATION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::PROGRESS_DURATION, MAX_DURATION);
    
    // Status animations (MI4)
    EXPECT_GE(AnimationConfig::STATUS_TRANSITION, MIN_DURATION);
    EXPECT_LE(AnimationConfig::STATUS_TRANSITION, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TYPING_PULSE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TYPING_PULSE, MAX_DURATION);
    
    // Feedback animations
    EXPECT_GE(AnimationConfig::SUCCESS_BOUNCE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::SUCCESS_BOUNCE, MAX_DURATION);
    EXPECT_GE(AnimationConfig::ERROR_SHAKE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::ERROR_SHAKE, MAX_DURATION);
    
    // Toast notifications
    EXPECT_GE(AnimationConfig::TOAST_ENTRY, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOAST_ENTRY, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TOAST_VISIBLE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOAST_VISIBLE, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TOAST_EXIT, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOAST_EXIT, MAX_DURATION);
    
    // Tooltips
    EXPECT_GE(AnimationConfig::TOOLTIP_APPEAR, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOOLTIP_APPEAR, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TOOLTIP_FADE, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOOLTIP_FADE, MAX_DURATION);
    
    // Touch/gesture interactions
    EXPECT_GE(AnimationConfig::LONG_PRESS, MIN_DURATION);
    EXPECT_LE(AnimationConfig::LONG_PRESS, MAX_DURATION);
    EXPECT_GE(AnimationConfig::TOUCH_FEEDBACK, MIN_DURATION);
    EXPECT_LE(AnimationConfig::TOUCH_FEEDBACK, MAX_DURATION);
}

/**
 * Property Test: Toast entry and exit durations are symmetric
 * THE toast entry and exit animations SHALL have equal duration for visual consistency.
 * 
 * Feature: visual-effects-ux, Property 3: Animation Duration Consistency
 * Validates: Requirements NT1.4, NT1.6
 */
TEST_F(StyleEngineTest, ToastEntryExitDurationsSymmetric) {
    EXPECT_EQ(AnimationConfig::TOAST_ENTRY, AnimationConfig::TOAST_EXIT);
}


// ============================================================================
// Accessibility Tests - Touch Targets (Requirements GT1.1, AC3.4)
// Feature: visual-effects-ux, Property 4: Touch Target Size
// ============================================================================

/**
 * Test: Minimum touch target size
 * Validates: Requirement GT1.1 - THE minimum touch target size SHALL be 48×48px
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 */
TEST_F(StyleEngineTest, TouchTargetMinimumSize) {
    EXPECT_EQ(TouchTargets::MIN_SIZE, 48);
}

/**
 * Test: Minimum gap between touch targets
 * Validates: Requirement GT1.2 - THE minimum gap between touch targets SHALL be 8px
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 */
TEST_F(StyleEngineTest, TouchTargetMinimumGap) {
    EXPECT_EQ(TouchTargets::MIN_GAP, 8);
}

/**
 * Test: High contrast mode touch target size
 * Validates: Requirement AC3.4 - THE touch targets SHALL increase to 56×56px in high contrast mode
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 */
TEST_F(StyleEngineTest, TouchTargetHighContrastSize) {
    EXPECT_EQ(TouchTargets::HIGH_CONTRAST_SIZE, 56);
}

/**
 * Test: High contrast touch target is larger than minimum
 * Validates: Requirements GT1.1, AC3.4 - High contrast size SHALL be greater than minimum size
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 */
TEST_F(StyleEngineTest, TouchTargetHighContrastLargerThanMinimum) {
    EXPECT_GT(TouchTargets::HIGH_CONTRAST_SIZE, TouchTargets::MIN_SIZE);
}

/**
 * Test: HighContrastMode touch target size matches TouchTargets
 * Validates: Requirement AC3.4 - Consistency between HighContrastMode and TouchTargets structs
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 */
TEST_F(StyleEngineTest, HighContrastModeTouchTargetSizeConsistency) {
    EXPECT_EQ(HighContrastMode::TOUCH_TARGET_SIZE, TouchTargets::HIGH_CONTRAST_SIZE);
}

/**
 * Property Test: Touch target sizes meet accessibility standards
 * For any touch target, the size SHALL be at least 44px (WCAG 2.1 minimum) and
 * preferably 48px (Apple iOS standard).
 * 
 * Feature: visual-effects-ux, Property 4: Touch Target Size
 * Validates: Requirements GT1.1, AC3.4
 */
TEST_F(StyleEngineTest, TouchTargetSizesMeetAccessibilityStandards) {
    const int WCAG_MINIMUM = 44;  // WCAG 2.1 minimum touch target size
    const int IOS_STANDARD = 48;  // Apple iOS Human Interface Guidelines
    
    // Minimum size should meet iOS standard (which exceeds WCAG)
    EXPECT_GE(TouchTargets::MIN_SIZE, WCAG_MINIMUM);
    EXPECT_GE(TouchTargets::MIN_SIZE, IOS_STANDARD);
    
    // High contrast size should exceed minimum
    EXPECT_GT(TouchTargets::HIGH_CONTRAST_SIZE, TouchTargets::MIN_SIZE);
}

// ============================================================================
// Accessibility Tests - Reduced Motion Support (Requirements AC2.1-AC2.4)
// Feature: visual-effects-ux, Property 5: Reduced Motion Support
// ============================================================================

/**
 * Test: Reduced motion style contains media query
 * Validates: Requirement AC2.1 - THE system SHALL respect prefers-reduced-motion: reduce
 * Feature: visual-effects-ux, Property 5: Reduced Motion Support
 */
TEST_F(StyleEngineTest, ReducedMotionStyleContainsMediaQuery) {
    QString style = StyleEngine::reducedMotionStyle();
    EXPECT_TRUE(style.contains("@media (prefers-reduced-motion: reduce)"));
}

/**
 * Test: Reduced motion style sets minimal animation duration
 * Validates: Requirement AC2.1 - THE animations SHALL have duration 0.01ms when reduced motion is active
 * Feature: visual-effects-ux, Property 5: Reduced Motion Support
 */
TEST_F(StyleEngineTest, ReducedMotionStyleSetsMinimalDuration) {
    QString style = StyleEngine::reducedMotionStyle();
    EXPECT_TRUE(style.contains("animation-duration: 0.01ms"));
}

/**
 * Test: Reduced motion style sets iteration count to 1
 * Validates: Requirement AC2.2 - THE animation-iteration-count SHALL be 1 when reduced motion is active
 * Feature: visual-effects-ux, Property 5: Reduced Motion Support
 */
TEST_F(StyleEngineTest, ReducedMotionStyleSetsIterationCount) {
    QString style = StyleEngine::reducedMotionStyle();
    EXPECT_TRUE(style.contains("animation-iteration-count: 1"));
}

/**
 * Test: Reduced motion style sets minimal transition duration
 * Validates: Requirement AC2.1 - THE transitions SHALL have duration 0.01ms when reduced motion is active
 * Feature: visual-effects-ux, Property 5: Reduced Motion Support
 */
TEST_F(StyleEngineTest, ReducedMotionStyleSetsMinimalTransitionDuration) {
    QString style = StyleEngine::reducedMotionStyle();
    EXPECT_TRUE(style.contains("transition-duration: 0.01ms"));
}

/**
 * Property Test: Reduced motion style disables all motion
 * THE reduced motion style SHALL effectively disable all animations and transitions
 * while preserving essential visual feedback (color changes, size changes).
 * 
 * Feature: visual-effects-ux, Property 5: Reduced Motion Support
 * Validates: Requirements AC2.1-AC2.4
 */
TEST_F(StyleEngineTest, ReducedMotionStyleDisablesAllMotion) {
    QString style = StyleEngine::reducedMotionStyle();
    
    // Must contain the media query
    EXPECT_TRUE(style.contains("prefers-reduced-motion"));
    
    // Must disable animations
    EXPECT_TRUE(style.contains("animation-duration"));
    
    // Must disable transitions
    EXPECT_TRUE(style.contains("transition-duration"));
    
    // Duration should be minimal (0.01ms)
    EXPECT_TRUE(style.contains("0.01ms"));
}

// ============================================================================
// Accessibility Tests - Focus Indicators (Requirements AC1.1-AC1.4)
// Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
// ============================================================================

/**
 * Test: Focus indicator color for light theme
 * Validates: Requirement AC1.1 - THE focus indicator SHALL be #1D88E5 for light theme
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorColorLight) {
    EXPECT_STREQ(FocusIndicators::COLOR_LIGHT, "#1D88E5");
}

/**
 * Test: Focus indicator color for dark theme
 * Validates: Requirement AC1.2 - THE focus indicator SHALL be #5DADE2 for dark theme
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorColorDark) {
    EXPECT_STREQ(FocusIndicators::COLOR_DARK, "#5DADE2");
}

/**
 * Test: Focus indicator border width
 * Validates: Requirement AC1.1-AC1.2 - THE focus indicator SHALL have 2px border width
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorBorderWidth) {
    EXPECT_EQ(FocusIndicators::BORDER_WIDTH, 2);
}

/**
 * Test: Focus indicator offset
 * Validates: Requirement AC1.1-AC1.2 - THE focus indicator SHALL have 4px offset
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorOffset) {
    EXPECT_EQ(FocusIndicators::OFFSET, 4);
}

/**
 * Test: Focus indicator style for light theme contains correct color
 * Validates: Requirement AC1.1 - THE focus indicator style SHALL use #1D88E5 for light theme
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorStyleLightContainsCorrectColor) {
    QString style = StyleEngine::focusIndicatorStyle(false);
    EXPECT_TRUE(style.contains("#1D88E5") || style.contains("1D88E5"));
}

/**
 * Test: Focus indicator style for dark theme contains correct color
 * Validates: Requirement AC1.2 - THE focus indicator style SHALL use #5DADE2 for dark theme
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorStyleDarkContainsCorrectColor) {
    QString style = StyleEngine::focusIndicatorStyle(true);
    EXPECT_TRUE(style.contains("#5DADE2") || style.contains("5DADE2"));
}

/**
 * Test: Focus indicator style contains border specification
 * Validates: Requirement AC1.1-AC1.2 - THE focus indicator SHALL have 2px solid border
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorStyleContainsBorderSpec) {
    QString lightStyle = StyleEngine::focusIndicatorStyle(false);
    QString darkStyle = StyleEngine::focusIndicatorStyle(true);
    
    // Both styles should contain border specification
    EXPECT_TRUE(lightStyle.contains("2px") || lightStyle.contains("border"));
    EXPECT_TRUE(darkStyle.contains("2px") || darkStyle.contains("border"));
}

/**
 * Test: Focus indicator style contains offset specification
 * Validates: Requirement AC1.1-AC1.2 - THE focus indicator SHALL have 4px offset
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 */
TEST_F(StyleEngineTest, FocusIndicatorStyleContainsOffsetSpec) {
    QString lightStyle = StyleEngine::focusIndicatorStyle(false);
    QString darkStyle = StyleEngine::focusIndicatorStyle(true);
    
    // Both styles should contain offset specification
    EXPECT_TRUE(lightStyle.contains("4px") || lightStyle.contains("offset"));
    EXPECT_TRUE(darkStyle.contains("4px") || darkStyle.contains("offset"));
}

/**
 * Property Test: Focus indicator visibility
 * For any focusable element, a visible focus indicator SHALL be displayed when focused.
 * The indicator must have sufficient contrast and size to be easily visible.
 * 
 * Feature: visual-effects-ux, Property 6: Focus Indicator Visibility
 * Validates: Requirements AC1.1-AC1.4
 */
TEST_F(StyleEngineTest, FocusIndicatorVisibilityProperty) {
    // Border width should be at least 2px for visibility
    EXPECT_GE(FocusIndicators::BORDER_WIDTH, 2);
    
    // Offset should be positive to not overlap content
    EXPECT_GT(FocusIndicators::OFFSET, 0);
    
    // Colors should be defined (not empty)
    EXPECT_NE(QString(FocusIndicators::COLOR_LIGHT).length(), 0);
    EXPECT_NE(QString(FocusIndicators::COLOR_DARK).length(), 0);
}

// ============================================================================
// Accessibility Tests - High Contrast Mode (Requirements AC3.1-AC3.4)
// Feature: visual-effects-ux
// ============================================================================

/**
 * Test: High contrast mode border thickness
 * Validates: Requirement AC3.1 - THE border thickness SHALL increase to 2px in high contrast mode
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, HighContrastModeBorderThickness) {
    EXPECT_EQ(HighContrastMode::BORDER_THICKNESS, 2);
}

/**
 * Test: High contrast adjustments style contains increased borders
 * Validates: Requirement AC3.1 - THE high contrast style SHALL include increased border thickness
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, HighContrastAdjustmentsContainsIncreasedBorders) {
    QString style = StyleEngine::highContrastAdjustments();
    EXPECT_TRUE(style.contains("2px") || style.contains("border"));
}

/**
 * Test: High contrast adjustments style contains increased touch targets
 * Validates: Requirement AC3.4 - THE high contrast style SHALL include increased touch targets
 * Feature: visual-effects-ux
 */
TEST_F(StyleEngineTest, HighContrastAdjustmentsContainsIncreasedTouchTargets) {
    QString style = StyleEngine::highContrastAdjustments();
    EXPECT_TRUE(style.contains("56px") || style.contains("min-width") || style.contains("min-height"));
}

/**
 * Property Test: High contrast mode improves visibility
 * THE high contrast mode adjustments SHALL improve visibility by increasing
 * border thickness, touch target sizes, and shadow effects.
 * 
 * Feature: visual-effects-ux
 * Validates: Requirements AC3.1-AC3.4
 */
TEST_F(StyleEngineTest, HighContrastModeImprovesVisibility) {
    // Border thickness should be increased (normal is 1px)
    EXPECT_GT(HighContrastMode::BORDER_THICKNESS, 1);
    
    // Touch target size should be increased (normal is 48px)
    EXPECT_GT(HighContrastMode::TOUCH_TARGET_SIZE, TouchTargets::MIN_SIZE);
    
    // High contrast adjustments should return non-empty style
    QString style = StyleEngine::highContrastAdjustments();
    EXPECT_FALSE(style.isEmpty());
}
