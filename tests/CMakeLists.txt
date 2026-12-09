project(tests LANGUAGES CXX)
enable_testing()

find_package(Qt6 REQUIRED COMPONENTS Test)

# Один исполняемый файл на один тестовый набор: имя_test_src/{main.cpp, имя_test.hpp, имя_test.cpp}
function(add_vinyl_test name)
    add_executable(${name}_test
        ${name}_test_src/main.cpp
        ${name}_test_src/${name}_test.hpp
        ${name}_test_src/${name}_test.cpp
    )
    add_test(NAME ${name}_test COMMAND ${name}_test)
    target_link_libraries(${name}_test PRIVATE Qt6::Test ${ARGN})
endfunction()

add_vinyl_test(record vinyl_core)
add_vinyl_test(catalog vinyl_core)
add_vinyl_test(storage vinyl_core)
add_vinyl_test(protocol vinyl_core)
add_vinyl_test(command_handler vinyl_core)
add_vinyl_test(record_table_model vinyl_core)
add_vinyl_test(musicbrainz vinyl_net)
add_vinyl_test(network vinyl_net)
