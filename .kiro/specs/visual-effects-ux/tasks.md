# Implementation Plan — Visual Effects & UX Enhancements

## Overview

План реализации визуальных эффектов, микро-взаимодействий и улучшений UX для SimpleChat.

## Tasks

- [x] 1. Добавить константы визуальных эффектов в StyleEngine.h
  - [x] 1.1 Добавить GlassmorphismPalette struct
    - GLASS_FLOATING_LIGHT = "rgba(255, 255, 255, 0.95)"
    - GLASS_FLOATING_DARK = "rgba(31, 31, 31, 0.95)"
    - GLASS_TOOLTIP_LIGHT/DARK, GLASS_MODAL_LIGHT/DARK
    - BLUR_FLOATING = 10, BLUR_TOOLTIP = 8, BLUR_MODAL = 12
    - _Requirements: VE1.1-VE1.6_
  - [x] 1.2 Добавить NeumorphismShadows struct
    - INNER_SHADOW_LIGHT = "inset 0 1px 2px rgba(255, 255, 255, 0.3)"
    - INNER_SHADOW_DARK = "inset 0 1px 2px rgba(0, 0, 0, 0.3)"
    - OUTER_SHADOW_LIGHT = "0 4px 12px rgba(0, 0, 0, 0.08)"
    - OUTER_SHADOW_DARK = "0 4px 12px rgba(0, 0, 0, 0.2)"
    - _Requirements: VE2.1-VE2.4_
  - [x] 1.3 Добавить ZIndexLayers struct
    - BASE = 0, CARDS = 10, FLOATING = 100, MODALS = 1000, NOTIFICATIONS = 10000
    - _Requirements: VE3.1-VE3.5_

- [x] 2. Добавить константы анимаций в StyleEngine.h
  - [x] 2.1 Расширить AnimationConfig struct
    - RIPPLE_DURATION = 600, BOUNCE_DURATION = 200
    - MESSAGE_ENTRANCE = 300, TYPING_DOT_DELAY = 200
    - REACTION_DURATION = 1000, SKELETON_DURATION = 1500
    - PROGRESS_DURATION = 2500, STATUS_TRANSITION = 300
    - TYPING_PULSE = 500, SUCCESS_BOUNCE = 300, ERROR_SHAKE = 600
    - TOAST_ENTRY = 300, TOAST_VISIBLE = 4000, TOAST_EXIT = 300
    - TOOLTIP_APPEAR = 300, TOOLTIP_FADE = 150
    - LONG_PRESS = 500, TOUCH_FEEDBACK = 200
    - SPRING easing = "cubic-bezier(0.34, 1.56, 0.64, 1)"
    - _Requirements: MI1-MI4_
  - [x] 2.2 Добавить RippleColors struct
    - RIPPLE_LIGHT = "rgba(29, 136, 229, 0.3)"
    - RIPPLE_DARK = "rgba(93, 173, 226, 0.4)"
    - _Requirements: MI1.3-MI1.4_

- [x] 3. Добавить константы цветовой психологии в StyleEngine.h
  - [x] 3.1 Добавить StatusColors struct
    - ONLINE_LIGHT = "#34A853", ONLINE_DARK = "#66BB6A"
    - AWAY_LIGHT = "#FBBC04", AWAY_DARK = "#FFD54F"
    - OFFLINE_LIGHT = "#9AA0A6", OFFLINE_DARK = "#808080"
    - DND_LIGHT = "#EA4335", DND_DARK = "#EF5350"
    - INDICATOR_SIZE = 8
    - _Requirements: CP2.1-CP2.5_
  - [x] 3.2 Добавить FeedbackColors struct
    - SUCCESS_LIGHT = "#34A853", SUCCESS_DARK = "#66BB6A"
    - ERROR_LIGHT = "#EA4335", ERROR_DARK = "#EF5350"
    - WARNING_LIGHT = "#FBBC04", WARNING_DARK = "#FFD54F"
    - INFO_LIGHT = "#1D88E5", INFO_DARK = "#5DADE2"
    - _Requirements: CP3.1-CP3.6_

