# Requirements Document — Visual Effects & UX Enhancements

## Introduction

Спецификация визуальных эффектов, микро-взаимодействий и улучшений UX для SimpleChat. Включает glassmorphism, анимации, улучшения типографики и доступности.

## Glossary

| Термин | Определение |
|--------|-------------|
| **Glassmorphism** | Полупрозрачные поверхности с размытием фона |
| **Neumorphism** | Мягкие тени для создания эффекта глубины |
| **Micro-interaction** | Небольшие анимации для обратной связи |
| **Skeleton_Loader** | Плейсхолдер с эффектом мерцания при загрузке |
| **Toast** | Всплывающее уведомление |
| **Ripple_Effect** | Эффект волны при клике на кнопку |

---

## Requirement VE1: Glassmorphism Elements

**User Story:** Как пользователь, я хочу видеть современный многослойный интерфейс с эффектом стекла.

### Acceptance Criteria

1. WHEN светлая тема активна, THE Floating_Menu SHALL иметь фон rgba(255, 255, 255, 0.95) с backdrop-filter: blur(10px)
2. WHEN тёмная тема активна, THE Floating_Menu SHALL иметь фон rgba(31, 31, 31, 0.95) с backdrop-filter: blur(10px)
3. WHEN светлая тема активна, THE Tooltip SHALL иметь фон rgba(255, 255, 255, 0.90) с blur(8px)
4. WHEN тёмная тема активна, THE Tooltip SHALL иметь фон rgba(26, 26, 26, 0.90) с blur(8px)
5. WHEN светлая тема активна, THE Modal_Overlay SHALL иметь фон rgba(250, 251, 252, 0.85) с blur(12px)
6. WHEN тёмная тема активна, THE Modal_Overlay SHALL иметь фон rgba(18, 18, 18, 0.85) с blur(12px)
7. IF браузер не поддерживает backdrop-filter, THEN THE система SHALL использовать сплошной фон без размытия

---

## Requirement VE2: Neumorphism Accents

**User Story:** Как пользователь, я хочу видеть мягкие тени для создания ощущения глубины.

### Acceptance Criteria

1. WHEN светлая тема активна, THE элементы SHALL иметь inner shadow: inset 0 1px 2px rgba(255, 255, 255, 0.3)
2. WHEN тёмная тема активна, THE элементы SHALL иметь inner shadow: inset 0 1px 2px rgba(0, 0, 0, 0.3)
3. WHEN светлая тема активна, THE карточки SHALL иметь outer shadow: 0 4px 12px rgba(0, 0, 0, 0.08)
4. WHEN тёмная тема активна, THE карточки SHALL иметь outer shadow: 0 4px 12px rgba(0, 0, 0, 0.2)
5. WHEN кнопка нажата, THE кнопка SHALL показать эффект вдавливания
6. WHEN поле ввода в фокусе, THE поле SHALL показать эффект глубины
7. WHEN карточка в hover, THE карточка SHALL показать повышенную элевацию

---

## Requirement VE3: Layering System (Z-Index)

**User Story:** Как разработчик, я хочу иметь чёткую систему слоёв для правильного отображения элементов.

### Acceptance Criteria

1. THE основной контент SHALL иметь z-index: 0 (Level 0)
2. THE пузыри сообщений и элементы контактов SHALL иметь z-index: 10 (Level 1)
3. THE плавающее меню и тултипы SHALL иметь z-index: 100 (Level 2)
4. THE модальные окна и настройки SHALL иметь z-index: 1000 (Level 3)
5. THE тосты и уведомления SHALL иметь z-index: 10000 (Level 4)

---

## Requirement MI1: Button Interactions

**User Story:** Как пользователь, я хочу видеть приятную обратную связь при взаимодействии с кнопками.

### Acceptance Criteria

1. WHEN пользователь кликает на кнопку, THE кнопка SHALL показать ripple effect с radial-gradient
2. THE ripple effect SHALL иметь длительность 600ms с easing ease-out
3. WHEN светлая тема активна, THE ripple color SHALL быть rgba(29, 136, 229, 0.3)
4. WHEN тёмная тема активна, THE ripple color SHALL быть rgba(93, 173, 226, 0.4)
5. WHEN пользователь наводит на primary кнопку, THE кнопка SHALL показать bounce animation (scale 1 → 1.05 → 1)
6. THE bounce animation SHALL иметь длительность 200ms

