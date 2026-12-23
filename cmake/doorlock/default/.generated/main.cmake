include("${CMAKE_CURRENT_LIST_DIR}/rule.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/file.cmake")

set(doorlock_default_library_list )

set(OUTPUT_SUFFIX elf)
# Handle files with suffix (s|as|asm|AS|ASM|As|aS|Asm), for group default-XC8
if(doorlock_default_default_XC8_FILE_TYPE_assemble)
add_library(doorlock_default_default_XC8_assemble OBJECT ${doorlock_default_default_XC8_FILE_TYPE_assemble})
    doorlock_default_default_XC8_assemble_rule(doorlock_default_default_XC8_assemble)
    list(APPEND doorlock_default_library_list "$<TARGET_OBJECTS:doorlock_default_default_XC8_assemble>")

endif()

# Handle files with suffix S, for group default-XC8
if(doorlock_default_default_XC8_FILE_TYPE_assemblePreprocess)
add_library(doorlock_default_default_XC8_assemblePreprocess OBJECT ${doorlock_default_default_XC8_FILE_TYPE_assemblePreprocess})
    doorlock_default_default_XC8_assemblePreprocess_rule(doorlock_default_default_XC8_assemblePreprocess)
    list(APPEND doorlock_default_library_list "$<TARGET_OBJECTS:doorlock_default_default_XC8_assemblePreprocess>")

endif()

# Handle files with suffix [cC], for group default-XC8
if(doorlock_default_default_XC8_FILE_TYPE_compile)
add_library(doorlock_default_default_XC8_compile OBJECT ${doorlock_default_default_XC8_FILE_TYPE_compile})
    doorlock_default_default_XC8_compile_rule(doorlock_default_default_XC8_compile)
    list(APPEND doorlock_default_library_list "$<TARGET_OBJECTS:doorlock_default_default_XC8_compile>")

endif()


# Main target for this project
add_executable(doorlock_default_image_jekXHipM ${doorlock_default_library_list})

set_target_properties(doorlock_default_image_jekXHipM PROPERTIES
    OUTPUT_NAME "default"
    SUFFIX ".elf"
    ADDITIONAL_CLEAN_FILES "${output_extensions}"
    RUNTIME_OUTPUT_DIRECTORY "${doorlock_default_output_dir}")
target_link_libraries(doorlock_default_image_jekXHipM PRIVATE ${doorlock_default_default_XC8_FILE_TYPE_link})
# Add the link options from the rule file.
doorlock_default_link_rule( doorlock_default_image_jekXHipM)