- [x] 4. Добавить константы типографики в StyleEngine.h
  - [x] 4.1 Добавить FontSmoothing struct
    - WEBKIT_SMOOTHING, MOZ_SMOOTHING, TEXT_RENDERING
    - DARK_LETTER_SPACING_ADJUST = 0.3
    - DARK_LINE_HEIGHT = 1.6
    - DARK_FONT_WEIGHT_MIN = 400, DARK_FONT_WEIGHT_MAX = 500
    - _Requirements: TY1.1-TY1.6_
  - [x] 4.2 Добавить TextHierarchy struct
    - HEADING: 28px, weight 600, tracking -0.5px
    - TITLE: 18px, weight 600, tracking -0.3px
    - BODY: 14px, weight 400, tracking 0px
    - LABEL: 12px, weight 500, tracking 0.5px
    - SMALL: 11px, weight 400, tracking 0.3px
    - _Requirements: TY2.1-TY2.5_
  - [x] 4.3 Добавить LinkGlow struct
    - GLOW_LIGHT = "text-shadow: 0 0 8px rgba(29, 136, 229, 0.2)"
    - GLOW_DARK = "text-shadow: 0 0 8px rgba(93, 173, 226, 0.3)"
    - _Requirements: TY2.6_

- [x] 5. Добавить константы touch/gesture в StyleEngine.h
  - [x] 5.1 Добавить TouchTargets struct
    - MIN_SIZE = 48, MIN_GAP = 8, HIGH_CONTRAST_SIZE = 56
    - _Requirements: GT1.1-GT1.3_
  - [x] 5.2 Добавить SwipeGestures struct
    - THRESHOLD = 50
    - SWIPE_RIGHT_ACTION = "reply", SWIPE_LEFT_ACTION = "delete"
    - CONTACT_SWIPE_RIGHT = "mute", CONTACT_SWIPE_LEFT = "delete"
    - _Requirements: GT2.1-GT2.6_

- [x] 6. Добавить константы контекстного меню и тултипов в StyleEngine.h
  - [x] 6.1 Добавить ContextMenuStyle struct
    - BG_LIGHT = "rgba(255, 255, 255, 0.98)", BG_DARK = "rgba(31, 31, 31, 0.98)"
    - BORDER_LIGHT = "#E8EAED", BORDER_DARK = "#303030"
    - SHADOW_LIGHT = "0 8px 24px rgba(0, 0, 0, 0.12)"
    - SHADOW_DARK = "0 8px 24px rgba(0, 0, 0, 0.4)"
    - HOVER_LIGHT = "#F3F3F3", HOVER_DARK = "#2A2A2A"
    - BORDER_RADIUS = 12
    - _Requirements: CM1.1-CM1.9_
  - [x] 6.2 Добавить TooltipStyle struct
    - BG_LIGHT = "rgba(32, 33, 36, 0.95)", TEXT_LIGHT = "#FFFFFF"
    - BG_DARK = "rgba(255, 251, 254, 0.95)", TEXT_DARK = "#121212"
    - PADDING_V = 8, PADDING_H = 12, BORDER_RADIUS = 6
    - _Requirements: CM2.1-CM2.6_

- [x] 7. Добавить константы toast уведомлений в StyleEngine.h
  - [x] 7.1 Добавить ToastStyle struct
    - POSITION_OFFSET = 48
    - BG_LIGHT = "#202124", TEXT_LIGHT = "#FFFFFF"
    - BG_DARK = "#FFFBFE", TEXT_DARK = "#121212"
    - BORDER_SUCCESS = "#66BB6A", BORDER_ERROR = "#EF5350"
    - BORDER_WARNING = "#FFD54F", BORDER_INFO = "#5DADE2"
    - BORDER_WIDTH = 4
    - _Requirements: NT1.1-NT1.10_
  - [x] 7.2 Добавить SnackbarButton struct
    - COLOR_LIGHT = "#1D88E5", COLOR_DARK = "#5DADE2"
    - FONT_WEIGHT = 600
    - _Requirements: NT2.1-NT2.4_

