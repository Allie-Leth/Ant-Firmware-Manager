# Unit Test Main CMakeLists.txt

idf_component_register(
    SRCS
        "test_main.c"
        "../test_fwmgr_state.c"
        "../test_fwmgr_verify.c"
        "../test_fwmgr_backup.c"
        "../test_fwmgr_logic.c"
    INCLUDE_DIRS
        "."
    REQUIRES
        fwmgr
        fwmgr_hal
        unity
)
