# FWMGR Component CMakeLists.txt

idf_component_register(
    SRCS
        "fwmgr_state.c"
        "fwmgr_ops.c"
        "fwmgr_logic.c"
    INCLUDE_DIRS
        "include"
    REQUIRES
        fwmgr_hal
    PRIV_REQUIRES
        mbedtls
)