- [x] 8. Добавить константы доступности в StyleEngine.h
  - [x] 8.1 Добавить FocusIndicators struct
    - COLOR_LIGHT = "#1D88E5", COLOR_DARK = "#5DADE2"
    - BORDER_WIDTH = 2, OFFSET = 4
    - _Requirements: AC1.1-AC1.4_
  - [x] 8.2 Добавить HighContrastMode struct
    - BORDER_THICKNESS = 2, TOUCH_TARGET_SIZE = 56
    - _Requirements: AC3.1-AC3.4_

- [x] 9. Checkpoint - Проверить компиляцию констант
  - Убедиться, что все struct компилируются без ошибок
  - Проверить, что константы доступны из других файлов

- [x] 10. Добавить методы StyleEngine для glassmorphism
  - [x] 10.1 Добавить glassmorphismFloatingStyle(bool isDark)
    - Возвращает CSS с backdrop-filter: blur(10px)
    - Fallback для браузеров без поддержки
    - _Requirements: VE1.1-VE1.2, VE1.7_
  - [x] 10.2 Добавить glassmorphismTooltipStyle(bool isDark)
    - Возвращает CSS с backdrop-filter: blur(8px)
    - _Requirements: VE1.3-VE1.4_
  - [x] 10.3 Добавить glassmorphismModalStyle(bool isDark)
    - Возвращает CSS с backdrop-filter: blur(12px)
    - _Requirements: VE1.5-VE1.6_

- [x] 11. Добавить методы StyleEngine для теней
  - [x] 11.1 Добавить neumorphismInnerShadow(bool isDark)
    - Возвращает inner shadow для эффекта глубины
    - _Requirements: VE2.1-VE2.2_
  - [x] 11.2 Добавить neumorphismOuterShadow(bool isDark)
    - Возвращает outer shadow для карточек
    - _Requirements: VE2.3-VE2.4_
  - [x] 11.3 Добавить cardElevationStyle(bool isDark, int level)
    - Возвращает CSS для разных уровней элевации
    - _Requirements: VE2.5-VE2.7_

- [x] 12. Добавить методы StyleEngine для контекстного меню
  - [x] 12.1 Добавить contextMenuStyle(bool isDark)
    - Фон с backdrop blur, border, shadow, border-radius 12px
    - _Requirements: CM1.1-CM1.9_
  - [x] 12.2 Добавить contextMenuItemStyle(bool isDark)
    - Hover состояние для элементов меню
    - _Requirements: CM1.8-CM1.9_

- [x] 13. Добавить методы StyleEngine для тултипов
  - [x] 13.1 Добавить tooltipStyle(bool isDark)
    - Инвертированные цвета для контраста
    - Padding 8px 12px, border-radius 6px
    - _Requirements: CM2.1-CM2.6_

- [x] 14. Добавить методы StyleEngine для toast уведомлений
  - [x] 14.1 Добавить toastStyle(bool isDark, ToastType type)
    - Позиция bottom-right, 48px от краёв
    - Высококонтрастный фон
    - Border-left по типу (success/error/warning/info)
    - _Requirements: NT1.1-NT1.10_
  - [x] 14.2 Добавить snackbarButtonStyle(bool isDark)
    - Цвет кнопки действия
    - _Requirements: NT2.1-NT2.4_

- [x] 15. Добавить методы StyleEngine для доступности
  - [x] 15.1 Добавить focusIndicatorStyle(bool isDark)
    - 2px solid border с 4px offset
    - _Requirements: AC1.1-AC1.4_
  - [x] 15.2 Добавить reducedMotionStyle()
    - CSS для @media (prefers-reduced-motion: reduce)
    - _Requirements: AC2.1-AC2.4_
  - [x] 15.3 Добавить highContrastAdjustments()
    - Увеличенные границы и touch targets
    - _Requirements: AC3.1-AC3.4_

