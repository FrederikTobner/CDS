# Templates that are used wrongly have to fail to compile with a message that says what is wrong. Each case is a
# source file that must not compile, the test passes if the build fails with the expected message.
function(cds_compile_fail name message)
    add_library(compile_fail_${name} OBJECT EXCLUDE_FROM_ALL ${name}.c)
    target_link_libraries(compile_fail_${name} PRIVATE cds::cds)
    add_test(NAME compile_fail.${name}
        COMMAND ${CMAKE_COMMAND} --build ${CMAKE_BINARY_DIR} --target compile_fail_${name} --config $<CONFIG>)
    # The builds of the cases must not run at the same time, they share the build directory
    set_tests_properties(compile_fail.${name} PROPERTIES PASS_REGULAR_EXPRESSION "${message}" RUN_SERIAL TRUE)
endfunction()

cds_compile_fail(dynamic_array_missing_name "CDS_DYNAMIC_ARRAY_NAME is not defined")
cds_compile_fail(dynamic_array_missing_elem "CDS_DYNAMIC_ARRAY_ELEM is not defined")
cds_compile_fail(hash_map_missing_name "CDS_HASH_MAP_NAME is not defined")
cds_compile_fail(hash_map_missing_val "CDS_HASH_MAP_VAL is not defined")
cds_compile_fail(hash_map_missing_key "No key defined")
cds_compile_fail(hash_map_missing_hash "CDS_HASH_MAP_KEY_HASH is not defined")
cds_compile_fail(hash_map_missing_eq "CDS_HASH_MAP_KEY_EQ is not defined")
cds_compile_fail(hash_map_shorthand_and_key "can.t be combined")
cds_compile_fail(hash_map_val_drop_without_update "CDS_HASH_MAP_UPDATE has to be defined too")
cds_compile_fail(hash_map_arg_without_update "CDS_HASH_MAP_ARG is defined but CDS_HASH_MAP_UPDATE is not")
cds_compile_fail(allocator_partially_defined "have to be defined together")
