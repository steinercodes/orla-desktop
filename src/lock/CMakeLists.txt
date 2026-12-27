add_subdirectory(reader)

# The screen of the lock (ADR 0004). The program of KDE that locks the session finds it by the name of the package.
set(lock_package share/plasma/shells/org.orla.shell)
install(FILES package/metadata.json DESTINATION ${lock_package})
install(DIRECTORY package/contents/lockscreen DESTINATION ${lock_package}/contents)