- [x] 16. Добавить методы StyleEngine для типографики
  - [x] 16.1 Добавить fontSmoothingStyle()
    - webkit-font-smoothing, moz-osx-font-smoothing, text-rendering
    - _Requirements: TY1.1-TY1.3_
  - [x] 16.2 Добавить textHierarchyStyle(TextLevel level)
    - Стили для heading, title, body, label, small
    - _Requirements: TY2.1-TY2.5_
  - [x] 16.3 Добавить linkHoverStyle(bool isDark)
    - Glow effect при hover
    - _Requirements: TY2.6_

- [x] 17. Checkpoint - Проверить методы StyleEngine
  - Убедиться, что все методы компилируются
  - Проверить возвращаемые значения

- [x] 18. Обновить MainWindow для glassmorphism
  - [x] 18.1 Применить glassmorphism к плавающему меню
    - Использовать glassmorphismFloatingStyle()
    - _Requirements: VE1.1-VE1.2_
  - [x] 18.2 Применить neumorphism тени к карточкам
    - Использовать neumorphismOuterShadow()
    - _Requirements: VE2.3-VE2.4_
  - [x] 18.3 Применить z-index layering
    - Установить правильные z-index для всех элементов
    - _Requirements: VE3.1-VE3.5_

- [x] 19. Создать ToastManager класс
  - [x] 19.1 Создать include/ToastManager.h
    - Enum ToastType { Success, Error, Warning, Info }
    - Методы showToast(), hideToast()
    - Сигналы для анимаций
    - _Requirements: NT1.1-NT1.10_
  - [x] 19.2 Создать src/ToastManager.cpp
    - Реализовать позиционирование bottom-right
    - Реализовать анимации slideIn/slideOut
    - Реализовать auto-dismiss через 4s
    - _Requirements: NT1.4-NT1.6_
  - [x] 19.3 Добавить поддержку snackbar action
    - Кнопка действия в toast
    - _Requirements: NT2.1-NT2.4_

- [x] 20. Создать SkeletonLoader виджет
  - [x] 20.1 Создать include/SkeletonLoader.h
    - Виджет с shimmer эффектом
    - Настраиваемые размеры
    - _Requirements: MI3.1-MI3.3_
  - [x] 20.2 Создать src/SkeletonLoader.cpp
    - Реализовать gradient animation
    - Длительность 1.5s infinite
    - _Requirements: MI3.2-MI3.3_

- [x] 21. Создать TypingIndicator виджет
  - [x] 21.1 Создать include/TypingIndicator.h
    - Три точки с wave animation
    - Start/stop методы
    - _Requirements: MI2.4-MI2.5_
  - [x] 21.2 Создать src/TypingIndicator.cpp
    - Реализовать staggered scale animation
    - Задержка 200ms между точками
    - _Requirements: MI2.5_

- [x] 22. Добавить анимации кнопок
  - [x] 22.1 Создать RippleEffect класс
    - Radial gradient от курсора
    - Длительность 600ms, ease-out
    - _Requirements: MI1.1-MI1.4_
  - [x] 22.2 Добавить bounce animation для primary кнопок
    - Scale 1 → 1.05 → 1 при hover
    - Длительность 200ms
    - _Requirements: MI1.5-MI1.6_

- [x] 23. Добавить анимации сообщений
  - [x] 23.1 Добавить slideUp + fadeIn для новых сообщений
    - Длительность 300ms, spring easing
    - Staggered delay 50ms
    - _Requirements: MI2.1-MI2.3_
  - [x] 23.2 Добавить reaction animation
    - Float up + fade out за 1s
    - _Requirements: MI2.6_

- [x] 24. Добавить анимации статусов
  - [x] 24.1 Добавить online status transition
    - Цвет gray → green за 300ms
    - Scale pulse 1 → 1.15 → 1
    - _Requirements: MI4.1-MI4.2_
  - [x] 24.2 Добавить typing pulse animation
    - Opacity 0.7 → 1 за 500ms
    - _Requirements: MI4.3_