---

## Requirement MI2: Message Bubble Animations

**User Story:** Как пользователь, я хочу видеть плавные анимации появления сообщений.

### Acceptance Criteria

1. WHEN новое сообщение появляется, THE пузырь SHALL анимироваться с slideUp + fadeIn
2. THE анимация появления SHALL иметь длительность 300ms с easing cubic-bezier(0.34, 1.56, 0.64, 1)
3. WHEN несколько сообщений появляются, THE анимации SHALL быть staggered с задержкой 50ms
4. WHEN пользователь печатает, THE индикатор SHALL показать три точки с wave effect
5. THE typing indicator dots SHALL иметь scale animation (1 → 1.2 → 1) с задержкой 200ms между точками
6. WHEN пользователь ставит реакцию, THE emoji SHALL float up + fade out за 1s

---

## Requirement MI3: Loading States

**User Story:** Как пользователь, я хочу видеть приятные индикаторы загрузки.

### Acceptance Criteria

1. WHEN контент загружается, THE система SHALL показать skeleton loader вместо спиннера
2. THE skeleton loader SHALL иметь shimmer effect с gradient moving left-to-right
3. THE shimmer animation SHALL иметь длительность 1.5s infinite
4. WHEN прогресс неопределён, THE progress bar SHALL анимироваться 0% → 100% → 0% за 2.5s
5. THE progress animation SHALL использовать easing ease-in-out

---

## Requirement MI4: Status Change Animations

**User Story:** Как пользователь, я хочу видеть плавные переходы статусов.

### Acceptance Criteria

1. WHEN статус меняется на online, THE индикатор SHALL анимировать цвет gray → green за 300ms
2. THE online transition SHALL включать scale pulse (1 → 1.15 → 1)
3. WHEN пользователь печатает, THE индикатор SHALL пульсировать зелёным (opacity 0.7 → 1) за 500ms

---

## Requirement CP1: Message Bubble Color Psychology

**User Story:** Как пользователь, я хочу видеть психологически комфортные цвета сообщений.

### Acceptance Criteria

1. WHEN светлая тема активна, THE исходящие сообщения SHALL иметь цвет #D4E157 (soft yellow-green)
2. WHEN тёмная тема активна, THE исходящие сообщения SHALL иметь цвет #7CB342 (muted green)
3. WHEN светлая тема активна, THE входящие сообщения SHALL иметь цвет #FFFFFF (white)
4. WHEN тёмная тема активна, THE входящие сообщения SHALL иметь цвет #2A2A2A (dark gray)

---

## Requirement CP2: Status Indicators

**User Story:** Как пользователь, я хочу видеть чёткие индикаторы статуса с правильной психологией цвета.

### Acceptance Criteria

1. THE Online статус SHALL быть #34A853 (light) / #66BB6A (dark) с опциональным pulse
2. THE Away статус SHALL быть #FBBC04 (light) / #FFD54F (dark) с лёгкой анимацией
3. THE Offline статус SHALL быть #9AA0A6 (light) / #808080 (dark) без анимации
4. THE Do_Not_Disturb статус SHALL быть #EA4335 (light) / #EF5350 (dark) с символом запрета
5. THE индикаторы статуса SHALL иметь размер 8px circle

---

## Requirement CP3: Error & Success States

**User Story:** Как пользователь, я хочу видеть чёткую обратную связь об успехе и ошибках.

### Acceptance Criteria

1. WHEN операция успешна, THE система SHALL показать checkmark с bounce animation за 300ms
2. WHEN операция успешна, THE цвет SHALL быть #34A853 (light) / #66BB6A (dark)
3. WHEN ошибка происходит, THE элемент SHALL показать shake animation (rotateZ -3deg ↔ 3deg) за 600ms
4. WHEN ошибка происходит, THE цвет SHALL быть #EA4335 (light) / #EF5350 (dark)
5. WHEN предупреждение показано, THE элемент SHALL пульсировать (opacity 0.7 ↔ 1) infinite
6. WHEN предупреждение показано, THE цвет SHALL быть #FBBC04 (light) / #FFD54F (dark)

