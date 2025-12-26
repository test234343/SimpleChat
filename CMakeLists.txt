cmake_minimum_required(VERSION 3.16)
project(Program LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Автоматизация Qt
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Настройки компилятора
if (MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# ============================================================================
# Path helpers
# ============================================================================
set(PROGRAM_ROOT ${CMAKE_CURRENT_SOURCE_DIR})
set(SRC_DIR      ${PROGRAM_ROOT}/src)
set(INCLUDE_DIR  ${PROGRAM_ROOT}/include)
set(UI_DIR       ${PROGRAM_ROOT}/ui)
set(SCRIPTS_DIR  ${PROGRAM_ROOT}/scripts)

# ============================================================================
# Зависимости (Boost, SQLite, JSON из vcpkg)
# ============================================================================

# ---- Boost (из vcpkg) ----
# Используем новые CONFIG-модули Boost из vcpkg вместо старого FindBoost
find_package(boost_system CONFIG REQUIRED)
find_package(boost_asio CONFIG REQUIRED)
find_package(boost_thread CONFIG REQUIRED)

# ---- SQLite3 (из vcpkg) ----
find_package(unofficial-sqlite3 CONFIG REQUIRED)

# ---- nlohmann_json (из vcpkg) ----
find_package(nlohmann_json CONFIG REQUIRED)

# ---- Qt6 (из официального установщика) ----
set(CMAKE_PREFIX_PATH "D:/Apps/Qt/6.10.1/mingw_64")  # Замените на вашу версию Qt

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Multimedia Network)

# ============================================================================
# Исходники
# ============================================================================

set(SERVER_SOURCES
        ${SRC_DIR}/types.cpp
        ${SRC_DIR}/database.cpp
        ${SRC_DIR}/chat_service.cpp
        ${SRC_DIR}/json_handler.cpp
        ${SRC_DIR}/audio_storage.cpp
        ${SRC_DIR}/http_audio_api.cpp
        ${SRC_DIR}/main_server.cpp
)

set(QT_CLIENT_SOURCES
        ${SRC_DIR}/qt_main.cpp
        ${SRC_DIR}/LoginWindow.cpp
        ${SRC_DIR}/RegisterWindow.cpp
        ${SRC_DIR}/MainWindow.cpp
        ${SRC_DIR}/ProfileWindow.cpp
        ${SRC_DIR}/SettingsWindow.cpp
        ${SRC_DIR}/ContactItemDelegate.cpp
        ${SRC_DIR}/chat_client.cpp
        ${SRC_DIR}/json_handler.cpp
        ${SRC_DIR}/types.cpp
        ${SRC_DIR}/ThemeManager.cpp
        ${SRC_DIR}/StyleEngine.cpp
        ${SRC_DIR}/ToastManager.cpp
        ${SRC_DIR}/SkeletonLoader.cpp
        ${SRC_DIR}/TypingIndicator.cpp
        ${SRC_DIR}/RippleEffect.cpp
        ${SRC_DIR}/BounceButton.cpp
        ${SRC_DIR}/MessageAnimation.cpp
        ${SRC_DIR}/StatusIndicator.cpp
        ${SRC_DIR}/FeedbackAnimation.cpp
        ${SRC_DIR}/SwipeGestureHandler.cpp
        ${SRC_DIR}/LongPressHandler.cpp
        ${SRC_DIR}/Tooltip.cpp
        ${SRC_DIR}/MessageDelegate.cpp
        ${SRC_DIR}/MessageModel.cpp
        ${SRC_DIR}/GlassWidget.cpp
        ${SRC_DIR}/VoiceRecorder.cpp
        ${SRC_DIR}/VoicePlayer.cpp
        ${SRC_DIR}/HttpClient.cpp
        ${SRC_DIR}/AudioCache.cpp
)

# Уменьшаем уровень отладки для GCC/MinGW, чтобы избежать ошибки "string table overflow"
if(MINGW OR CMAKE_COMPILER_IS_GNUCXX)
    string(REPLACE "-g" "-g1" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g1")
endif()

# ============================================================================
# Сервер (консольное приложение без GUI)
# ============================================================================
add_executable(chat_server ${SERVER_SOURCES})

target_include_directories(chat_server PRIVATE ${INCLUDE_DIR})

# Для MinGW: добавляем оптимизацию и флаги для уменьшения размера символов
# Это решает проблему "string table overflow" с длинными именами шаблонов Boost.Beast
if(MINGW OR CMAKE_COMPILER_IS_GNUCXX)
    target_compile_options(chat_server PRIVATE
        -O1                    # Минимальная оптимизация для уменьшения размера символов
        -fno-ident             # Удаляет идентификаторы компилятора из объектных файлов
        -fvisibility=hidden    # Скрывает символы по умолчанию
    )
    # Флаги линкера для уменьшения размера отладочных секций
    target_link_options(chat_server PRIVATE
        -Wl,--gc-sections      # Удаляет неиспользуемые секции
    )
endif()

target_link_libraries(chat_server PRIVATE
        Boost::system
        Boost::asio
        Boost::thread
        unofficial::sqlite3::sqlite3
        nlohmann_json::nlohmann_json
)

# ============================================================================
# Qt Клиент (GUI приложение)
# ============================================================================

set(UI_DIR "ui")  # Указываем, что ui файлы лежат в папке "ui"
add_executable(chat_client_qt
        ${QT_CLIENT_SOURCES}
        ${UI_DIR}/LoginWindow.ui
        ${UI_DIR}/RegisterWindow.ui
        ${UI_DIR}/MainWindow.ui
        ${UI_DIR}/ProfileWindow.ui
        ${UI_DIR}/SettingsWindow.ui
        ${INCLUDE_DIR}/LoginWindow.h
        ${INCLUDE_DIR}/RegisterWindow.h
        ${INCLUDE_DIR}/MainWindow.h
        ${INCLUDE_DIR}/ProfileWindow.h
        ${INCLUDE_DIR}/SettingsWindow.h
        ${INCLUDE_DIR}/ContactItemDelegate.h
        ${INCLUDE_DIR}/ThemeManager.h
        ${INCLUDE_DIR}/StyleEngine.h
        ${INCLUDE_DIR}/ToastManager.h
        ${INCLUDE_DIR}/SkeletonLoader.h
        ${INCLUDE_DIR}/TypingIndicator.h
        ${INCLUDE_DIR}/RippleEffect.h
        ${INCLUDE_DIR}/BounceButton.h
        ${INCLUDE_DIR}/MessageAnimation.h
        ${INCLUDE_DIR}/StatusIndicator.h
        ${INCLUDE_DIR}/FeedbackAnimation.h
        ${INCLUDE_DIR}/SwipeGestureHandler.h
        ${INCLUDE_DIR}/LongPressHandler.h
        ${INCLUDE_DIR}/Tooltip.h
        ${INCLUDE_DIR}/MessageDelegate.h
        ${INCLUDE_DIR}/MessageData.h
        ${INCLUDE_DIR}/MessageModel.h
        ${INCLUDE_DIR}/GlassWidget.h
        ${INCLUDE_DIR}/VoiceRecorder.h
        ${INCLUDE_DIR}/VoicePlayer.h
        ${INCLUDE_DIR}/HttpClient.h
        ${INCLUDE_DIR}/AudioCache.h
)

set_property(TARGET chat_client_qt PROPERTY AUTOUIC_SEARCH_PATHS "${CMAKE_CURRENT_SOURCE_DIR}/ui")

target_include_directories(chat_client_qt PRIVATE ${INCLUDE_DIR})

# Для MinGW: добавляем оптимизацию и флаги для уменьшения размера символов
# Это решает проблему "relocation truncated to fit" с длинными именами шаблонов Boost.Beast
if(MINGW OR CMAKE_COMPILER_IS_GNUCXX)
    target_compile_options(chat_client_qt PRIVATE
        -O1                    # Минимальная оптимизация для уменьшения размера символов
        -fno-ident             # Удаляет идентификаторы компилятора из объектных файлов
        -fvisibility=hidden    # Скрывает символы по умолчанию
        -g1                    # Минимальная отладочная информация
        -fno-omit-frame-pointer # Сохраняем frame pointer для отладки
    )
    # Для chat_client.cpp отключаем отладочную информацию полностью из-за длинных имен Boost.Beast
    set_source_files_properties(${SRC_DIR}/chat_client.cpp PROPERTIES
        COMPILE_FLAGS "-g0"
    )
    # Флаги линкера для уменьшения размера отладочных секций
    target_link_options(chat_client_qt PRIVATE
        -Wl,--gc-sections      # Удаляет неиспользуемые секции
    )
endif()

target_link_libraries(chat_client_qt PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        Qt6::Multimedia
        Qt6::Network
        Boost::system
        Boost::asio
        Boost::thread
        nlohmann_json::nlohmann_json
)

# ============================================================================
# Платформо-специфичные настройки
# ============================================================================
if(WIN32)
    # Для Windows Sockets (Boost.Asio на Windows)
    target_compile_definitions(chat_server PRIVATE _WIN32_WINNT=0x0A00)
    target_compile_definitions(chat_client_qt PRIVATE _WIN32_WINNT=0x0A00)
    target_link_libraries(chat_server PRIVATE ws2_32 wsock32)
    target_link_libraries(chat_client_qt PRIVATE ws2_32 wsock32)
endif()

if (UNIX AND NOT APPLE)
    target_link_libraries(chat_server PRIVATE pthread)
    target_link_libraries(chat_client_qt PRIVATE pthread)
endif()

# ============================================================================
# Утилита инициализации БД
# ============================================================================
add_executable(init_db ${SCRIPTS_DIR}/init_database.cpp)

# Отключаем AUTOMOC для этой утилиты (она не использует Qt)
set_target_properties(init_db PROPERTIES
    AUTOMOC OFF
    AUTORCC OFF
    AUTOUIC OFF
)

target_include_directories(init_db PRIVATE 
    ${INCLUDE_DIR}
    $<TARGET_PROPERTY:unofficial::sqlite3::sqlite3,INTERFACE_INCLUDE_DIRECTORIES>
)

target_link_libraries(init_db PRIVATE
        unofficial::sqlite3::sqlite3
)

# ============================================================================
# Утилита для вывода информации о пользователях
# ============================================================================

add_executable(list_users ${SCRIPTS_DIR}/list_users.cpp)

# Отключаем AUTOMOC для этой утилиты (она не использует Qt)
set_target_properties(list_users PROPERTIES
    AUTOMOC OFF
    AUTORCC OFF
    AUTOUIC OFF
)

target_include_directories(list_users PRIVATE 
    ${INCLUDE_DIR}
)

target_link_libraries(list_users PRIVATE
        unofficial::sqlite3::sqlite3
)

# ============================================================================
# Утилита для проверки паролей
# ============================================================================

add_executable(check_passwords ${SCRIPTS_DIR}/check_passwords.cpp)

# Отключаем AUTOMOC для этой утилиты (она не использует Qt)
set_target_properties(check_passwords PROPERTIES
    AUTOMOC OFF
    AUTORCC OFF
    AUTOUIC OFF
)

target_include_directories(check_passwords PRIVATE 
    ${INCLUDE_DIR}
)

target_link_libraries(check_passwords PRIVATE
        unofficial::sqlite3::sqlite3
)

# ============================================================================
# Директории вывода
# ============================================================================
set_target_properties(chat_server chat_client_qt init_db list_users check_passwords PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)


# ============================================================================
# Testing (Property-Based Tests with RapidCheck)
# ============================================================================

# Enable testing
enable_testing()

# Find GTest and RapidCheck (optional - may not be installed)
find_package(GTest CONFIG QUIET)
find_package(rapidcheck CONFIG QUIET)

if(GTest_FOUND AND rapidcheck_FOUND)
    message(STATUS "GTest and RapidCheck found - building tests")
    
    # ThemeManager test sources
    set(THEME_MANAGER_TEST_SOURCES
        tests/ThemeManagerTests.cpp
        ${SRC_DIR}/ThemeManager.cpp
    )

    # Create ThemeManager test executable
    add_executable(theme_manager_tests ${THEME_MANAGER_TEST_SOURCES})

    # StyleEngine test sources
    set(STYLE_ENGINE_TEST_SOURCES
        tests/StyleEngineTests.cpp
        ${SRC_DIR}/StyleEngine.cpp
    )

    # Create StyleEngine test executable
    add_executable(style_engine_tests ${STYLE_ENGINE_TEST_SOURCES})

    # ContactItemDelegate test sources
    set(CONTACT_ITEM_DELEGATE_TEST_SOURCES
        tests/ContactItemDelegateTests.cpp
        ${SRC_DIR}/ContactItemDelegate.cpp
        ${SRC_DIR}/StyleEngine.cpp
    )

    # Create ContactItemDelegate test executable
    add_executable(contact_item_delegate_tests ${CONTACT_ITEM_DELEGATE_TEST_SOURCES})

    # MessageDelegate test sources
    set(MESSAGE_DELEGATE_TEST_SOURCES
        tests/MessageDelegateTests.cpp
        ${SRC_DIR}/MessageDelegate.cpp
    )

    # Create MessageDelegate test executable
    add_executable(message_delegate_tests ${MESSAGE_DELEGATE_TEST_SOURCES})

    # MessageData test sources
    set(MESSAGE_DATA_TEST_SOURCES
        tests/MessageDataTests.cpp
    )

    # Create MessageData test executable
    add_executable(message_data_tests ${MESSAGE_DATA_TEST_SOURCES})

    # MessageModel test sources
    set(MESSAGE_MODEL_TEST_SOURCES
        tests/MessageModelTests.cpp
        ${SRC_DIR}/MessageModel.cpp
    )

    # Create MessageModel test executable
    add_executable(message_model_tests ${MESSAGE_MODEL_TEST_SOURCES})

    target_include_directories(theme_manager_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(theme_manager_tests PRIVATE
        Qt6::Core
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    target_include_directories(style_engine_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(style_engine_tests PRIVATE
        Qt6::Core
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    target_include_directories(contact_item_delegate_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(contact_item_delegate_tests PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    target_include_directories(message_delegate_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(message_delegate_tests PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    target_include_directories(message_data_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(message_data_tests PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    target_include_directories(message_model_tests PRIVATE 
        ${INCLUDE_DIR}
    )

    target_link_libraries(message_model_tests PRIVATE
        Qt6::Core
        Qt6::Gui
        Qt6::Widgets
        GTest::gtest
        GTest::gtest_main
        rapidcheck
    )

    # Add tests to CTest
    add_test(NAME ThemeManagerTests COMMAND theme_manager_tests)
    add_test(NAME StyleEngineTests COMMAND style_engine_tests)
    add_test(NAME ContactItemDelegateTests COMMAND contact_item_delegate_tests)
    add_test(NAME MessageDelegateTests COMMAND message_delegate_tests)
    add_test(NAME MessageDataTests COMMAND message_data_tests)
    add_test(NAME MessageModelTests COMMAND message_model_tests)

    # Set output directory for tests
    set_target_properties(theme_manager_tests style_engine_tests contact_item_delegate_tests message_delegate_tests message_data_tests message_model_tests PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
else()
    message(STATUS "GTest or RapidCheck not found - skipping tests")
    message(STATUS "To enable tests, add 'gtest' and 'rapidcheck' to vcpkg.json")
endif()
