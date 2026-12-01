cmake_minimum_required(VERSION 3.21)
project(SimpleCommKitHttpTests LANGUAGES CXX)
enable_testing()

add_executable(simplecommkit_http_tests test_http.cpp)
target_include_directories(simplecommkit_http_tests PRIVATE
    ../../src/SimpleCommKitHttp
    ../../src/SimpleCommKitUtil
)
target_link_libraries(simplecommkit_http_tests PRIVATE
    SimpleCommKitHttp
    SimpleCommKitUtil
)
target_compile_features(simplecommkit_http_tests PRIVATE cxx_std_17)
if(MSVC)
    target_compile_options(simplecommkit_http_tests PRIVATE /W4)
else()
    target_compile_options(simplecommkit_http_tests PRIVATE -Wall -Wextra -Werror)
endif()
add_test(NAME simplecommkit_http_tests COMMAND simplecommkit_http_tests)
set_tests_properties(simplecommkit_http_tests PROPERTIES TIMEOUT 30)