---

## Requirement TY1: Font Smoothing

**User Story:** Как пользователь, я хочу видеть чёткий и читаемый текст.

### Acceptance Criteria

1. THE система SHALL применить -webkit-font-smoothing: antialiased
2. THE система SHALL применить -moz-osx-font-smoothing: grayscale
3. THE система SHALL применить text-rendering: optimizeLegibility
4. WHEN тёмная тема активна, THE letter-spacing SHALL увеличиться на 0.3px для body text
5. WHEN тёмная тема активна, THE line-height SHALL быть 1.6 для лучшей читаемости
6. WHEN тёмная тема активна, THE font-weight SHALL быть 400-500 вместо 300-400

---

## Requirement TY2: Text Hierarchy

**User Story:** Как пользователь, я хочу видеть чёткую визуальную иерархию текста.

### Acceptance Criteria

1. THE Heading SHALL быть 28px, weight 600, tracking -0.5px
2. THE Title SHALL быть 18px, weight 600, tracking -0.3px
3. THE Body SHALL быть 14px, weight 400, tracking 0px
4. THE Label SHALL быть 12px, weight 500, tracking 0.5px
5. THE Small SHALL быть 11px, weight 400, tracking 0.3px
6. WHEN ссылка в hover, THE ссылка SHALL иметь glow effect с text-shadow

---

## Requirement GT1: Touch Targets

**User Story:** Как мобильный пользователь, я хочу легко нажимать на интерактивные элементы.

### Acceptance Criteria

1. THE минимальный размер touch target SHALL быть 48×48px
2. THE минимальный gap между touch targets SHALL быть 8px
3. WHEN пользователь нажимает, THE элемент SHALL показать visual feedback за 200ms

---

## Requirement GT2: Swipe Gestures

**User Story:** Как пользователь, я хочу использовать свайпы для быстрых действий.

### Acceptance Criteria

1. WHEN пользователь свайпает сообщение вправо, THE система SHALL показать опцию "ответить"
2. WHEN пользователь свайпает сообщение влево, THE система SHALL показать опцию "удалить/архивировать"
3. THE swipe animation SHALL использовать spring effect
4. THE минимальный threshold для свайпа SHALL быть 50px
5. WHEN пользователь свайпает контакт вправо, THE система SHALL показать опцию "mute"
6. WHEN пользователь свайпает контакт влево, THE система SHALL показать опцию "delete"

---

## Requirement GT3: Long Press

**User Story:** Как пользователь, я хочу использовать долгое нажатие для дополнительных опций.

### Acceptance Criteria

1. THE long press duration SHALL быть 500ms
2. WHEN long press активен, THE элемент SHALL показать scale(1.05) + shadow elevation
3. WHEN long press завершён, THE система SHALL показать context menu или reactions

---

## Requirement CM1: Context Menu Design

**User Story:** Как пользователь, я хочу видеть стильное контекстное меню.

### Acceptance Criteria

1. WHEN светлая тема активна, THE context menu SHALL иметь фон rgba(255, 255, 255, 0.98) с backdrop blur
2. WHEN светлая тема активна, THE context menu border SHALL быть 1px #E8EAED
3. WHEN светлая тема активна, THE context menu shadow SHALL быть 0 8px 24px rgba(0, 0, 0, 0.12)
4. WHEN тёмная тема активна, THE context menu SHALL иметь фон rgba(31, 31, 31, 0.98) с backdrop blur
5. WHEN тёмная тема активна, THE context menu border SHALL быть 1px #303030
6. WHEN тёмная тема активна, THE context menu shadow SHALL быть 0 8px 24px rgba(0, 0, 0, 0.4)
7. THE context menu border-radius SHALL быть 12px
8. WHEN светлая тема активна, THE item hover SHALL быть #F3F3F3
9. WHEN тёмная тема активна, THE item hover SHALL быть #2A2A2A

---

## Requirement CM2: Tooltip Styling

**User Story:** Как пользователь, я хочу видеть информативные тултипы.

### Acceptance Criteria