- [x] 25. Обновить StatusIndicator виджет
  - [x] 25.1 Добавить поддержку всех статусов
    - Online, Away, Offline, Do Not Disturb
    - Правильные цвета для каждой темы
    - _Requirements: CP2.1-CP2.5_
  - [x] 25.2 Добавить анимации для статусов
    - Pulse для online, лёгкая анимация для away
    - Статичный для offline
    - _Requirements: CP2.1-CP2.4_

- [x] 26. Добавить feedback анимации
  - [x] 26.1 Добавить success checkmark animation
    - Scale up с bounce за 300ms
    - _Requirements: CP3.1-CP3.2_
  - [x] 26.2 Добавить error shake animation
    - RotateZ -3deg ↔ 3deg за 600ms
    - _Requirements: CP3.3-CP3.4_
  - [x] 26.3 Добавить warning pulse animation
    - Opacity 0.7 ↔ 1 infinite
    - _Requirements: CP3.5-CP3.6_

- [x] 27. Checkpoint - Проверить анимации
  - Убедиться, что все анимации работают плавно
  - Проверить timing и easing

- [x] 28. Обновить все окна для типографики
  - [x] 28.1 Применить font smoothing глобально
    - Добавить в base stylesheet
    - _Requirements: TY1.1-TY1.3_
  - [x] 28.2 Применить text hierarchy
    - Обновить стили заголовков, текста, меток
    - _Requirements: TY2.1-TY2.5_
  - [x] 28.3 Добавить dark theme typography adjustments
    - Увеличить letter-spacing на 0.3px
    - Line-height 1.6, font-weight 400-500
    - _Requirements: TY1.4-TY1.6_

- [x] 29. Обновить все интерактивные элементы для touch targets
  - [x] 29.1 Проверить минимальный размер 48×48px
    - Все кнопки, иконки, интерактивные элементы
    - _Requirements: GT1.1_
  - [x] 29.2 Проверить минимальный gap 8px
    - Между touch targets
    - _Requirements: GT1.2_
  - [x] 29.3 Добавить visual feedback 200ms
    - При нажатии на элементы
    - _Requirements: GT1.3_

- [x] 30. Добавить swipe gestures (опционально)
  - [x] 30.1 Добавить swipe для сообщений
    - Swipe right = reply, swipe left = delete
    - Spring effect, threshold 50px
    - _Requirements: GT2.1-GT2.4_
  - [x] 30.2 Добавить swipe для контактов
    - Swipe right = mute, swipe left = delete
    - _Requirements: GT2.5-GT2.6_

- [x] 31. Добавить long press support
  - [x] 31.1 Реализовать long press detection
    - Duration 500ms
    - _Requirements: GT3.1_
  - [x] 31.2 Добавить visual feedback
    - Scale(1.05) + shadow elevation
    - _Requirements: GT3.2_
  - [x] 31.3 Показать context menu при long press
    - Для сообщений и контактов
    - _Requirements: GT3.3_

- [x] 32. Обновить контекстные меню
  - [x] 32.1 Применить glassmorphism стиль
    - Backdrop blur, правильные цвета
    - _Requirements: CM1.1-CM1.6_
  - [x] 32.2 Добавить hover состояния
    - Правильные цвета для light/dark
    - _Requirements: CM1.8-CM1.9_

- [x] 33. Создать Tooltip компонент
  - [x] 33.1 Создать include/Tooltip.h
    - Инвертированные цвета для контраста
    - Appear delay 300ms, fade 150ms
    - _Requirements: CM2.1-CM2.6_
  - [x] 33.2 Создать src/Tooltip.cpp
    - Реализовать позиционирование
    - Реализовать анимации появления/исчезновения
    - _Requirements: CM2.5-CM2.6_

- [x] 34. Добавить focus management
  - [x] 34.1 Добавить visible focus indicators
    - 2px solid border с 4px offset
    - Правильные цвета для light/dark
    - _Requirements: AC1.1-AC1.2_
  - [x] 34.2 Убедиться, что нет outline: none без замены
    - Проверить все стили
    - _Requirements: AC1.3_
  - [x] 34.3 Проверить логичный focus order
    - Left-to-right, top-to-bottom
    - _Requirements: AC1.4_

