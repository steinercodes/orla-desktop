qt_add_executable(tst_lab_script tst_lab_script.cpp)
target_link_libraries(tst_lab_script PRIVATE lab_script Qt6::Test)
add_test(NAME lab_script COMMAND tst_lab_script)

qt_add_executable(tst_lock_cards tst_lock_cards.cpp)
target_link_libraries(tst_lock_cards PRIVATE lock_cards Qt6::Test)
add_test(NAME lock_cards COMMAND tst_lock_cards)

# Loads the module outside the laboratory, with a service of its own, without reading the system's PAM services.
set(service_dir ${CMAKE_CURRENT_BINARY_DIR}/pam.d)
file(GENERATE OUTPUT ${service_dir}/orla-lab-test
    CONTENT "auth required $<TARGET_FILE:pam_orla_lab> script=${service_dir}/script\n")
file(GENERATE OUTPUT ${service_dir}/script CONTENT "return\tsuccess\n")
qt_add_executable(tst_pam_refusal tst_pam_refusal.cpp)
target_compile_definitions(tst_pam_refusal PRIVATE SERVICE_DIR="${service_dir}")
target_link_libraries(tst_pam_refusal PRIVATE PkgConfig::PAM Qt6::Test)
add_dependencies(tst_pam_refusal pam_orla_lab)
add_test(NAME pam_refusal COMMAND tst_pam_refusal)
