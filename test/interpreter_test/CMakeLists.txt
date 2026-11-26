file(GLOB_RECURSE TEST_SOURCES "*.cpp")

foreach(test_src ${TEST_SOURCES})
    get_filename_component(test_name ${test_src} NAME_WE)
    add_executable(${test_name} ${test_src})
    target_link_libraries(${test_name} PRIVATE interpreter ray_tracer)
    target_compile_definitions(${test_name} PRIVATE SCENE_PATH="${CMAKE_CURRENT_SOURCE_DIR}/cancel_scene.lnt")
    add_test(NAME ${test_name} COMMAND ${test_name})

    # Register Valgrind-wrapped test if Valgrind is available
    if(VALGRIND_EXECUTABLE)
        add_test(NAME ${test_name}_valgrind
                 COMMAND ${VALGRIND_EXECUTABLE}
                         --leak-check=full
                         --track-origins=yes
                         --error-exitcode=1
                         $<TARGET_FILE:${test_name}>)
    endif()
endforeach()
