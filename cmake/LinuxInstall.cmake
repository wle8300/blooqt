# Install a relocatable application built with Qt's shared Linux desktop kit.
function(blooqt_linux_install target)
    include(GNUInstallDirs)
    file(RELATIVE_PATH lib_from_bin "${CMAKE_INSTALL_FULL_BINDIR}" "${CMAKE_INSTALL_FULL_LIBDIR}")
    set_target_properties(${target} PROPERTIES INSTALL_RPATH "$ORIGIN/${lib_from_bin}")
    install(TARGETS ${target} RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")

    # QPA plugins load at runtime. Qt's Linux kit selects xcb by default, so
    # request Wayland and offscreen explicitly and follow their dependencies.
    # Use the desktop Wayland shell and the built-in Bradient decoration.
    # The optional Adwaita plugin depends on the separate Qt SVG module.
    # Leave the graphics drivers, windowing libraries and libc to Ubuntu.
    qt6_generate_deploy_app_script(
        TARGET ${target}
        OUTPUT_SCRIPT deploy
        NO_TRANSLATIONS
        INCLUDE_PLUGINS qoffscreen qwayland qxcb xdg-shell bradient qt-plugin-wayland-egl
        INCLUDE_PLUGIN_TYPES xcbglintegrations platforminputcontexts
        EXCLUDE_PLUGIN_TYPES egldeviceintegrations generic platformthemes qmltooling
            networkinformation tls imageformats iconengines vectorimageformats
            wayland-decoration-client wayland-graphics-integration-client wayland-shell-integration
        PRE_INCLUDE_REGEXES "^libQt6" "^libicu"
        PRE_EXCLUDE_REGEXES ".*"
    )
    install(SCRIPT "${deploy}")

    set(notices "${CMAKE_INSTALL_DATADIR}/blooqt/notices")
    install(FILES
        LICENSE notices/Blood-MIT.txt notices/Blood-third-party.md notices/Blood-Unicode.txt
        notices/GPL-3.0-only.txt notices/LGPL-3.0-only.txt
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/ICU-73.2.txt"
        DESTINATION "${notices}")
    install(FILES "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/Qt-linux.txt"
        DESTINATION "${notices}" RENAME Qt.txt)
endfunction()
