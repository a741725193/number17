if(CONFIG_BOARD_NUMBER17)
  target_sources(app PRIVATE ${CMAKE_CURRENT_LIST_DIR}/firmware/settings.c)
  zephyr_link_libraries(-Wl,--wrap=zmk_debounce_update)
endif()
