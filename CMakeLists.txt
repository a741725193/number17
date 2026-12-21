if(CONFIG_BOARD_NUMBER17)
  target_include_directories(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/firmware)
  target_sources(app PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/firmware/battery.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/responses.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/settings.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/studio_hold.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/debounce.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/advertising.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/link.c
    ${CMAKE_CURRENT_LIST_DIR}/firmware/panel.c)
  zephyr_link_libraries(-Wl,--wrap=zmk_debounce_update
                        -Wl,--wrap=mv_to_pct_linear_interpolation)
endif()