- [x] 35. Добавить reduced motion support
  - [x] 35.1 Добавить CSS media query
    - @media (prefers-reduced-motion: reduce)
    - animation-duration: 0.01ms, iteration-count: 1
    - _Requirements: AC2.1-AC2.2_
  - [x] 35.2 Сохранить essential transitions
    - Color changes, size changes
    - _Requirements: AC2.3_
  - [x] 35.3 Проверить функциональность без движения
    - Все функции должны работать
    - _Requirements: AC2.4_

- [x] 36. Добавить high contrast mode support
  - [x] 36.1 Увеличить border thickness до 2px
    - Для всех элементов с границами
    - _Requirements: AC3.1_
  - [x] 36.2 Использовать более тёмные цвета текста
    - Для лучшей читаемости
    - _Requirements: AC3.2_
  - [x] 36.3 Увеличить shadow effects
    - Для лучшей видимости элементов
    - _Requirements: AC3.3_
  - [x] 36.4 Увеличить touch targets до 56×56px
    - Для всех интерактивных элементов
    - _Requirements: AC3.4_

- [x] 37. Checkpoint - Проверить доступность
  - Проверить focus indicators
  - Проверить reduced motion
  - Проверить high contrast mode
  - Проверить touch targets

- [x] 38. Написать unit тесты для констант
  - [x] 38.1 Тесты для GlassmorphismPalette
    - Проверить все значения цветов и blur
    - **Property 1: Glassmorphism Fallback**
    - **Validates: Requirements VE1.1-VE1.7**
  - [x] 38.2 Тесты для ZIndexLayers
    - Проверить правильные значения z-index
    - **Property 2: Z-Index Consistency**
    - **Validates: Requirements VE3.1-VE3.5**
  - [x] 38.3 Тесты для AnimationTiming
    - Проверить все длительности анимаций
    - **Property 3: Animation Duration Consistency**
    - **Validates: Requirements MI1-MI4**

- [ ] 39. Написать unit тесты для доступности


  - [ ] 39.1 Тесты для touch targets

    - Проверить минимальный размер 48×48px
    - **Property 4: Touch Target Size**

    - **Validates: Requirements GT1.1, AC3.4**
  - [x] 39.2 Тесты для reduced motion

    - Проверить отключение анимаций

    - **Property 5: Reduced Motion Support**
    - **Validates: Requirements AC2.1-AC2.4**
  - [x] 39.3 Тесты для focus indicators

    - Проверить видимость индикаторов
    - **Property 6: Focus Indicator Visibility**
    - **Validates: Requirements AC1.1-AC1.4**

- [x] 40. Финальный checkpoint ✅
  - ✅ Все визуальные эффекты реализованы (glassmorphism, neumorphism, z-index layers)
  - ✅ Все анимации реализованы (ripple, bounce, skeleton, typing, status, feedback)
  - ✅ Доступность соблюдена (focus indicators, reduced motion, high contrast)
  - ✅ Переключение между темами поддерживается во всех компонентах
  - ✅ Исправлены runtime ошибки с неподдерживаемыми CSS свойствами (font-smoothing)
  - _Requirements: VE1-VE3, MI1-MI4, CP1-CP3, TY1-TY2, GT1-GT3, CM1-CM2, NT1-NT2, AC1-AC3_

## Notes

- Задачи с `*` являются опциональными и могут быть пропущены для быстрого MVP
- Каждая задача ссылается на конкретные требования для отслеживания
- Checkpoints обеспечивают инкрементальную валидацию
- Property тесты валидируют универсальные свойства корректности
- Unit тесты валидируют конкретные примеры и edge cases
- Glassmorphism требует fallback для старых браузеров
- Reduced motion важен для пользователей с чувствительностью к движению
- High contrast mode важен для пользователей Windows
