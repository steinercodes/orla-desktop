# What the interface knows about the computer: narrow adapters over the services of the system, for C++ and QML.
# None of them waits for a service, and each one says when its service is not there.
set_source_files_properties(AccountNames.qml BluetoothNames.qml DiscNames.qml NetworkNames.qml NoticeNames.qml OwnAccount.qml PowerNames.qml SoundNames.qml StateSymbols.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_library(orla_services SHARED)
qt_add_qml_module(orla_services
    URI Orla.Services
    VERSION 1.0
    DEPENDENCIES QtQml
    IMPORTS Orla.Settings
    IMPORT_PATH ${QT_QML_OUTPUT_DIRECTORY}
    SOURCES
        account_identity.cpp account_identity.h
        account_preferences.cpp account_preferences.h
        accounts.cpp accounts.h
        activation_token.cpp activation_token.h
        airplane_mode.cpp airplane_mode.h
        app_permissions.cpp app_permissions.h
        background_program.h
        background_programs.cpp background_programs.h
        battery.cpp battery.h
        bluetooth.cpp bluetooth.h
        bluetooth_device.h
        brightness.cpp brightness.h
        bus_object.cpp bus_object.h
        compositor_parts.cpp compositor_parts.h
        computer_load.cpp computer_load.h
        computer_name.cpp computer_name.h
        countdown.cpp countdown.h
        countdown_bell.cpp countdown_bell.h
        disc.h
        discs.cpp discs.h
        display_keeper.cpp display_keeper.h
        display_layout.cpp display_layout.h
        displays.cpp displays.h
        duration_text.cpp duration_text.h
        home_files.cpp home_files.h
        hotspot.cpp hotspot.h
        keep_awake.cpp keep_awake.h
        load_reader.cpp load_reader.h
        lock_preferences.cpp lock_preferences.h
        login_screen.cpp login_screen.h
        media.cpp media.h
        moment.cpp moment.h
        network.cpp network.h
        network_manager.cpp network_manager.h
        network_secrets.cpp network_secrets.h
        night_light.cpp night_light.h
        notice.h
        notice_book.cpp notice_book.h
        notice_history.cpp notice_history.h
        notice_json.cpp notice_json.h
        notice_picture.cpp notice_picture.h
        notice_preferences.cpp notice_preferences.h
        notice_source.h
        notice_test.cpp notice_test.h
        notice_text.cpp notice_text.h
        notices.cpp notices.h
        nvidia_library.cpp nvidia_library.h
        object_tree.cpp object_tree.h
        own_bus.cpp own_bus.h
        own_notices.cpp own_notices.h
        pairing_questions.cpp pairing_questions.h
        pending_call.h
        password_change.cpp password_change.h
        password_hash.cpp password_hash.h
        permission_store.cpp permission_store.h
        permissions.cpp permissions.h
        power_actions.cpp power_actions.h
        power_mode.cpp power_mode.h
        power_preferences.cpp power_preferences.h
        process.cpp process.h
        program_menu.cpp program_menu.h
        program_picture.cpp program_picture.h
        radio_block.cpp radio_block.h
        screen_lock.cpp screen_lock.h
        shell_requests.cpp shell_requests.h
        sleep_guard.cpp sleep_guard.h
        sound.cpp sound.h
        sound_effects.cpp sound_effects.h
        sound_filter.cpp sound_filter.h
        sound_preferences.cpp sound_preferences.h
        sound_server.cpp sound_server.h
        sound_state.h
        stopwatch.cpp stopwatch.h
        storage.cpp storage.h
        wifi_network.cpp wifi_network.h
    QML_FILES
        AccountNames.qml
        AccountPictureCopy.qml
        BluetoothNames.qml
        DiscNames.qml
        NetworkNames.qml
        NoticeNames.qml
        OwnAccount.qml
        PowerNames.qml
        SoundNames.qml
        StateSymbols.qml
)
target_include_directories(orla_services PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_definitions(orla_services PRIVATE
    ORLA_VERSION="${PROJECT_VERSION}"
)
target_link_libraries(orla_services PUBLIC KF6::Screen PkgConfig::pulse Qt6::Concurrent Qt6::DBus Qt6::Gui Qt6::Qml orla_settings)
target_link_libraries(orla_services PRIVATE KF6::CoreAddons KF6::WindowSystem PkgConfig::crypt PkgConfig::polkit PolkitQt6-1::Agent)
add_dependencies(orla_services orla_settingsplugin orla_sound_filter)
orla_shared_module(orla_services orla_servicesplugin Orla/Services)