1. WHEN светлая тема активна, THE tooltip background SHALL быть rgba(32, 33, 36, 0.95) с белым текстом
2. WHEN тёмная тема активна, THE tooltip background SHALL быть rgba(255, 251, 254, 0.95) с тёмным текстом #121212
3. THE tooltip padding SHALL быть 8px 12px
4. THE tooltip border-radius SHALL быть 6px
5. THE tooltip SHALL появляться через 300ms после hover
6. THE tooltip SHALL исчезать за 150ms

---

## Requirement NT1: Toast Notifications

**User Story:** Как пользователь, я хочу видеть информативные всплывающие уведомления.

### Acceptance Criteria

1. THE toast position SHALL быть bottom-right corner (48px от краёв)
2. WHEN светлая тема активна, THE toast background SHALL быть #202124 с белым текстом
3. WHEN тёмная тема активна, THE toast background SHALL быть #FFFBFE с тёмным текстом #121212
4. THE toast entry animation SHALL быть slideIn from right + fadeIn за 300ms
5. THE toast duration SHALL быть 4s visible
6. THE toast exit animation SHALL быть slideOut to right + fadeOut за 300ms
7. THE Success toast border-left SHALL быть 4px solid #66BB6A
8. THE Error toast border-left SHALL быть 4px solid #EF5350
9. THE Warning toast border-left SHALL быть 4px solid #FFD54F
10. THE Info toast border-left SHALL быть 4px solid #5DADE2

---

## Requirement NT2: Snackbar Action

**User Story:** Как пользователь, я хочу иметь возможность выполнить действие из уведомления.

### Acceptance Criteria

1. WHEN светлая тема активна, THE snackbar button color SHALL быть #1D88E5, weight 600
2. WHEN тёмная тема активна, THE snackbar button color SHALL быть #5DADE2, weight 600
3. WHEN пользователь наводит на кнопку, THE opacity SHALL слегка измениться
4. WHEN пользователь кликает на кнопку, THE действие SHALL выполниться и toast SHALL закрыться

---

## Requirement AC1: Focus Management

**User Story:** Как пользователь с клавиатурой, я хочу видеть чёткие индикаторы фокуса.

### Acceptance Criteria

1. WHEN светлая тема активна, THE focus indicator SHALL быть 2px solid #1D88E5 с 4px offset
2. WHEN тёмная тема активна, THE focus indicator SHALL быть 2px solid #5DADE2 с 4px offset
3. THE система SHALL NEVER использовать outline: none без замены
4. THE focus order SHALL быть логичным: left-to-right, top-to-bottom

---

## Requirement AC2: Reduced Motion Support

**User Story:** Как пользователь с чувствительностью к движению, я хочу отключить анимации.

### Acceptance Criteria

1. WHEN prefers-reduced-motion: reduce активен, THE все анимации SHALL иметь duration 0.01ms
2. WHEN prefers-reduced-motion: reduce активен, THE animation-iteration-count SHALL быть 1
3. THE система SHALL сохранить essential transitions (color changes, size changes)
4. THE функциональность SHALL работать без движения

---

## Requirement AC3: High Contrast Mode

**User Story:** Как пользователь Windows High Contrast, я хочу видеть чёткий интерфейс.

### Acceptance Criteria

1. WHEN High Contrast Mode активен, THE border thickness SHALL увеличиться до 2px
2. WHEN High Contrast Mode активен, THE text colors SHALL быть темнее
3. WHEN High Contrast Mode активен, THE shadow effects SHALL увеличиться
4. WHEN High Contrast Mode активен, THE touch targets SHALL увеличиться до 56×56px

---

## Testing Plan

### Unit Tests
- [ ] Все glassmorphism стили применяются корректно
- [ ] Z-index система работает правильно
- [ ] Анимации имеют правильную длительность и easing
- [ ] Цвета статусов соответствуют спецификации

### Visual Tests
- [ ] Glassmorphism эффекты отображаются корректно
- [ ] Анимации плавные и не дёргаются
- [ ] Тултипы и контекстные меню позиционируются правильно
- [ ] Toast уведомления появляются и исчезают корректно

### Accessibility Tests
- [ ] Focus indicators видны
- [ ] Reduced motion работает
- [ ] High contrast mode поддерживается
- [ ] Touch targets достаточного размера
